from pathlib import Path
import html

src = Path("CubeIDEProject/Group19_MCU_Demo/Core/Src/main.c").read_text(
    encoding="utf-8"
)
escaped = html.escape(src)
out = Path("Agents/appendix_B1_main.html")
doc = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix B.1 — main.c</title>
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
  <h1>Appendix B — Firmware Source Code</h1>
  <p class="note">
    NUCLEO-F411RE management-plane firmware (STM32CubeIDE / HAL).
    Path: <code>CubeIDEProject/Group19_MCU_Demo/Core/Src/main.c</code>.
    HAL/CMSIS drivers omitted; application logic lives in this file.
    <strong>Paste into Word:</strong> open this file in a browser, Select All,
    Copy, Paste into the appendix (Keep Source Formatting if prompted).
  </p>
  <h2>B.1 main.c</h2>
  <pre>{escaped}</pre>
</body>
</html>
"""
out.write_text(doc, encoding="utf-8")
print(f"Wrote {out} ({out.stat().st_size} bytes)")
