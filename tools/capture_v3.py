import subprocess, os, sys, time
from PIL import ImageGrab

os.environ['QT_QUICK_CONTROLS_STYLE'] = 'Basic'

exe = r'F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe'
proc = subprocess.Popen([exe])
print(f"Started PID={proc.pid}")
time.sleep(6)

# Full screen screenshot
img = ImageGrab.grab(all_screens=True)
out_path = r'F:\workspace\scada\workbuddy\huayan\docs\06-design\visual-baseline\designer\screenshots\designer-prototype-aligned.png'
img.save(out_path)
print(f"Screenshot saved: {out_path} size={img.size}")

proc.kill()
print("Done!")
