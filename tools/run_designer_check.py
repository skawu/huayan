import subprocess, time, os

exe = r'F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe'
log_path = r'C:\Users\maoxu\AppData\Local\Temp\huayan-designer-check.log'

env = dict(os.environ)
env['PATH'] = r'F:\workspace\scada\workbuddy\huayan\build\bin;C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + env.get('PATH', '')

# Remove old log
if os.path.exists(log_path):
    os.remove(log_path)

print('Starting HuayanDesigner for 10 seconds to capture log...', flush=True)
proc = subprocess.Popen([exe], env=env)
pid = proc.pid
print(f'PID: {pid}', flush=True)

time.sleep(10)

# Check if process is still running
if proc.poll() is None:
    print('Process still running after 10s - reading log...', flush=True)
    if os.path.exists(log_path):
        with open(log_path, 'r', encoding='utf-8', errors='ignore') as f:
            content = f.read()
            # Find errors/warnings
            lines = content.split('\n')
            errors = [l for l in lines if 'error' in l.lower() or 'warning' in l.lower() or 'qrc' in l.lower()]
            print(f'Log length: {len(content)} chars', flush=True)
            print('=== ERRORS/WARNINGS ===', flush=True)
            for e in errors[-50:]:
                print(e, flush=True)
    else:
        print('No log file found', flush=True)
    proc.terminate()
    proc.wait(timeout=5)
else:
    print(f'Process exited with code: {proc.returncode}', flush=True)
    
print('Done.', flush=True)
