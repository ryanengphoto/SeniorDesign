from pathlib import Path
import html

src = Path("FPGA/senior_design.srcs/sources_1/new/sniffer_block.sv").read_text(
    encoding="utf-8"
)
escaped = html.escape(src)
out = Path("Agents/appendix_D33_sniffer_block.html")
doc = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix D.3.3 — sniffer_block.sv</title>
  <style>
    body {{
      font-family: Calibri, "Segoe UI", Arial, sans-serif;
      font-size: 10pt;
      margin: 0.75in;
      color: #000;
    }}
    h2 {{ font-size: 12pt; margin: 12pt 0 6pt; }}
    .note {{ margin: 0 0 12pt; color: #333; line-height: 1.35; }}
    pre {{
      font-family: Consolas, "Courier New", monospace;
      font-size: 8pt;
      line-height: 1.25;
      white-space: pre-wrap;
      word-wrap: break-word;
      border: 1px solid #000;
      padding: 8px;
      margin: 0;
    }}
  </style>
</head>
<body>
  <h2>D.3.3 sniffer_block.sv</h2>
  <p class="note">
    Path: <code>FPGA/senior_design.srcs/sources_1/new/sniffer_block.sv</code>.
    Per-port sniffer: attach/PHY, enumeration analysis, HID timing, isolation.
    <strong>Paste into Word:</strong> open in browser, Select All, Copy, Paste
    (Keep Source Formatting if prompted).
  </p>
  <pre>{escaped}</pre>
</body>
</html>
"""
out.write_text(doc, encoding="utf-8")
print(f"Wrote {out} ({out.stat().st_size} bytes)")
