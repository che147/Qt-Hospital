# -*- coding: utf-8 -*-
"""按屏幕矩形截屏保存，用于收集实验截图。
用法: python shot.py 输出名 x y w h
坐标是物理像素（脚本已声明 DPI 感知，150% 缩放不会截歪）。
"""
import ctypes
import sys
from PIL import ImageGrab

ctypes.windll.shcore.SetProcessDpiAwareness(2)

out = sys.argv[1]
x, y, w, h = (int(v) for v in sys.argv[2:6])
img = ImageGrab.grab(bbox=(x, y, x + w, y + h), all_screens=True)
img.save(out)
print(f"saved {out} {img.size}")
