"""Проверка размера дисплея и заливки экрана."""

from display_link import run_check


def check(link):
    link.command("disp_test_bus", r"OK MADCTL 0x48 0xA8 RESTORED")
    link.command("disp_size", r"OK 240 320")
    link.command("disp_size 1", r"ERR_ARGS")
    link.command("disp_screen 0xFFEEDD")
    link.command("disp_screen FFEEDD", r"ERR_ARGS")


if __name__ == "__main__":
    run_check(2, check)
