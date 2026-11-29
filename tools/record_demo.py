# -*- coding: utf-8 -*-
"""录制实验三的测试视频。

做法：用 --demo --slow 启动程序，让它自己走完整流程；录制脚本按固定帧率抓窗口画面，
开头画标题帧，结尾拼上 GitHub 提交记录，最后交给 ffmpeg 编码成 mp4。

用法: python record_demo.py <输出mp4路径>
"""
import ctypes
import subprocess
import sys
import time
from ctypes import wintypes

import imageio_ffmpeg
from PIL import Image, ImageDraw, ImageFont, ImageGrab

ctypes.windll.shcore.SetProcessDpiAwareness(2)
user32 = ctypes.windll.user32
dwmapi = ctypes.windll.dwmapi

APP = r"C:\Users\11479\WorkBuddy\2026-11-23-19-54-30\HospitalApp\build\release\HospitalApp.exe"
SHOTS = r"C:\Users\11479\WorkBuddy\2026-11-23-19-54-30\HospitalApp\shots"
OUT = sys.argv[1]

FPS = 12
TARGET = (1440, 964)      # 成片尺寸
FONT = r"C:\Windows\Fonts\msyh.ttc"
BG = "#f4f5f7"


def make_cursor(size=30):
    """画一个 Windows 风格的箭头指针，录制时贴到鼠标位置上"""
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    k = size / 24.0
    pts = [(0, 0), (0, 19), (4.6, 14.6), (7.6, 21.2), (10.8, 19.7), (7.8, 13.4), (13.2, 13.2)]
    d.polygon([(x * k, y * k) for x, y in pts], fill=(255, 255, 255, 255), outline=(20, 20, 20, 255))
    return img


CURSOR = make_cursor()


def cursor_pos():
    p = wintypes.POINT()
    user32.GetCursorPos(ctypes.byref(p))
    return p.x, p.y


def find_window(keyword):
    found = []

    def cb(h, _):
        if not user32.IsWindowVisible(h):
            return True
        n = user32.GetWindowTextLengthW(h)
        if n == 0:
            return True
        b = ctypes.create_unicode_buffer(n + 1)
        user32.GetWindowTextW(h, b, n + 1)
        if keyword in b.value:
            found.append(h)
        return True

    user32.EnumWindows(ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)(cb), 0)
    return found[0] if found else None


def window_rect(hwnd):
    r = wintypes.RECT()
    if dwmapi.DwmGetWindowAttribute(hwnd, 9, ctypes.byref(r), ctypes.sizeof(r)) != 0:
        user32.GetWindowRect(hwnd, ctypes.byref(r))
    return r.left, r.top, r.right, r.bottom


def title_frame(size, line1, line2, line3=""):
    w, h = size
    img = Image.new("RGB", (w, h), BG)
    d = ImageDraw.Draw(img)
    scale = w / 1440
    f1 = ImageFont.truetype(FONT, int(52 * scale))
    f2 = ImageFont.truetype(FONT, int(30 * scale))
    f3 = ImageFont.truetype(FONT, int(24 * scale))

    def center(text, font, y, color):
        tw = d.textbbox((0, 0), text, font=font)[2]
        d.text(((w - tw) / 2, y * scale), text, font=font, fill=color)

    center(line1, f1, 340, "#1f2329")
    center(line2, f2, 440, "#2f6fed")
    if line3:
        center(line3, f3, 510, "#5a6472")
    return img


def fit(img, size, bg="#ffffff"):
    w, h = size
    ratio = min(w / img.width, h / img.height)
    img = img.resize((int(img.width * ratio), int(img.height * ratio)), Image.LANCZOS)
    canvas = Image.new("RGB", (w, h), bg)
    canvas.paste(img, ((w - img.width) // 2, (h - img.height) // 2))
    return canvas


def main():
    ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()

    app = subprocess.Popen([APP, "--demo",
                            r"C:\Users\11479\WorkBuddy\2026-11-23-19-54-30\HospitalApp\shots_video",
                            "--slow"])

    hwnd = None
    for _ in range(60):
        time.sleep(0.25)
        hwnd = find_window("医院诊疗系统")
        if hwnd:
            break
    if not hwnd:
        print("window not found")
        app.kill()
        return

    user32.SetWindowPos(hwnd, -1, 0, 0, 0, 0, 0x0001 | 0x0002)   # 置顶，避免被遮挡
    user32.SetForegroundWindow(hwnd)
    time.sleep(0.6)

    left, top, right, bottom = window_rect(hwnd)
    cap_w = (right - left) // 2 * 2
    cap_h = (bottom - top) // 2 * 2
    cap = (cap_w, cap_h)
    print("capture", cap)

    proc = subprocess.Popen(
        [ffmpeg, "-y", "-loglevel", "error",
         "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{cap_w}x{cap_h}", "-r", str(FPS), "-i", "-",
         "-an", "-vf", f"scale={TARGET[0]}:{TARGET[1]}:flags=lanczos",
         "-c:v", "libx264", "-preset", "veryfast", "-crf", "21",
         "-pix_fmt", "yuv420p", "-movflags", "+faststart", OUT],
        stdin=subprocess.PIPE)

    def push(img):
        if img.size != cap:
            canvas = Image.new("RGB", cap, BG)
            canvas.paste(img.crop((0, 0, min(img.width, cap_w), min(img.height, cap_h))), (0, 0))
            img = canvas
        proc.stdin.write(img.convert("RGB").tobytes())

    # 开头标题
    for _ in range(FPS * 2):
        push(title_frame(cap, "医院诊疗系统用户信息管理", "Qt 应用程序开发 实验三",
                         "翁丞贤  2023415100130  24软件工程4班"))

    interval = 1.0 / FPS
    frames = 0
    t_start = time.time()
    # 抓帧偶尔比 1/FPS 慢，这里按“时间槽”补帧：
    # 抓一帧就把到当前时刻为止该显示的所有槽位都用这一帧填满，
    # 这样视频时长始终等于真实时长，播放速度不会被压缩
    while app.poll() is None:
        try:
            shot = ImageGrab.grab(bbox=(left, top, left + cap_w, top + cap_h), all_screens=True)
        except Exception:
            break
        cx, cy = cursor_pos()
        if left <= cx < left + cap_w and top <= cy < top + cap_h:
            shot = shot.convert("RGB")
            shot.paste(CURSOR, (cx - left, cy - top), CURSOR)

        slot = int((time.time() - t_start) / interval) + 1
        while frames < slot:
            push(shot)
            frames += 1

        nxt = t_start + frames * interval
        now = time.time()
        if nxt > now:
            time.sleep(min(nxt - now, interval))

    # 结尾：GitHub 提交记录
    try:
        gh = fit(Image.open(f"{SHOTS}\\50_github_repo.png"), cap)
        for _ in range(FPS * 4):
            push(gh)
    except Exception as e:
        print("github still skipped:", e)

    proc.stdin.close()
    proc.wait()
    app.wait(timeout=20)
    print(f"frames={frames} demo≈{frames / FPS:.1f}s -> {OUT}")


if __name__ == "__main__":
    main()
