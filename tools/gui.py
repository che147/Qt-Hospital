# -*- coding: utf-8 -*-
"""GUI 自动化小工具：按物理像素点击、按键、粘贴文本。
用法示例：
    python gui.py click 849 248
    python gui.py key enter
    python gui.py paste 张三
"""
import ctypes
import sys
import time
from ctypes import wintypes

ctypes.windll.shcore.SetProcessDpiAwareness(2)
user32 = ctypes.windll.user32

MOUSEEVENTF_LEFTDOWN = 0x0002
MOUSEEVENTF_LEFTUP = 0x0004
KEYEVENTF_KEYUP = 0x0002

VK = {
    "enter": 0x0D, "tab": 0x09, "esc": 0x1B, "space": 0x20,
    "backspace": 0x08, "delete": 0x2E, "f2": 0x71, "f5": 0x74,
    "left": 0x25, "up": 0x26, "right": 0x27, "down": 0x28,
    "home": 0x24, "end": 0x23,
}


def click(x, y, times=1, interval=0.05):
    user32.SetCursorPos(int(x), int(y))
    time.sleep(0.08)
    for i in range(times):
        user32.mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0)
        user32.mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0)
        if i + 1 < times:
            time.sleep(interval)
    time.sleep(0.25)


def key(name):
    name = name.lower()
    if name in VK:
        vk = VK[name]
    elif len(name) == 1:
        vk = user32.VkKeyScanW(ord(name)) & 0xFF
    else:
        raise SystemExit(f"unknown key: {name}")
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.05)
    user32.keybd_event(vk, 0, KEYEVENTF_KEYUP, 0)
    time.sleep(0.15)


def hotkey(mod, name):
    mods = {"ctrl": 0x11, "alt": 0x12, "shift": 0x10}
    mv = mods[mod.lower()]
    vk = VK[name.lower()] if name.lower() in VK else user32.VkKeyScanW(ord(name)) & 0xFF
    user32.keybd_event(mv, 0, 0, 0)
    user32.keybd_event(vk, 0, 0, 0)
    user32.keybd_event(vk, 0, KEYEVENTF_KEYUP, 0)
    user32.keybd_event(mv, 0, KEYEVENTF_KEYUP, 0)
    time.sleep(0.2)


def paste(text):
    # 通过剪贴板粘贴，中文不会丢
    user32.OpenClipboard(0)
    user32.EmptyClipboard()
    data = text.encode("utf-16-le") + b"\x00\x00"
    GMEM_MOVEABLE = 0x0002
    h = ctypes.windll.kernel32.GlobalAlloc(GMEM_MOVEABLE, len(data))
    p = ctypes.windll.kernel32.GlobalLock(h)
    ctypes.memmove(p, data, len(data))
    ctypes.windll.kernel32.GlobalUnlock(h)
    CF_UNICODETEXT = 13
    user32.SetClipboardData(CF_UNICODETEXT, h)
    user32.CloseClipboard()
    time.sleep(0.12)
    hotkey("ctrl", "v")


if __name__ == "__main__":
    cmd = sys.argv[1]
    if cmd == "click":
        click(int(sys.argv[2]), int(sys.argv[3]),
              int(sys.argv[4]) if len(sys.argv) > 4 else 1)
    elif cmd == "key":
        key(sys.argv[2])
    elif cmd == "hotkey":
        hotkey(sys.argv[2], sys.argv[3])
    elif cmd == "paste":
        paste(sys.argv[2])
    else:
        raise SystemExit("unknown command")
