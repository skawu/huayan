import subprocess
import time
import os

exe_path = r"F:\workspace\scada\workbuddy\huayan\build\bin\HuayanPrototypeReview.exe"
screenshot_path = r"F:\workspace\scada\workbuddy\huayan\designer_screenshot_now.png"

print(f"Starting {exe_path}...")
env = dict(os.environ)
env['PATH'] = r"F:\workspace\scada\workbuddy\huayan\build\bin;C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;" + env.get('PATH', '')

proc = subprocess.Popen(exe_path, cwd=r"F:\workspace\scada\workbuddy\huayan\build\bin", env=env)
print(f"PID: {proc.pid}")

print("Waiting 4 seconds for window to appear...")
time.sleep(4)

print("Capturing screenshot...")
try:
    from PIL import ImageGrab
    screenshot = ImageGrab.grab()
    screenshot.save(screenshot_path)
    print(f"Screenshot saved to: {screenshot_path}")
except Exception as e:
    print(f"Screenshot failed: {e}")

print("Waiting 3 more seconds...")
time.sleep(3)

print("Terminating process...")
proc.terminate()
try:
    proc.wait(timeout=5)
except:
    proc.kill()

print("Done.")
