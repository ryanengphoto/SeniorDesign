from pathlib import Path
import html

src = Path(
    "CubeIDEProject/Group19_MCU_Demo/Core/Src/stm32f4xx_hal_msp.c"
).read_text(encoding="utf-8")
escaped = html.escape(src)
out = Path("Agents/appendix_B3_hal_msp.html")
doc = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix B.3 — stm32f4xx_hal_msp.c</title>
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
  <h2>B.3 stm32f4xx_hal_msp.c</h2>
  <p class="note">
    Path: <code>CubeIDEProject/Group19_MCU_Demo/Core/Src/stm32f4xx_hal_msp.c</code>.
    Low-level MSP init for SPI2 and USART1 pins.
    <strong>Paste into Word:</strong> open in browser, Select All, Copy, Paste
    (Keep Source Formatting if prompted).
  </p>
  <pre>{escaped}</pre>
</body>
</html>
"""
out.write_text(doc, encoding="utf-8")
print(f"Wrote {out} ({out.stat().st_size} bytes)")
