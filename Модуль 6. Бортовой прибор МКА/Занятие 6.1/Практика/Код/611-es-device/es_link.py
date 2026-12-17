#!/usr/bin/env python3
import argparse
import json
import os
import struct
import sys
import threading
import time
import urllib.error
import urllib.request

VERSION = "1.0"
DEFAULT_SERVER = "https://es.ant-lab.ru"
PICO_VID = 0x2E8A
PICO_PID = 0x000A
UPI_ANET = 1
UPI_TIME = 2
UPI_LOG = 3
MSG_TIME = 0x01
TIME_PERIOD_S = 1.0
HTTP_TIMEOUT_S = 15.0
ERROR_POLL_S = 5.0
QUEUE_MAX = 64
ES_ADDR = 30
SBK_ADDR = 10
ADDR_BCAST = 0xFFFF

STATES = {
    "no_board": "СБК не в сети: стенд выключен или потерял связь. Ждём.",
    "queued": "в очереди: {position}-й, ждём свободную СБК.",
    "active": "стенд ваш: {board}. Пакеты ходят к СБК и обратно.",
}
CREDIT = (
    ("tm", "телеметрия ВС правдоподобна"),
    ("impact", "воздействие: датчик нагрет или на него подышали"),
    ("tc", "СБК прислала телекоманду с меньшим периодом"),
    ("confirmed", "ВС подтвердила новый период в телеметрии"),
)
LEVELS = {0: "ERROR", 1: "WARN ", 2: "INFO ", 3: "DEBUG"}


def say(msg):
    print(f"{time.strftime('%H:%M:%S')} {msg}", flush=True)


def _table(poly, width):
    top = 1 << (width - 1)
    mask = (1 << width) - 1
    table = []
    for i in range(256):
        c = i << (width - 8)
        for _ in range(8):
            c = ((c << 1) ^ poly) if c & top else (c << 1)
        table.append(c & mask)
    return table


T16 = _table(0x1021, 16)
T32 = _table(0x04C11DB7, 32)


def crc16(data):
    c = 0xFFFF
    for b in data:
        c = ((c << 8) & 0xFFFF) ^ T16[((c >> 8) ^ b) & 0xFF]
    return c


def crc32(data):
    c = 0xFFFFFFFF
    for b in data:
        c = ((c << 8) & 0xFFFFFFFF) ^ T32[((c >> 24) ^ b) & 0xFF]
    return c


def gfp_encode(upi, payload):
    pli = struct.pack(">H", len(payload) + 8)
    ptype = struct.pack(">H", (1 << 12) | upi)
    return (pli + struct.pack(">H", crc16(pli)) + ptype + struct.pack(">H", crc16(ptype))
            + payload + struct.pack(">I", crc32(payload)))


class GfpDecoder:
    def __init__(self):
        self.buf = bytearray()

    def feed(self, data):
        self.buf += data
        out = []
        b = self.buf
        i = 0
        while len(b) - i >= 4:
            pli = (b[i] << 8) | b[i + 1]
            if crc16(b[i:i + 2]) != ((b[i + 2] << 8) | b[i + 3]) or pli <= 8:
                i += 1
                continue
            if len(b) - i < 4 + pli:
                break
            ph = b[i + 4:i + 8]
            payload = bytes(b[i + 8:i + pli])
            fcs = struct.unpack(">I", b[i + pli:i + 4 + pli])[0]
            if crc16(ph[0:2]) != ((ph[2] << 8) | ph[3]) or crc32(payload) != fcs:
                i += 1
                continue
            out.append((ph[1], payload))
            i += 4 + pli
        del b[:i]
        return out


def format_log(p):
    if len(p) < 12:
        return p.hex()
    module = p[0:4].rstrip(b"\x00").decode(errors="replace")
    code, lc, uptime = struct.unpack_from("<hHI", p, 4)
    msg = p[12:].rstrip(b"\x00").decode(errors="replace")
    level = lc & 0x3
    head = f"{uptime / 1000:9.3f} {LEVELS.get(level, '?')} {module:<4}"
    return f"{head} code:{code} {msg}" if level <= 1 else f"{head} {msg}"


def routine_log(p):
    return len(p) >= 12 and p[0:4].rstrip(b"\x00") == b"XCP" and struct.unpack_from("<H", p, 6)[0] & 0x3 >= 2


def describe(packet):
    if len(packet) < 6:
        return f"не ANET, {len(packet)} Б"
    b0 = packet[0]
    dst = (packet[2] << 8) | packet[3]
    src = (packet[4] << 8) | packet[5]
    if b0 & 0x08:
        return f"тема {dst} от {src}, {len(packet)} Б"
    if (b0 >> 1) & 0x3 == 2 and len(packet) >= 8:
        ports = (packet[6] << 8) | packet[7]
        return f"ANET-T {src}:{ports >> 10} → {dst}:{(ports >> 4) & 0x3F}, {len(packet)} Б"
    return f"{src} → {dst}, {len(packet)} Б"


class PicoLink:
    def __init__(self, port, serial_number, verbose):
        import serial
        from serial.tools import list_ports
        self.serial = serial
        self.list_ports = list_ports
        self.port = port
        self.serial_number = serial_number
        self.verbose = verbose
        self.ser = None
        self.lock = threading.Lock()
        self.inbox = []
        self.stop_flag = False
        self.thread = threading.Thread(target=self.run, daemon=True)

    def name(self):
        return self.port or "Pico"

    def find(self):
        for p in self.list_ports.comports():
            if p.vid == PICO_VID and p.pid == PICO_PID and (
                    self.serial_number is None or p.serial_number == self.serial_number):
                return p.device
        return None

    def start(self):
        self.thread.start()

    def stop(self):
        self.stop_flag = True

    @property
    def connected(self):
        return self.ser is not None

    def write(self, upi, payload):
        with self.lock:
            if self.ser is None:
                return False
            try:
                self.ser.write(gfp_encode(upi, payload))
                return True
            except (self.serial.SerialException, OSError):
                self.close()
                return False

    def send_packet(self, packet):
        return self.write(UPI_ANET, packet)

    def take(self):
        with self.lock:
            packets, self.inbox = self.inbox, []
        return packets

    def close(self):
        ser, self.ser = self.ser, None
        if ser is not None:
            try:
                ser.close()
            except Exception:
                pass

    def run(self):
        told = False
        next_time = 0.0
        decoder = GfpDecoder()
        while not self.stop_flag:
            if self.ser is None:
                port = self.port or self.find()
                try:
                    ser = self.serial.Serial(port, timeout=0.02, write_timeout=1.0) if port else None
                except (self.serial.SerialException, OSError):
                    ser = None
                if ser is None:
                    if not told:
                        say("Pico не найдена: подключите плату с прошивкой ВС (или укажите --port)")
                        told = True
                    time.sleep(0.5)
                    continue
                ser.dtr = True
                with self.lock:
                    self.ser = ser
                told = False
                decoder = GfpDecoder()
                say(f"Pico на {port}")
            now = time.monotonic()
            if now >= next_time:
                next_time = now + TIME_PERIOD_S
                self.write(UPI_TIME, struct.pack("<Bd", MSG_TIME, time.time()))
            try:
                data = self.ser.read(max(1, self.ser.in_waiting))
            except (self.serial.SerialException, OSError, TypeError, AttributeError):
                say("Pico отключилась")
                with self.lock:
                    self.close()
                continue
            for upi, payload in decoder.feed(data):
                if upi == UPI_ANET:
                    with self.lock:
                        if len(self.inbox) < QUEUE_MAX:
                            self.inbox.append(payload)
                elif upi == UPI_LOG and (self.verbose or not routine_log(payload)):
                    say(f"[pico] {format_log(payload)}")


class SimnetLink:
    def __init__(self, url, name, bus):
        here = os.path.dirname(os.path.abspath(__file__))
        api = os.environ.get("SIMNET_NODE_PY") or os.path.join(here, "..", "..", "simnet", "api", "node", "py")
        sys.path.insert(0, os.path.abspath(api))
        import asyncio
        from simnet_node import SimnetNode
        self.asyncio = asyncio
        self.SimnetNode = SimnetNode
        self.url = url
        self.node_name = name
        self.bus = bus
        self.node = None
        self.loop = None
        self.lock = threading.Lock()
        self.inbox = []
        self.thread = threading.Thread(target=self.run_thread, daemon=True)

    def name(self):
        return f"simnet {self.url} ({self.node_name})"

    def start(self):
        self.thread.start()

    def stop(self):
        pass

    @property
    def connected(self):
        return self.node is not None

    def take(self):
        with self.lock:
            packets, self.inbox = self.inbox, []
        return packets

    def send_packet(self, packet):
        node, loop = self.node, self.loop
        if node is None or loop is None or len(packet) < 6:
            return False
        dst = ADDR_BCAST if packet[0] & 0x08 else (packet[2] << 8) | packet[3]
        frame = bytes((0, 4, dst >> 8, dst & 0xFF)) + packet
        self.asyncio.run_coroutine_threadsafe(node.send(frame), loop)
        return True

    def run_thread(self):
        self.loop = self.asyncio.new_event_loop()
        self.loop.run_until_complete(self.run())

    async def run(self):
        while True:
            node = self.SimnetNode(self.url, self.node_name, self.bus)
            try:
                await node.connect()
            except Exception as e:
                say(f"simnet: {e}")
                await self.asyncio.sleep(2)
                continue
            self.node = node
            say(f"узел {self.node_name} на шине {self.bus} simnet")
            try:
                async for frame in node:
                    if len(frame) < 4 + 6 or frame[0] != 0:
                        continue
                    nh = (frame[2] << 8) | frame[3]
                    if nh not in (SBK_ADDR, ADDR_BCAST):
                        continue
                    with self.lock:
                        if len(self.inbox) < QUEUE_MAX:
                            self.inbox.append(frame[frame[1]:])
            except Exception:
                pass
            self.node = None
            say("simnet: связь потеряна")
            await self.asyncio.sleep(1)


ENV_KEYS = ("ES_GITHUB_LOGIN", "ES_ACCOUNT_SECRET")


def dotenv_paths():
    here = os.path.dirname(os.path.abspath(__file__))
    return [os.path.join(folder, ".env") for folder in (os.getcwd(), here)]


def ask_settings(missing):
    found = [path for path in dotenv_paths() if os.path.isfile(path)]
    hint = "Логин — ваш логин GitHub, секрет — в кабинете es.ant-lab.ru, раздел «Настройки»."
    if found:
        sys.exit(f"впишите {' и '.join(missing)} в файл {found[0]} и запустите скрипт снова. {hint}")
    path = dotenv_paths()[-1]
    with open(path, "w", encoding="utf-8") as f:
        f.write("".join(f"{key}=\n" for key in ENV_KEYS))
    sys.exit(f"создан файл {path}: впишите в него логин и секрет после знаков = и запустите скрипт снова. {hint}")


def read_dotenv():
    values = {}
    for path in dotenv_paths():
        if not os.path.isfile(path):
            continue
        with open(path, encoding="utf-8-sig") as f:
            for line in f:
                line = line.strip()
                if not line or line.startswith("#") or "=" not in line:
                    continue
                key, value = line.split("=", 1)
                values.setdefault(key.strip(), value.strip().strip('"').strip("'"))
    return values


def setting(name, dotenv):
    return os.environ.get(name) or dotenv.get(name, "")


def post(url, login, secret, packets):
    body = json.dumps({"login": login, "packets": [p.hex() for p in packets], "client": f"es_link/{VERSION}"})
    req = urllib.request.Request(url, data=body.encode(), method="POST", headers={
        "Content-Type": "application/json",
        "Authorization": f"Bearer {secret}",
        "User-Agent": f"es_link/{VERSION}",
    })
    with urllib.request.urlopen(req, timeout=HTTP_TIMEOUT_S) as r:
        return json.loads(r.read().decode())


def run(a, login, secret):
    link = SimnetLink(a.es_li, a.es_li_name, a.es_li_bus) if a.es_li else PicoLink(a.port, a.ser, a.verbose)
    link.start()
    url = a.server.rstrip("/") + "/stand/api/link/"
    say(f"es_link {VERSION}: {login} → {a.server}, ВС — {link.name()}")

    last_state = None
    last_hint = None
    last_dropped = {}
    last_credit = {}
    failures = 0
    poll = 1.0
    while True:
        started = time.monotonic()
        packets = link.take()
        if last_state is not None and last_state[0] != "active":
            packets = []
        if not a.quiet:
            for p in packets:
                say(f"↑ ВС → СБК  {describe(p)}  {p.hex()}")
        try:
            reply = post(url, login, secret, packets)
        except urllib.error.HTTPError as e:
            try:
                text = json.loads(e.read().decode()).get("error", "")
            except Exception:
                text = ""
            if e.code == 401:
                sys.exit(f"сервер не принял логин и секрет: {text}. Проверьте --login и ES_ACCOUNT_SECRET")
            failures += 1
            say(f"сервер ответил {e.code} {text}; повтор через {ERROR_POLL_S:.0f} с")
            time.sleep(ERROR_POLL_S)
            continue
        except (urllib.error.URLError, OSError, ValueError) as e:
            failures += 1
            if failures == 1 or failures % 12 == 0:
                say(f"нет связи с сервером ({e}); повтор через {ERROR_POLL_S:.0f} с")
            time.sleep(ERROR_POLL_S)
            continue
        if failures:
            say("связь с сервером восстановлена")
            failures = 0

        state = reply.get("state")
        position = reply.get("position")
        if (state, position if state == "queued" else None) != last_state:
            last_state = (state, position if state == "queued" else None)
            say("состояние: " + STATES.get(state, str(state)).format(
                position=position, board=reply.get("board", "")))
            if reply.get("session_url"):
                say(f"сеанс на странице: {reply['session_url']}")
        hint = reply.get("hint")
        if state == "active" and hint and hint != last_hint:
            last_hint = hint
            say(f"подсказка: {hint}")
        dropped = reply.get("dropped") or {}
        for reason, count in dropped.items():
            if count != last_dropped.get(reason, 0):
                say(f"сервер отбросил ваши пакеты: {reason} — всего {count}")
        last_dropped = dropped
        credit = reply.get("credit") or {}
        for key, text in CREDIT:
            if credit.get(key) and not last_credit.get(key):
                say(f"зачёт: ✓ {text}")
        if reply.get("done") and not last_credit.get("done"):
            say("зачёт 6.1.1 получен и записан в кабинет")
        last_credit = dict(credit, done=reply.get("done"))

        for text in reply.get("packets") or []:
            try:
                p = bytes.fromhex(text)
            except ValueError:
                continue
            if not a.quiet:
                say(f"↓ СБК → ВС  {describe(p)}  {text}")
            link.send_packet(p)

        poll = float(reply.get("poll_s", 1.0))
        time.sleep(max(0.0, poll - (time.monotonic() - started)))


def main():
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(errors="replace")
    ap = argparse.ArgumentParser(description="ВС на Pico ⇄ es.ant-lab.ru ⇄ СБК на стенде (занятие 6.1)")
    ap.add_argument("--login", default=None, help="логин GitHub (или ES_GITHUB_LOGIN в окружении или .env)")
    ap.add_argument("--server", default=None, help=f"адрес сервера, по умолчанию {DEFAULT_SERVER}")
    ap.add_argument("--port", default=None, help="COM-порт Pico; без него — первая Pico по USB")
    ap.add_argument("--ser", default=None, help="серийный номер Pico, если подключено несколько")
    ap.add_argument("--quiet", action="store_true", help="не печатать каждый пакет")
    ap.add_argument("--verbose", action="store_true", help="печатать и служебный журнал XCP прошивки")
    ap.add_argument("--es-li", default=None, metavar="WS_URL", help="вместо Pico — имитатор es-li через simnet")
    ap.add_argument("--es-li-name", default="gw")
    ap.add_argument("--es-li-bus", default="anet")
    a = ap.parse_args()

    dotenv = read_dotenv()
    login = a.login or setting("ES_GITHUB_LOGIN", dotenv)
    secret = setting("ES_ACCOUNT_SECRET", dotenv)
    a.server = a.server or setting("ES_SERVER", dotenv) or DEFAULT_SERVER
    missing = [key for key, value in zip(ENV_KEYS, (login, secret)) if not value]
    if missing:
        ask_settings(missing)
    try:
        run(a, login, secret)
    except KeyboardInterrupt:
        say("остановлено")


if __name__ == "__main__":
    main()
