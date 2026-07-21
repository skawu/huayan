import subprocess, os, sys, time
from PIL import ImageGrab

os.environ['QT_QUICK_CONTROLS_STYLE'] = 'Basic'
os.environ['QT_AUTO_SCREEN_SCALE_FACTOR'] = '1'

exe = r'F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe'

# Kill any existing instances first
os.system('taskkill //F //IM HuayanDesigner.exe 2>nul')
time.sleep(2)

proc = subprocess.Popen([exe])
print(f"Started PID={proc.pid}")

# Wait longer for window to appear
time.sleep(8)

# Try to find and activate the Huayan window using ctypes
import ctypes
from ctypes import wintypes

user32 = ctypes.windll.user32

EnumWindowsProc = ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)
found = []

def enum_cb(hwnd, lp):
    length = user32.GetWindowTextLengthW(hwnd)
    if length > 0:
        buf = ctypes.create_unicode_buffer(length + 1)
        user32.GetWindowTextW(hwnd, buf, length + 1)
        if 'Huayan' in buf.value:
            found.append((hwnd, buf.value))
            # Also try to bring it to front
            user32.ShowWindow(hwnd, 3)  # SW_MAXIMIZE
    return True

user32.EnumWindows(EnumWindowsProc(enum_cb), 0)
print(f"Found windows: {found}")

if found:
    hwnd = found[0][0]
    # Force foreground with trick: briefly send Alt key
    user32.ShowWindow(hwnd, 9)  # SW_RESTORE
    time.sleep(0.3)
    
    # Use SetForegroundWindow 
    try:
        user32.SetForegroundWindow(hwnd)
    except:
        pass
    
    time.sleep(1)

# Take screenshot
time.sleep(1)
img = ImageGrab.grab(all_screens=True)
out_path = r'F:\workspace\scada\workbuddy\huayan\docs\06-design\visual-baseline\designer\screenshots\designer-prototype-aligned.png'
img.save(out_path)
print(f"Screenshot saved: {out_path} size={img.size}")

# Keep alive briefly so user can see
time.sleep(2)

try:
    proc.kill()
except:
    pass
print("Done!")
