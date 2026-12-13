"""Проверка 5.1.1 метеостанции по USB. Нужен pyserial."""

import argparse
from datetime import datetime
from pathlib import Path
import re
import time

import serial
from serial.tools import list_ports


SAMPLE = r"OK (-?\d+\.\d) C, (\d+) mm Hg, (\d+\.\d) %RH"
REPLY = ("OK", "ERR_", "error: ")


class Check:
    def __init__(self, port, log):
        self.port = port
        self.log = log
        self.started = time.monotonic()

    def record(self, line):
        print(line)
        elapsed = time.monotonic() - self.started
        print(f"{elapsed:8.3f} {line}", file=self.log, flush=True)

    def read(self):
        line = self.port.readline().decode("utf-8", errors="replace").strip()
        if line:
            self.record(f"<-- {line}")
        return line

    def send(self, command):
        self.record(f"--> {command}")
        self.port.write((command + "\n").encode("ascii"))

    def command(self, command, expected=r"OK"):
        self.send(command)
        deadline = time.monotonic() + 2
        while time.monotonic() < deadline:
            line = self.read()
            if line.startswith(REPLY):
                match = re.fullmatch(expected, line)
                if match is None:
                    raise ValueError(f"{command} → {line}. Ожидалось {expected}")
                return match
        raise ValueError(f"Нет ответа на {command}")

    def help(self):
        self.send("help")
        lines = []
        deadline = time.monotonic() + 2
        while time.monotonic() < deadline:
            line = self.read()
            if line:
                lines.append(line.split()[0])
                deadline = time.monotonic() + 0.3
        for name in ("version", "measure"):
            if name not in lines:
                raise ValueError(f"В ответе help нет команды {name}")

    def measure(self):
        match = self.command("measure", SAMPLE)
        temperature, pressure, humidity = float(match[1]), int(match[2]), float(match[3])
        if not -40 <= temperature <= 85:
            raise ValueError(f"Температура {temperature} °C вне диапазона датчика")
        if not 600 <= pressure <= 850:
            raise ValueError(f"Давление {pressure} mm Hg вне диапазона 600–850")
        if not 0 <= humidity <= 100:
            raise ValueError(f"Влажность {humidity} %RH вне диапазона 0–100")


def check_station(check):
    check.command("version", r"OK 511-weather-station")
    check.help()
    check.command("measure 1", r"ERR_ARGS")
    check.measure()
    reply = check.command("time_set 2026-12-09 16:20:30", r"OK|error: unknown command 'time_set', try help")
    if reply[0] != "OK":
        check.record("Команды time_set нет. Ф4 не проверяется.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="Порт Pico, если найдено несколько плат")
    args = parser.parse_args()

    ports = [p for p in list_ports.comports()
             if (p.vid, p.pid) == (0x2e8a, 0x000a)
             and (args.port is None or p.device == args.port)]
    if len(ports) != 1:
        parser.error("Нужна одна подключённая Pico. При нескольких платах укажите --port.")

    board = ports[0]
    path = Path(__file__).with_name("device-5-1-1.log")
    try:
        with serial.Serial(board.device, timeout=0.1, write_timeout=1) as port, \
                path.open("w", encoding="utf-8") as log:
            print("задание: 5.1.1\nпроект: 511-weather-station", file=log)
            print(f"устройство: {board.vid:04x}:{board.pid:04x}", file=log)
            print(f"серийный номер: {board.serial_number}", file=log)
            print(f"порт: {board.device}", file=log)
            print(f"начало: {datetime.now().isoformat(timespec='seconds')}", file=log)
            time.sleep(0.2)
            port.reset_input_buffer()
            check = Check(port, log)
            try:
                check_station(check)
            except ValueError as error:
                check.record(f"Проверка прервана. {error}")
                raise
            check.record("Проверка 5.1.1 пройдена")
    except (ValueError, serial.SerialException) as error:
        raise SystemExit(str(error)) from error
    print(f"Обмен записан в {path}")


if __name__ == "__main__":
    main()
