"""Проверка 4.2.4 телеметрии BME280 по USB. Нужен pyserial."""

import argparse
from datetime import datetime
import re
import time
from pathlib import Path

import serial
from serial.tools import list_ports


SAMPLE = r"BME280_OK -?\d+\.\d{2} °C, [1-9]\d* Pa, (\d+\.\d{3}) %RH"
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

    def telemetry(self, expected, timeout=3):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            line = self.read()
            if "TM " in line:
                reply = line.split("TM ", 1)[1]
                if not re.fullmatch(expected, reply):
                    raise ValueError(f"Неожиданная телеметрия: {reply}")
                return time.monotonic()
        raise ValueError("Нет строки телеметрии")

    def quiet(self, duration):
        deadline = time.monotonic() + duration
        while time.monotonic() < deadline:
            if "TM " in self.read():
                raise ValueError("Телеметрия должна быть выключена")

    def init(self):
        self.command("bme_init " + self.address)

    def fail_init(self):
        self.command("bme_init " + self.free, "BME280_IO_ERROR",
                     "Не удалось прочитать регистр ID")


def check_telemetry(check):
    check.quiet(1.1)
    check.init()
    try:
        for period in (1000, 2000):
            check.command(f"bme_tm {period}")
            first = check.telemetry(SAMPLE)
            check.command("bme_id")
            second = check.telemetry(SAMPLE)
            interval = second - first
            if abs(interval - period / 1000) > 0.35:
                raise ValueError(f"Период {interval:.3f} с. Ожидалось {period / 1000:g} с")

        check.command("bme_tm 1000")
        check.fail_init()
        check.telemetry("BME280_IO_ERROR")
        check.telemetry("BME280_IO_ERROR")
        check.init()
        check.telemetry(SAMPLE)
        check.command("bme_tm 0")
        check.quiet(1.1)
        check.command("measure", SAMPLE)
    finally:
        check.command("bme_tm 0")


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
    path = Path("device-4-2-4.log")
    try:
        with serial.Serial(board.device, timeout=0.1, write_timeout=1) as port, \
                path.open("w", encoding="utf-8") as log:
            print("задание: 4.2.4\nпроект: 421-bme", file=log)
            print(f"устройство: {board.vid:04x}:{board.pid:04x}", file=log)
            print(f"серийный номер: {board.serial_number}", file=log)
            print(f"порт: {board.device}", file=log)
            print(f"начало: {datetime.now().isoformat(timespec='seconds')}", file=log)
            time.sleep(0.2)
            port.reset_input_buffer()
            check = Check(port, log, args.address)
            try:
                check_telemetry(check)
            except ValueError as error:
                check.record(f"Проверка прервана. {error}")
                raise
            check.record("Проверка 4.2.4 пройдена")
    except (ValueError, serial.SerialException) as error:
        raise SystemExit(str(error)) from error
    print(f"Обмен записан в {path}")


if __name__ == "__main__":
    main()
