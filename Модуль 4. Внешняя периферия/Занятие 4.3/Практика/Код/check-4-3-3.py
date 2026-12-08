"""Проверка команд рисования фигур и границ экрана."""

from display_link import run_check


def check(link):
    link.command("disp_test_bus", r"OK MADCTL 0x48 0xA8 RESTORED")
    link.command("disp_size", r"OK 240 320")
    link.command("disp_screen 0xFFEEDD")
    link.command("disp_px 0 0 0xFF0000")
    link.command("disp_px 239 319 0xFF0000")
    link.command("disp_line 0 0 5 4 0xFF0000")
    link.command("disp_rect 0 0 240 320 0x0000FF")
    link.command("disp_rect 239 318 1 2 0x0000FF")
    link.command("disp_frect 6 3 4 2 0x00ff00")

    link.command("disp_px 240 0 0x000000", r"ERR_DISPLAY")
    link.command("disp_px 0 320 0x000000", r"ERR_DISPLAY")
    link.command("disp_line 0 0 240 4 0xFF0000", r"ERR_DISPLAY")
    link.command("disp_rect 239 319 2 1 0x000000", r"ERR_DISPLAY")
    link.command("disp_frect 0 0 0 2 0x000000", r"ERR_DISPLAY")
    link.command("disp_frect 65535 0 2 1 0x000000", r"ERR_DISPLAY")

    link.command("disp_px -1 0 0x000000", r"ERR_ARGS")
    link.command("disp_px 65536 0 0x000000", r"ERR_ARGS")
    link.command("disp_px 0 0 FFEEDD", r"ERR_ARGS")
    link.command("disp_px 0 0 0xFFEEDD1", r"ERR_ARGS")
    link.command("disp_rect 0 0 2 2", r"ERR_ARGS")


if __name__ == "__main__":
    run_check(3, check)
