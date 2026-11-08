#!/usr/bin/env python
# 将 docx 通过 LibreOffice 转 PDF，再用 PyMuPDF 渲染关键页为 PNG，便于肉眼审稿。
import sys, os, subprocess, shutil, glob

DOCX = r"F:/workspace/scada/workbuddy/huayan/Huayan产品设计文档_v3.docx"
WORK = r"F:/workspace/scada/workbuddy/huayan/_review"
ZOOM = 1.6  # 渲染倍率

def find_soffice():
    cand = [
        r"C:\Program Files\LibreOffice\program\soffice.exe",
        r"C:\Program Files (x86)\LibreOffice\program\soffice.exe",
    ]
    for c in cand:
        if os.path.exists(c):
            return c
    p = shutil.which("soffice")
    return p

def to_pdf(docx, out_dir):
    soffice = find_soffice()
    if not soffice:
        raise SystemExit("soffice 未找到，LibreOffice 可能未装好")
    os.makedirs(out_dir, exist_ok=True)
    # 用已有 profile 避免首次配置弹窗
    prof = os.path.join(out_dir, "lo_profile")
    cmd = [soffice, "--headless", "-env:UserInstallation=file:///" + prof.replace("\\", "/"),
           "--convert-to", "pdf", "--outdir", out_dir, docx]
    print("RUN:", " ".join(cmd))
    subprocess.run(cmd, check=True, timeout=300,
                   stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    pdfs = glob.glob(os.path.join(out_dir, "*.pdf"))
    if not pdfs:
        raise SystemExit("PDF 未生成")
    return pdfs[0]

def render_pages(pdf, out_dir, pages=None, zoom=ZOOM):
    import fitz
    doc = fitz.open(pdf)
    n = doc.page_count
    print(f"PDF 页数: {n}")
    targets = pages if pages else range(min(n, 12))
    out = []
    for i in targets:
        if i >= n:
            continue
        pg = doc[i]
        pix = pg.get_pixmap(matrix=fitz.Matrix(zoom, zoom))
        p = os.path.join(out_dir, f"page_{i+1:02d}.png")
        pix.save(p)
        out.append(p)
        print("rendered", p, pix.width, "x", pix.height)
    return out

if __name__ == "__main__":
    os.makedirs(WORK, exist_ok=True)
    pdf = to_pdf(DOCX, WORK)
    print("PDF:", pdf)
    # 渲染前 12 页（封面/目录/第1-2章）作首轮审稿；可改 pages=[...]
    ps = render_pages(pdf, WORK, pages=list(range(12)))
    print("DONE", len(ps), "pages")
