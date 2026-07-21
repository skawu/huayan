#!/usr/bin/env python3
"""
Run HuayanDesigner and capture screenshot
"""
import subprocess
import time
import sys

exe_path = r"F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe"
screenshot_path = r"F:\workspace\scada\workbuddy\huayan\docs\06-design\visual-baseline\designer\screenshots\designer-current-state.png"

print(f"Starting {exe_path}...")
proc = subprocess.Popen(exe_path, cwd=r"F:\workspace\scada\workbuddy\huayan\build\bin")

# Wait for window to appear
print("Waiting for window to appear...")
time.sleep(5)

# Capture screenshot using ImageGrab
print("Capturing screenshot...")
try:
    import pyautogui
    screenshot = pyautogui.screenshot()
    screenshot.save(screenshot_path)
    print(f"Screenshot saved to: {screenshot_path}")
except Exception as e:
    print(f"Screenshot failed: {e}")
    # Try using PIL directly
    try:
        from PIL import ImageGrab
        screenshot = ImageGrab.grab()
        screenshot.save(screenshot_path)
        print(f"Screenshot saved to: {screenshot_path}")
    except Exception as e2:
        print(f"PIL screenshot also failed: {e2}")

# Keep running for a bit so user can see it
print("Designer is running. Waiting 30 seconds before terminating...")
time.sleep(30)
proc.terminate()
print("Done.")
