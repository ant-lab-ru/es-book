"""Проверка обмена с ILI9341 и управления подсветкой."""

from display_link import run_check


def check(link):
    link.command("version", r"OK 431-display")
    link.command("no_such_command", r"error: unknown command 'no_such_command', try help")
    link.command("disp_test_bus", r"OK MADCTL 0x48 0xA8 RESTORED")
    link.command("disp_test_bus 1", r"ERR_ARGS")
    link.command("disp_id", r"OK ID 0x(?!(?:0000|FFFF)$)[0-9A-F]{4}|ERR_DISPLAY")
    link.command("disp_id 1", r"ERR_ARGS")
    link.command("disp_backlight 0")
    link.command("disp_backlight 1")
    link.command("disp_backlight 2", r"ERR_ARGS")


if __name__ == "__main__":
    run_check(1, check)
