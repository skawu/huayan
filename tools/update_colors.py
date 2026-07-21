import sys, os, glob

root = r"F:\workspace\scada\workbuddy\huayan\apps\designer\qml"
replacements = {
    '#20c997': '#2563eb',
    '#14362e': '#172554',
    'Bahnschrift': 'Segoe UI',
    '#2dc6ff': '#60a5fa',
}

for path in glob.glob(os.path.join(root, '**', '*.qml'), recursive=True):
    with open(path, 'rb') as f:
        data = f.read()
    original = data
    for old, new in replacements.items():
        old_b = old.encode('utf-8')
        new_b = new.encode('utf-8')
        data = data.replace(old_b, new_b)
    if data != original:
        with open(path, 'wb') as f:
            f.write(data)
        print(f"Updated: {os.path.relpath(path, root)}")

print("Done")
