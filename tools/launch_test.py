import subprocess, time, os, sys
from PIL import ImageGrab

exe = r'F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe'
workdir = r'F:\workspace\scada\workbuddy\huayan\build\bin'

os.system('taskkill /F /IM HuayanDesigner.exe 2>nul')
time.sleep(1)

env = os.environ.copy()
env['QT_QUICK_CONTROLS_STYLE'] = 'Basic'

print(f"Working dir: {workdir}")
# List files in working dir
for f in os.listdir(workdir)[:10]:
    print(f"  {f}")

try:
    proc = subprocess.Popen(
        [exe],
        cwd=workdir,
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        creationflags=subprocess.CREATE_NEW_CONSOLE  # Show console window for errors
    )
    print(f"PID={proc.pid}")
    
    # Give it time to start or crash
    time.sleep(10)
    
    retcode = proc.poll()
    if retcode is not None:
        out, err = proc.communicate(timeout=2)
        print(f"Exited: {retcode}")
        print(f"STDOUT ({len(out)} bytes): {out[:500].decode('utf-8', errors='replace') if out else 'empty'}")
        print(f"STDERR ({len(err)} bytes): {err[:500].decode('utf-8', errors='replace') if err else 'empty'}")
        sys.exit(1)
    
    # If still running, take screenshot
    img = ImageGrab.grab(all_screens=True)
    out = r'F:\workspace\scada\workbuddy\huayan\docs\06-design\visual-baseline\designer\screenshots\designer-debug-test.png'
    img.save(out)
    print(f"Screenshot saved: {out}")
    
    time.sleep(3)
    proc.terminate()
except Exception as e:
    print(f"Error: {e}")
    import traceback; traceback.print_exc()
