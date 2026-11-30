"""Проверка 4.2.1 инициализации BME280 по USB. Нужен pyserial."""

import argparse
from datetime import datetime
import re
import time
from pathlib import Path

import serial
from serial.tools import list_ports


STATUS = r"BME280_[A-Z_]+(?: .*)?"


class Check:
    def __init__(self, port, log, address):
        self.port = port
        self.log = log
        self.address = address
        self.free = "0x77" if address == "0x76" else "0x76"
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

    def fail_init(self):
        self.command("bme_init " + self.free, "BME280_IO_ERROR",
                     "Не удалось прочитать регистр ID")


def check_init(check):
    check.command("bme_id", "BME280_NOT_INITIALIZED")
    check.command("read_regs 0xD0 1", "BME280_NOT_INITIALIZED")
    check.init()
    check.command("bme_id")
    check.command("read_regs 0xD0 1", "BME280_OK 0x60")
    check.fail_init()
    check.command("read_regs 0xD0 1", "BME280_NOT_INITIALIZED")
    check.init()
    check.command("read_regs 0xD0 1", "BME280_OK 0x60")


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
    path = Path("device-4-2-1.log")
    try:
        with serial.Serial(board.device, timeout=0.1, write_timeout=1) as port, \
                path.open("w", encoding="utf-8") as log:
            print("задание: 4.2.1\nпроект: 421-bme", file=log)
            print(f"устройство: {board.vid:04x}:{board.pid:04x}", file=log)
            print(f"серийный номер: {board.serial_number}", file=log)
            print(f"порт: {board.device}", file=log)
            print(f"начало: {datetime.now().isoformat(timespec='seconds')}", file=log)
            time.sleep(0.2)
            port.reset_input_buffer()
            check = Check(port, log, args.address)
            try:
                check_init(check)
            except ValueError as error:
                check.record(f"Проверка прервана. {error}")
                raise
            check.record("Проверка 4.2.1 пройдена")
    except (ValueError, serial.SerialException) as error:
        raise SystemExit(str(error)) from error
    print(f"Обмен записан в {path}")


if __name__ == "__main__":
    main()
