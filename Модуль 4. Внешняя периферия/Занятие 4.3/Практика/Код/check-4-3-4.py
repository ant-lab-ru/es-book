"""Проверка текстового API, переноса и нижней границы экрана."""

from display_link import run_check


def check(link):
    link.command("disp_test_bus", r"OK MADCTL 0x48 0xA8 RESTORED")
    link.command("disp_size", r"OK 240 320")
    link.command('disp_text 20 60 0xFFEEDD 0x000000 "T = 23.5 C"')
    link.command('disp_text 20 78 0xFFFFFF 0x245980 "A  B"')
    link.command(r'disp_text 205 307 0xFFFFFF 0x000000 "A\"B\\C"')
    link.command('disp_text 219 307 0xFFFFFF 0x000000 "A  B"', r"ERR_DISPLAY")
    link.command("disp_text 233 307 0xFFFFFF 0x000000 2")
    link.command("disp_text 234 307 0xFFFFFF 0x000000 2", r"ERR_DISPLAY")
    link.command("disp_text 233 308 0xFFFFFF 0x000000 2", r"ERR_DISPLAY")
    link.command("disp_text 233 294 0xFFFFFF 0x000000 AB")
    link.command("disp_text 233 307 0xFFFFFF 0x000000 CD", r"ERR_DISPLAY")
    link.command("disp_text 0 0 0xFFFFFF 0x000000", r"ERR_ARGS")
    link.command('disp_text 0 0 0xFFFFFF 0x000000 "AB', r"ERR_ARGS")
    prefix = 'disp_text 0 0 0xFFFFFF 0x000000 "'
    text = "A" * (127 - len(prefix) - 1)
    link.command(prefix + text + '"')
    link.command(prefix + text + 'A"', r"error: command longer than 127 characters or 8 arguments")
    link.command("disp_text 20 96 0xFFFFFF 0x000000 OK")


if __name__ == "__main__":
    run_check(4, check)
