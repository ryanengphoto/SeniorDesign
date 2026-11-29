from pathlib import Path
import html

src = Path("GUI/app/lib/protocol.dart").read_text(encoding="utf-8")
escaped = html.escape(src)
out = Path("Agents/appendix_D11_protocol.html")
doc = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix D.1.1 — protocol.dart</title>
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
  <h1>Appendix D.1 — Host Operator Console (Flutter)</h1>
  <p class="note">
    Core host software for the operator console: UART JSON protocol, serial
    transport, hub service, and main dashboard UI.
    Additional GUI sources (shell, event log/DB, mock device, tests):
    <a href="https://github.com/ryanengphoto/SeniorDesign">https://github.com/ryanengphoto/SeniorDesign</a>
    under <code>GUI/app/lib/</code>.
    <strong>Paste into Word:</strong> open in browser, Select All, Copy, Paste
    (Keep Source Formatting if prompted).
  </p>
  <h2>D.1.1 protocol.dart</h2>
  <p class="note">
    Path: <code>GUI/app/lib/protocol.dart</code>.
    Host ↔ MCU newline-delimited JSON models and telemetry line buffer.
  </p>
  <pre>{escaped}</pre>
</body>
</html>
"""
out.write_text(doc, encoding="utf-8")
print(f"Wrote {out} ({out.stat().st_size} bytes)")
