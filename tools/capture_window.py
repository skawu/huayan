import ctypes, ctypes.wintypes, time
from PIL import ImageGrab
import os

# Find Huayan Designer window
def find_window():
    windows = []
    def enum(hwnd, _):
        if ctypes.windll.user32.IsWindowVisible(hwnd):
            length = ctypes.windll.user32.GetWindowTextLengthW(hwnd) + 1
            buf = ctypes.create_unicode_buffer(length)
            ctypes.windll.user32.GetWindowTextW(hwnd, buf, length)
            title = buf.value
            if title and ("Huayan" in title or "Designer" in title):
                cls_buf = ctypes.create_unicode_buffer(256)
                ctypes.windll.user32.GetClassNameW(hwnd, cls_buf, 256)
                # Only match Qt windows (not other apps)
                if 'Qt' in cls_buf.value:
                    rect = ctypes.wintypes.RECT()
                    ctypes.windll.user32.GetWindowRect(hwnd, ctypes.byref(rect))
                    windows.append({
                        "hwnd": hwnd,
                        "title": title,
                        "rect": (rect.left, rect.top, rect.right, rect.bottom),
                        "cls": cls_buf.value
                    })
        return True
    EnumFunc = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_int, ctypes.c_int)
    ctypes.windll.user32.EnumWindows(EnumFunc(enum), 0)
    return windows

wins = find_window()
print(f"Found {len(wins)} Qt Designer windows:")
for w in wins:
    print(f"  HWND={w['hwnd']}, title={w['title']}, rect={w['rect']}, class={w.get('cls')}")

if wins:
    hwnd = wins[0]['hwnd']
    
    # Restore if minimized, show normally
    SW_RESTORE = 9
    SW_SHOW = 5
    ctypes.windll.user32.ShowWindow(hwnd, SW_RESTORE)
    time.sleep(0.5)
    
    # Bring to foreground
    ctypes.windll.user32.SetForegroundWindow(hwnd)
    time.sleep(1)
    
    # Get updated rect after restore
    rect = ctypes.wintypes.RECT()
    ctypes.windll.user32.GetWindowRect(hwnd, ctypes.byref(rect))
    left, top, right, bottom = rect.left, rect.top, rect.right, rect.bottom
    
    print(f"\nRestored window rect: ({left}, {top}, {right}, {bottom})")
    print(f"Window size: {right-left} x {bottom-top}")
    
    if right - left > 100 and bottom - top > 100:
        img = ImageGrab.grab(bbox=(left, top, right, bottom))
        out_path = r"F:\workspace\scada\workbuddy\huayan\designer_current.png"
        os.makedirs(os.path.dirname(out_path), exist_ok=True)
        img.save(out_path)
        print(f"Saved screenshot to {out_path}, size={img.size}")
    else:
        print("Window too small to capture meaningfully")
else:
    print("No matching window found!")
