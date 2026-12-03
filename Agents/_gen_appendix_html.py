from pathlib import Path

md = Path(__file__).with_name("table.md").read_text(encoding="utf-8")
rows = []
for line in md.splitlines():
    if not (line.startswith("| ") and line[2:3].isdigit()):
        continue
    if "Tool / Model" in line or line.startswith("| ---"):
        continue
    parts = [p.strip() for p in line.strip("|").split("|")]
    if len(parts) != 6:
        continue
    rows.append(parts)


def esc(s: str) -> str:
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


body = []
for d, user, tool, area, prompt, usage in rows:
    body.append(
        "      <tr>\n"
        f"        <td>{esc(d)}</td>\n"
        f"        <td>{esc(user)}</td>\n"
        f"        <td>{esc(tool)}</td>\n"
        f"        <td>{esc(area)}</td>\n"
        f"        <td>{esc(prompt)}</td>\n"
        f"        <td>{esc(usage)}</td>\n"
        "      </tr>"
    )

html = f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix G - AI Usage Log</title>
  <style>
    @page {{ size: letter landscape; margin: 0.5in; }}
    body {{ font-family: Calibri, Arial, sans-serif; font-size: 8.5pt; margin: 0.5in; color: #000; }}
    h1 {{ font-size: 12pt; margin: 0 0 6pt; }}
    .note {{ margin: 0 0 8pt; font-size: 8.5pt; line-height: 1.3; }}
    table {{ border-collapse: collapse; width: 100%; table-layout: fixed; }}
    th, td {{ border: 1px solid #000; padding: 2px 4px; vertical-align: top; text-align: left; font-size: 8.5pt; }}
    th {{ background: #e7e6e6; font-weight: bold; }}
    col.c-date {{ width: 10%; }}
    col.c-user {{ width: 6%; }}
    col.c-tool {{ width: 13%; }}
    col.c-area {{ width: 10%; }}
    col.c-prompt {{ width: 30.5%; }}
    col.c-usage {{ width: 30.5%; }}
  </style>
</head>
<body>
  <h1>Appendix G: AI Usage Log</h1>
  <p class="note">
    Group 19. Tool/Model names required. User column identifies who ran the session (Ryan / Kyle / etc.).
    Cursor agent rows: Cursor Auto (Composer). Gemini rows use the recorded Flash versions. Claude rows: Claude Opus 5.5.
    Word: landscape, then Copy table (or File &gt; Open this HTML).
  </p>
  <table>
    <colgroup>
      <col class="c-date" />
      <col class="c-user" />
      <col class="c-tool" />
      <col class="c-area" />
      <col class="c-prompt" />
      <col class="c-usage" />
    </colgroup>
    <thead>
      <tr>
        <th>Date</th>
        <th>User</th>
        <th>Tool / Model Version</th>
        <th>Area</th>
        <th>Prompt Summary</th>
        <th>Output Usage &amp; Verification</th>
      </tr>
    </thead>
    <tbody>
{chr(10).join(body)}
    </tbody>
  </table>
</body>
</html>
"""

out = Path(__file__).with_name("ai_usage_appendix.html")
out.write_text(html, encoding="utf-8")
print(f"Wrote {len(rows)} rows to {out.name}")
