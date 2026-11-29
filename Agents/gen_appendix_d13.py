from pathlib import Path
import html

src = Path("GUI/app/lib/serial_device.dart").read_text(encoding="utf-8")
escaped = html.escape(src)
out = Path("Agents/appendix_D13_serial_device.html")
doc = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix D.1.3 — serial_device.dart</title>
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
  <h2>D.1.3 serial_device.dart</h2>
  <p class="note">
    Path: <code>GUI/app/lib/serial_device.dart</code>.
    Desktop UART transport for host ↔ MCU JSON (libserialport / dart:io fallback).
    <strong>Paste into Word:</strong> open in browser, Select All, Copy, Paste
    (Keep Source Formatting if prompted).
  </p>
  <pre>{escaped}</pre>
</body>
</html>
"""
out.write_text(doc, encoding="utf-8")
print(f"Wrote {out} ({out.stat().st_size} bytes)")
