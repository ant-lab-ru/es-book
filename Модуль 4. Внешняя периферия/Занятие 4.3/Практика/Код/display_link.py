"""Обмен с дисплеем через USB. Нужен pyserial."""

import argparse
from datetime import datetime
from pathlib import Path
import re
import time

import serial
from serial.tools import list_ports


def open_pico(requested=None):
    boards = [port for port in list_ports.comports()
              if (port.vid, port.pid) == (0x2E8A, 0x000A)
              and (requested is None or port.device == requested)]
    if len(boards) != 1:
        raise ValueError("Подключите одну Pico или укажите её порт через --port.")
    return boards[0], serial.Serial(boards[0].device, timeout=0.1, write_timeout=1)


def run_check(stage, check):
    task = f"4.3.{stage}"
    parser = argparse.ArgumentParser(description=f"Проверка {task} по USB. Нужен pyserial.")
    parser.add_argument("--port", help="Порт Pico")
    args = parser.parse_args()
    path = Path(__file__).with_name(f"device-4-3-{stage}.log")

    try:
        board, port = open_pico(args.port)
        with port, path.open("w", encoding="utf-8") as log:
            print(f"задание: {task}\nпроект: 431-display", file=log)
            print(f"устройство: {board.vid:04x}:{board.pid:04x}", file=log)
            print(f"серийный номер: {board.serial_number}", file=log)
            print(f"порт: {board.device}", file=log)
            print(f"начало: {datetime.now().isoformat(timespec='seconds')}", file=log)
            check(DisplayLink(port, log))
            print(f"Проверка {task} прошла", file=log)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(f"Проверка {task} прошла. Журнал {path.name}")


class DisplayLink:
    def __init__(self, port, log=None):
        self.port = port
        self.log = log
        self.started = time.monotonic()

    def record(self, line):
        if self.log is not None:
            elapsed = time.monotonic() - self.started
            print(f"{elapsed:8.3f} {line}", file=self.log)

    def command(self, command, expected=r"OK"):
        self.record(f"--> {command}")
        self.port.write((command + "\n").encode("ascii"))
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline:
            reply = self.port.readline().decode("ascii", "replace").rstrip("\r\n")
            if reply:
                self.record(f"<-- {reply}")
            if reply.startswith(("OK", "ERR_", "error: ")):
                match = re.fullmatch(expected, reply)
                if match is None:
                    raise ValueError(f"{command} → {reply}. Ожидалось {expected}.")
                return match
        raise ValueError(f"Нет ответа на {command}.")

    def size(self):
        match = self.command("disp_size", r"OK ([1-9][0-9]*) ([1-9][0-9]*)")
        return tuple(map(int, match.groups()))

    def paint(self, data, width, height, canvas):
        screen_w, screen_h = canvas
        if not (0 < width <= screen_w and 0 < height <= screen_h
                and len(data) == 3 * width * height):
            raise ValueError("Размер данных RGB или области не соответствует экрану.")

        x0, y0 = (screen_w - width) // 2, (screen_h - height) // 2
        for offset in range(0, len(data), 3):
            y, x = divmod(offset // 3, width)
            color = data[offset:offset + 3].hex().upper()
            self.command(f"disp_px {x0 + x} {y0 + y} 0x{color}")
