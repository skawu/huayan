import subprocess, time, os, sys

exe = r'F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe'

env = dict(os.environ)
env['PATH'] = r'F:\workspace\scada\workbuddy\huayan\build\bin;C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + env.get('PATH', '')
env['QT_LOGGING_RULES'] = 'qt.qml.binding.removal.info=true;qt.qml.connections=true'
env['QML_IMPORT_TRACE'] = '1'

print('Starting HuayanDesigner and capturing output for 8 seconds...', flush=True)
print('If you see QML errors, they will be printed below.', flush=True)
print('---', flush=True)

proc = subprocess.Popen(
    [exe], 
    env=env,
    stdout=subprocess.PIPE,
    stderr=subprocess.STDOUT,
    text=True,
    bufsize=1
)

pid = proc.pid
print(f'PID: {pid}', flush=True)

# Read output for 8 seconds
import select
if os.name == 'nt':
    # Windows - just read what we can
    time.sleep(8)
    proc.terminate()
    remaining = proc.stdout.read()
    if remaining:
        print(remaining, flush=True)
else:
    # Unix - use select
    pass

print('---', flush=True)
print('Process terminated.', flush=True)
