"""Проверка 4.2.2 однократного измерения BME280 по USB. Нужен pyserial."""

import argparse
from datetime import datetime
import re
import time
from pathlib import Path

import serial
from serial.tools import list_ports


RAW = r"BME280_OK (\d+) (\d+) (\d+)"
STATUS = r"BME280_[A-Z_]+(?: .*)?"


class Check:
    def __init__(self, port, log, address):
        self.port = port
        self.log = log
        self.address = address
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

    def command(self, command, expected="BME280_OK", message=None):
        self.record(f"--> {command}")
        self.port.write((command + "\n").encode("ascii"))
        deadline = time.monotonic() + 2
        observed = False
        while time.monotonic() < deadline:
            line = self.read()
            if line == message:
                observed = True
            if re.fullmatch(STATUS, line):
                match = re.fullmatch(expected, line)
                if not match or (message is not None and not observed):
                    raise ValueError(f"{command} → {line}. Ожидалось {expected}")
                return match
        raise ValueError(f"Нет ответа на {command}")

    def init(self):
        self.command("bme_init " + self.address)


def check_raw(check):
    check.init()
    check.command("write_reg 0xE0 0xB6")
    deadline = time.monotonic() + 2
    while True:
        register = check.command("read_regs 0xF3 1", r"BME280_OK (0x[0-9A-F]{2})")
        if not int(register[1], 16) & 1:
            break
        if time.monotonic() >= deadline:
            raise ValueError("Сброс не завершился")

    check.command("write_reg 0xF2 0x01")
    check.command("write_reg 0xF4 0x25")
    time.sleep(0.02)
    check.command("read_regs 0xF4 1", "BME280_OK 0x24")
    expected = r"BME280_OK(?: 0x[0-9A-F]{2}){8}"
    first = check.command("read_regs 0xF7 8", expected)[0]
    check.command("read_regs 0xF7 8", re.escape(first))
    check.command("bme_raw", "BME280_BAD_ARGUMENT")
    check.init()
    raw = check.command("bme_raw", RAW)
    if any(not 0 <= int(raw[i]) <= limit
           for i, limit in enumerate((0xfffff, 0xfffff, 0xffff), 1)):
        raise ValueError("Отсчёт не помещается в поле данных датчика")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="Порт Pico, если найдено несколько плат")
    parser.add_argument("--address", choices=("0x76", "0x77"), default="0x76")
    args = parser.parse_args()

    ports = [p for p in list_ports.comports()
             if (p.vid, p.pid) == (0x2e8a, 0x000a)
             and (args.port is None or p.device == args.port)]
    if len(ports) != 1:
        parser.error("Нужна одна подключённая Pico. При нескольких платах укажите --port.")

    board = ports[0]
    path = Path("device-4-2-2.log")
    try:
        with serial.Serial(board.device, timeout=0.1, write_timeout=1) as port, \
                path.open("w", encoding="utf-8") as log:
            print("задание: 4.2.2\nпроект: 421-bme", file=log)
            print(f"устройство: {board.vid:04x}:{board.pid:04x}", file=log)
            print(f"серийный номер: {board.serial_number}", file=log)
            print(f"порт: {board.device}", file=log)
            print(f"начало: {datetime.now().isoformat(timespec='seconds')}", file=log)
            time.sleep(0.2)
            port.reset_input_buffer()
            check = Check(port, log, args.address)
            try:
                check_raw(check)
            except ValueError as error:
                check.record(f"Проверка прервана. {error}")
                raise
            check.record("Проверка 4.2.2 пройдена")
    except (ValueError, serial.SerialException) as error:
        raise SystemExit(str(error)) from error
    print(f"Обмен записан в {path}")


if __name__ == "__main__":
    main()
