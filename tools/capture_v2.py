import subprocess, sys, os, time, ctypes
from ctypes import wintypes

os.environ['QT_QUICK_CONTROLS_STYLE'] = 'Basic'

exe = r'F:\workspace\scada\workbuddy\huayan\build\bin\HuayanDesigner.exe'
proc = subprocess.Popen([exe])
print(f"Started Designer PID={proc.pid}")

time.sleep(6)

user32 = ctypes.windll.user32

# Enumerate windows
EnumWindowsProc = ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)
found = []

def enum_cb(hwnd, lp):
    length = user32.GetWindowTextLengthW(hwnd)
    if length > 0:
        buf = ctypes.create_unicode_buffer(length + 1)
        user32.GetWindowTextW(hwnd, buf, length + 1)
        if 'Huayan' in buf.value or 'Designer' in buf.value:
            found.append((hwnd, buf.value))
    return True

user32.EnumWindows(EnumWindowsProc(enum_cb), 0)
print(f"Found windows: {found}")

if not found:
    print("No window found, checking stderr...")
    proc.wait(timeout=2)
    print(f"Exit code: {proc.returncode}")
    sys.exit(1)

hwnd = found[0][0]
rect = wintypes.RECT()
user32.GetWindowRect(hwnd, ctypes.byref(rect))
w = rect.right - rect.left
h = rect.bottom - rect.top
x, y = rect.left, rect.top
print(f"Window at ({x},{y}) size {w}x{h}")

# Bring to front
user32.ShowWindow(hwnd, 9)  # SW_RESTORE
time.sleep(0.5)

# Screenshot with BitBlt
hdc_screen = user32.GetDC(0)
hdc_mem = user32.CreateCompatibleDC(hdc_screen)
hbitmap = user32.CreateCompatibleBitmap(hdc_screen, w, h)
old = user32.SelectObject(hdc_mem, hbitmap)
user32.BitBlt(hdc_mem, 0, 0, w, h, hdc_screen, x, y, 0x00CC0020)

# Get raw bits
bmpinfo = wintypes.BITMAPINFO()
ctypes.memset(ctypes.byref(bmpinfo), 0, ctypes.sizeof(bmpinfo))
bmpinfo.bmiHeader.biSize = ctypes.sizeof(wintypes.BITMAPINFOHEADER)
bmpinfo.bmiHeader.biWidth = w
bmpinfo.bmiHeader.biHeight = -h  # top-down
bmpinfo.bmiHeader.biPlanes = 1
bmpinfo.bmiHeader.biBitCount = 32
bmpinfo.bmiHeader.biCompression = 0

buf = (ctypes.c_ubyte * (w * h * 4))()
user32.GetDIBits(hdc_mem, hbitmap, 0, h, buf, ctypes.byref(bmpinfo), 0)

# Save as BMP then convert to PNG
import struct

def save_bmp(path, data, width, height):
    row_size = (width * 3 + 3) & ~3  # align to 4 bytes
    pixel_data_size = row_size * height
    file_size = 54 + pixel_data_size
    
    # Convert BGRA to BGR
    bgr_buf = bytearray(pixel_data_size)
    for y in range(height):
        for x in range(width):
            src_idx = (y * width + x) * 4
            dst_idx = y * row_size + x * 3
            bgr_buf[dst_idx] = data[src_idx + 0]     # B
            bgr_buf[dst_idx + 1] = data[src_idx + 1] # G
            bgr_buf[dst_idx + 2] = data[src_idx + 2] # R
    
    with open(path, 'wb') as f:
        # BMP header
        f.write(b'BM')
        f.write(struct.pack('<I', file_size))
        f.write(struct.pack('<HH', 0, 0))
        f.write(struct.pack('<I', 54))
        # DIB header  
        f.write(struct.pack('<I', 40))       # header size
        f.write(struct.pack('<i', width))
        f.write(struct.pack('<i', height))
        f.write(struct.pack('<H', 1))         # planes
        f.write(struct.pack('<H', 24))        # bit count
        f.write(struct.pack('<I', 0))         # compression
        f.write(struct.pack('<I', pixel_data_size))
        f.write(struct.pack('<i', 2835))      # h resolution
        f.write(struct.pack('<i', 2835))      # v resolution
        f.write(struct.pack('<I', 0))         # colors
        f.write(struct.pack('<I', 0))         # important colors
        f.write(bytes(bgr_buf))

bmp_path = r'F:\workspace\scada\workbuddy\huayan\docs\06-design\visual-baseline\designer\screenshots\designer-prototype-aligned.bmp'
save_bmp(bmp_path, buf, w, h)
print(f"BMP saved: {bmp_path}")

# Cleanup
user32.SelectObject(hdc_mem, old)
user32.DeleteObject(hbitmap)
user32.DeleteDC(hdc_mem)
user32.ReleaseDC(0, hdc_screen)
proc.kill()
print("Done!")
