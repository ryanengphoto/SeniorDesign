from pathlib import Path
import html
import re
from collections import Counter

agents = Path(__file__).resolve().parent

text = (agents / "ai_usage_appendix.html").read_text(encoding="utf-8")
rows = []
for m in re.finditer(
    r"<tr>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*</tr>",
    text,
    re.S,
):
    cells = [
        re.sub(r"\s+", " ", c.replace("&amp;", "&").replace("&lt;", "<").replace("&gt;", ">")).strip()
        for c in m.groups()
    ]
    if cells[0] == "Date":
        continue
    rows.append(tuple(cells))
print("existing", len(rows))


def add(date, user, tool, area, prompt, usage):
    rows.append((date, user, tool, area, prompt, usage))


lukas = Path(r"C:\Users\rye20\Downloads\lukasmessage.txt").read_text(encoding="utf-8").splitlines()
for line in lukas[1:]:
    if not line.strip():
        continue
    parts = line.split("\t")
    if len(parts) < 5:
        continue
    add(parts[0].strip(), "Lukas", parts[1].strip(), parts[2].strip(), parts[3].strip(), parts[4].strip())

victor = Path(r"C:\Users\rye20\Downloads\victor_web.txt").read_text(encoding="utf-8").splitlines()
for line in victor[1:]:
    if not line.strip():
        continue
    parts = line.split("\t")
    if len(parts) < 5:
        continue
    add(parts[0].strip(), "Victor", parts[1].strip(), parts[2].strip(), parts[3].strip(), parts[4].strip())

dl = Path(r"C:\Users\rye20\Downloads\ai_usage_appendix.html").read_text(encoding="utf-8")
dl_rows = []
for m in re.finditer(
    r"<tr>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*<td>(.*?)</td>\s*</tr>",
    dl,
    re.S,
):
    cells = [re.sub(r"\s+", " ", c.replace("&amp;", "&")).strip() for c in m.groups()]
    if cells[0] == "Date":
        continue
    dl_rows.append(cells)
print("downloads html rows", len(dl_rows))
ryan_prompts = {r[4] for r in rows if r[1] == "Ryan"}
overlap = sum(1 for d in dl_rows if d[3] in ryan_prompts)
print("overlap with Ryan prompts", overlap, "/", len(dl_rows))


def key(r):
    d = r[0].split(" to ")[0]
    mm, dd, yy = d.split("-")
    return (int(yy), int(mm), int(dd), r[1], r[3])


rows.sort(key=key)
print("total", len(rows))


def esc(s):
    return html.escape(s, quote=True)


html_out = """<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>Appendix G - AI Usage Log</title>
  <style>
    @page { size: letter landscape; margin: 0.5in; }
    body { font-family: Calibri, Arial, sans-serif; font-size: 8.5pt; margin: 0.5in; color: #000; }
    h1 { font-size: 12pt; margin: 0 0 6pt; }
    .note { margin: 0 0 8pt; font-size: 8.5pt; line-height: 1.3; }
    table { border-collapse: collapse; width: 100%; table-layout: fixed; }
    th, td { border: 1px solid #000; padding: 2px 4px; vertical-align: top; text-align: left; font-size: 8.5pt; }
    th { background: #e7e6e6; font-weight: bold; }
    col.c-date { width: 10%; }
    col.c-user { width: 6%; }
    col.c-tool { width: 14%; }
    col.c-area { width: 10%; }
    col.c-prompt { width: 30%; }
    col.c-usage { width: 30%; }
  </style>
</head>
<body>
  <h1>Appendix G: AI Usage Log</h1>
  <p class="note">
    Group 19 complete log (Ryan, Kyle, Lukas, Victor). Tool/Model names required.
    Cursor agent rows: Cursor Auto (Composer). Gemini: recorded Flash versions. Claude: Opus 5.5.
    ChatGPT rows list the model string from each teammate export.
    Word: set page to landscape, open this HTML or copy the table.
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
"""
for r in rows:
    html_out += "      <tr>\n"
    for c in r:
        html_out += f"        <td>{esc(c)}</td>\n"
    html_out += "      </tr>\n"
html_out += """    </tbody>
  </table>
</body>
</html>
"""
out = agents / "ai_usage_appendix.html"
out.write_text(html_out, encoding="utf-8")
print("wrote", out, "bytes", out.stat().st_size)

md = """# Appendix G - AI Usage Log

**Policy columns:** Date, User, Tool / Model Version, Prompt Summary, Output Usage & Verification.  
**Extra:** Area (for sorting/merging).  
**Complete merge:** Ryan (Cursor/Gemini) + Kyle (Claude) + Lukas (ChatGPT) + Victor (ChatGPT web).  
**Note:** `Downloads/ai_usage_appendix.html` matched existing Ryan Cursor/Gemini rows and was not duplicated as Victor.  
**Word paste:** `ai_usage_appendix.html`.

| Date | User | Tool / Model Version | Area | Prompt Summary | Output Usage & Verification |
| --- | --- | --- | --- | --- | --- |
"""
for r in rows:
    md += "| " + " | ".join(c.replace("|", "/") for c in r) + " |\n"
(agents / "table.md").write_text(md, encoding="utf-8")
print("wrote table.md rows", len(rows))
print(Counter(r[1] for r in rows))
