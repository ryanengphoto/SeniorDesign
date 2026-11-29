from pathlib import Path
import html

src = Path("FPGA/senior_design.srcs/sources_1/new/defines.svh").read_text(
    encoding="utf-8"
)
escaped = html.escape(src)
out = Path("Agents/appendix_D31_defines.html")
doc = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix D.3.1 — defines.svh</title>
  <style>
    body {{
      font-family: Calibri, "Segoe UI", Arial, sans-serif;
      font-size: 10pt;
      margin: 0.75in;
      color: #000;
    }}
    h1 {{ font-size: 14pt; margin: 0 0 6pt; }}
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
  <h1>Appendix D.3 — FPGA Source Code</h1>
  <p class="note">
    Synthesizable core for the Cmod S7 USB sniffer fabric.
    Full tree (SIE, clock wizard, self-stim, testbenches, constraints):
    <a href="https://github.com/ryanengphoto/SeniorDesign">https://github.com/ryanengphoto/SeniorDesign</a>
    under <code>FPGA/</code>.
    <strong>Paste into Word:</strong> open in browser, Select All, Copy, Paste
    (Keep Source Formatting if prompted).
  </p>
  <h2>D.3.1 defines.svh</h2>
  <p class="note">
    Path: <code>FPGA/senior_design.srcs/sources_1/new/defines.svh</code>.
  </p>
  <pre>{escaped}</pre>
</body>
</html>
"""
out.write_text(doc, encoding="utf-8")
print(f"Wrote {out} ({out.stat().st_size} bytes)")
