"""
Audit Word docx for Markdown artifacts.
"""
import re, sys
from docx import Document

doc = Document(
    "docs/01-product/competitor-intelligence/"
    "Huayan场景竞品分析报告_V1.0.docx"
)

# Patterns that indicate Markdown artifacts in paragraphs
patterns = {
    "h4_heading": (r'^#{4}\s+', "#### heading"),
    "raw_bold": (r'\*\*.+?\*\*', "**bold** text"),
    "raw_backtick": (r'`[^`]+`', "`code` backtick"),
    "pipe_table_row": (r'^\|.+?\|$', "pipe table row"),
    "md_link": (r'\[.+?\]\(https?://', "MD link [text](url)"),
    "hr_divider": (r'^-{3,}$', "--- divider"),
    "code_fence": (r'```', "fence marker"),
}

counts = {k: 0 for k in patterns}
samples = {k: [] for k in patterns}

for i, p in enumerate(doc.paragraphs):
    t = p.text
    if not t.strip():
        continue
    for key, (regex, desc) in patterns.items():
        if re.search(regex, t):
            counts[key] += 1
            if len(samples[key]) < 3:
                samples[key].append(f"  P{i}: {t[:120]}")

# Also check table cells for pipe artifacts
table_cells_with_pipe = 0
for tbl in doc.tables:
    for row in tbl.rows:
        for cell in row.cells:
            if '|' in cell.text and '---' not in cell.text:
                table_cells_with_pipe += 1

print("=== Markdown Artifact Audit ===")
total = 0
for key in sorted(patterns):
    cnt = counts[key]
    total += cnt
    status = "ISSUE" if cnt > 0 else "OK"
    print(f"\n[{status}] {patterns[key][1]}: {cnt}")
    for s in samples[key]:
        print(s)

print(f"\n--- Pipe chars in table cells: {table_cells_with_pipe}")
print(f"--- Total paragraphs with issues: {total}")
