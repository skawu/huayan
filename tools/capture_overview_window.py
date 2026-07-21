import subprocess
import time
import os
import win32gui
import win32con
from PIL import ImageGrab

exe_path = r"F:\workspace\scada\workbuddy\huayan\build\bin\HuayanPrototypeReview.exe"
screenshot_path = r"F:\workspace\scada\workbuddy\huayan\designer_screenshot_now.png"
window_title = "Huayan Designer"

env = dict(os.environ)
env['PATH'] = r"F:\workspace\scada\workbuddy\huayan\build\bin;C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;" + env.get('PATH', '')

print(f"Starting {exe_path}...")
proc = subprocess.Popen(exe_path, cwd=r"F:\workspace\scada\workbuddy\huayan\build\bin", env=env)
print(f"PID: {proc.pid}")

# Wait for window to appear
hwnd = 0
for attempt in range(30):
    hwnd = win32gui.FindWindow(None, window_title)
    if hwnd != 0:
        print(f"Window found (attempt {attempt + 1}): {hwnd}")
        break
    time.sleep(0.5)

if hwnd != 0:
    # Show, restore and set topmost to bring it above WorkBuddy
    win32gui.ShowWindow(hwnd, win32con.SW_RESTORE)
    win32gui.SetWindowPos(hwnd, win32con.HWND_TOPMOST, 0, 0, 1440, 900,
                          win32con.SWP_SHOWWINDOW)
    time.sleep(1.5)
    # Remove topmost after capture region is determined
    try:
        left, top, right, bottom = win32gui.GetClientRect(hwnd)
        cl, ct = win32gui.ClientToScreen(hwnd, (left, top))
        cr, cb = win32gui.ClientToScreen(hwnd, (right, bottom))
        print(f"Client rect on screen: ({cl}, {ct}, {cr}, {cb})")
        bbox = (cl, ct, cr, cb)
    except Exception as e:
        print(f"Window rect failed: {e}, using full screen fallback")
        bbox = None

    win32gui.SetWindowPos(hwnd, win32con.HWND_NOTOPMOST, 0, 0, 0, 0,
                          win32con.SWP_NOMOVE | win32con.SWP_NOSIZE | win32con.SWP_SHOWWINDOW)
else:
    print("Window not found, using full screen fallback")
    bbox = None

# Capture
if bbox:
    screenshot = ImageGrab.grab(bbox=bbox)
else:
    screenshot = ImageGrab.grab()
screenshot.save(screenshot_path)
print(f"Screenshot saved to: {screenshot_path}")

print("Waiting 2 seconds before terminating...")
time.sleep(2)
proc.terminate()
try:
    proc.wait(timeout=5)
except:
    proc.kill()

print("Done.")
