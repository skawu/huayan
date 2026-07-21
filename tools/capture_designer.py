#!/usr/bin/env python3
"""
Run HuayanDesigner and capture screenshot after window appears
"""
import subprocess
import time
import sys
import os

exe_path = r"F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe"
screenshot_path = r"F:\workspace\scada\workbuddy\huayan\docs\06-design\visual-baseline\designer\screenshots\designer-current-state.png"

# Set Qt environment variables to see QML errors
env = os.environ.copy()
env["QT_QUICK_CONTROLS_STYLE"] = "Basic"
env["QML_IMPORT_TRACE"] = "1"

print(f"Starting {exe_path}...")
proc = subprocess.Popen(
    exe_path,
    cwd=r"F:\workspace\scada\workbuddy\huayan\build\bin",
    env=env,
    stdout=subprocess.PIPE,
    stderr=subprocess.PIPE
)

# Wait for window to appear
print("Waiting for window to appear...")
time.sleep(5)

# Capture screenshot using PIL
print("Capturing screenshot...")
try:
    from PIL import ImageGrab
    screenshot = ImageGrab.grab()
    screenshot.save(screenshot_path)
    print(f"Screenshot saved to: {screenshot_path}")
except Exception as e:
    print(f"Screenshot failed: {e}")
    sys.exit(1)

# Wait a bit then terminate
print("Screenshot captured. Keeping Designer running for 10 more seconds...")
time.sleep(10)

# Check if process is still running
if proc.poll() is None:
    print("Designer is still running. Terminating...")
    proc.terminate()
else:
    print(f"Designer exited with code: {proc.returncode}")
    # Read stdout/stderr
    stdout, stderr = proc.communicate()
    if stdout:
        print(f"stdout: {stdout.decode('utf-8', errors='ignore')}")
    if stderr:
        print(f"stderr: {stderr.decode('utf-8', errors='ignore')}")

print("Done.")
