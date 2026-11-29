from pathlib import Path
import re

p = Path(__file__).with_name("table.md")
out_lines = []
for line in p.read_text(encoding="utf-8").splitlines():
    if line.startswith("| 2026"):
        parts = [x.strip() for x in line.strip("|").split("|")]
        date = parts[0]
        m = re.match(r"^(20\d{2})-(\d{2})-(\d{2}) to (\d{2})-(\d{2})$", date)
        if m:
            y, mo, d, mo2, d2 = m.groups()
            parts[0] = f"{mo}-{d}-{y} to {mo2}-{d2}-{y}"
        else:
            m = re.match(r"^(20\d{2})-(\d{2})-(\d{2})$", date)
            if m:
                y, mo, d = m.groups()
                parts[0] = f"{mo}-{d}-{y}"
        line = "| " + " | ".join(parts) + " |"
    out_lines.append(line)

p.write_text("\n".join(out_lines) + "\n", encoding="utf-8")
print("dates:", [l.split("|")[1].strip() for l in out_lines if re.match(r"\| \d{2}-", l)])

prompt = Path(__file__).with_name("teammate_ai_log_prompt.md")
t = prompt.read_text(encoding="utf-8")
t = t.replace(
    "Dates: YYYY-MM-DD or YYYY-MM-DD to MM-DD for multi-day spans.",
    "Dates: MM-DD-YYYY or MM-DD-YYYY to MM-DD-YYYY for multi-day spans.",
)
prompt.write_text(t, encoding="utf-8")
print("prompt updated")
