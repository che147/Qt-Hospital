# -*- coding: utf-8 -*-
"""按窗口标题截取整个窗口（含标题栏），DPI 感知，150% 缩放不会截歪。
用法: python winshot.py "窗口标题关键字" 输出.png
"""
import ctypes
import sys
from ctypes import wintypes

from PIL import ImageGrab

ctypes.windll.shcore.SetProcessDpiAwareness(2)
user32 = ctypes.windll.user32
dwmapi = ctypes.windll.dwmapi

keyword = sys.argv[1]
out = sys.argv[2]

found = []


def enum_proc(hwnd, _):
    if not user32.IsWindowVisible(hwnd):
        return True
    length = user32.GetWindowTextLengthW(hwnd)
    if length == 0:
        return True
    buf = ctypes.create_unicode_buffer(length + 1)
    user32.GetWindowTextW(hwnd, buf, length + 1)
    if keyword in buf.value:
        found.append((hwnd, buf.value))
    return True


WNDENUMPROC = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
user32.EnumWindows(WNDENUMPROC(enum_proc), 0)

if not found:
    print("window not found:", keyword)
    sys.exit(1)

hwnd, title = found[0]
rect = wintypes.RECT()
# 9 = DWMWA_EXTENDED_FRAME_BOUNDS，取不含阴影的真实边界
if dwmapi.DwmGetWindowAttribute(hwnd, 9, ctypes.byref(rect), ctypes.sizeof(rect)) != 0:
    user32.GetWindowRect(hwnd, ctypes.byref(rect))

img = ImageGrab.grab(bbox=(rect.left, rect.top, rect.right, rect.bottom), all_screens=True)
img.save(out)
print(f"{title} -> {out} size={img.size} origin=({rect.left},{rect.top})")
