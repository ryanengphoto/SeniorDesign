from pathlib import Path

fig = Path(__file__).resolve().parent / "appendix_c_figures"

sections = [
    (
        "C.1 Texas Instruments TUSB2046I — USB Hub IC",
        "Selected 4-port FS hub.",
        ["C1_TUSB2046I_p1.png"],
    ),
    (
        "C.2 Renesas/Intersil ISL54220 — USB Mux / Isolate Switch",
        "Per-port isolation; abs-max and switching times used in protection/test sections.",
        [
            "C2_ISL54220_p1.png",
            "C2_ISL54220_spec_p4.png",
            "C2_ISL54220_spec_p5.png",
        ],
    ),
    (
        "C.3 Bourns TBU-CA065-050-WH — Transient Blocking Unit",
        "Series barrier on D+/D− (see CA065-050 row: 650 V, 50 mA, 17.7 Ω typ.).",
        ["C3_TBU_CA_p1.png", "C3_TBU_CA_p2.png"],
    ),
    (
        "C.4 Bourns CDSOD323-T05LC — Data-Line TVS",
        "Protected-side clamp after TBU.",
        ["C4_CDSOD323_p1.png"],
    ),
    (
        "C.5 Bourns 2051-09-SM — Gas Discharge Tube",
        "First-stage sparkover on Killer-class pulses.",
        ["C5_2051_p1.png"],
    ),
    (
        "C.6 Bourns MF-NSMF075 — PPTC on VBUS",
        "Hold/trip for Killer charging current.",
        ["C6_MF_NSMF_p1.png", "C6_MF_NSMF_p2.png"],
    ),
    (
        "C.7 Texas Instruments TPS54531 — 5 V Buck",
        "Auxiliary-powered 5 V trunk.",
        ["C7_TPS54531_p1.png"],
    ),
    (
        "C.8 Taiwan Semiconductor TS1117B — 3.3 V LDO",
        "3.3 V rail for MCU/FPGA I/O / hub logic.",
        ["C7b_TS1117B_p1.png", "C7b_TS1117B_p2.png"],
    ),
    (
        "C.9 STMicroelectronics STM32F411xC/E — MCU",
        "SPI/UART management plane.",
        ["C9_STM32F411_p1.png"],
    ),
    (
        "C.10 Digilent Cmod S7 — Spartan-7 FPGA Module",
        "Security-monitor FPGA host; 12 MHz oscillator / DIP module.",
        ["C8_CMOD_S7_p1.png", "C8_CMOD_S7_p2.png"],
    ),
    (
        "C.11 Texas Instruments TPS2044B — VBUS Switch",
        "Per-port VBUS switching / OC (if populated).",
        ["C11_TPS2044B_p1.png"],
    ),
    (
        "C.12 Kingbright WP154A4AVS/RGB-CA — Status LED",
        "Port status indicator.",
        ["C13_WP154_p1.png", "C13_WP154_p2.png"],
    ),
    (
        "C.13 Microchip MCP2221A — USB-to-UART Bridge",
        "Host/debug UART link (USB6 on schematic).",
        ["C13_MCP2221A_p1.png", "C13_MCP2221A_p2.png"],
    ),
]

parts = [
    "<!DOCTYPE html>",
    "<html><head><meta charset='utf-8'/>",
    "<title>13.3 Appendix C – Datasheet Excerpts</title>",
    "<style>",
    "body{font-family:'Times New Roman',Times,serif;font-size:11pt;margin:0.75in;max-width:7.5in}",
    "h1{font-size:14pt;margin:0 0 8pt}",
    "h2{font-size:12pt;margin:18pt 0 6pt;page-break-after:avoid}",
    ".note{font-size:10pt;font-style:italic;margin-bottom:12pt}",
    ".why{font-size:10pt;margin:0 0 6pt}",
    "img{width:100%;max-width:6.5in;height:auto;border:1px solid #444;margin:0 0 10pt;page-break-inside:avoid}",
    "</style></head><body>",
    "<h1>13.3 Appendix C – Datasheet Excerpts</h1>",
    "<p class='note'>Manufacturer datasheet / reference-manual pages (not redrawn). Only pages needed for design and test claims are included. Full documents remain cited in Appendix A. USB connectors are omitted.</p>",
]
for title, why, imgs in sections:
    parts.append(f"<h2>{title}</h2>")
    parts.append(f"<p class='why'><b>Relevance:</b> {why}</p>")
    for im in imgs:
        path = fig / im
        if path.exists():
            parts.append(f"<img src='appendix_c_figures/{im}' alt='{im}'/>")
        else:
            parts.append(f"<p><i>Missing figure: {im}</i></p>")
parts.append("</body></html>")

out_html = Path(__file__).resolve().parent / "appendix_c_datasheet_images.html"
out_html.write_text("\n".join(parts), encoding="utf-8")
missing = [im for _, _, imgs in sections for im in imgs if not (fig / im).exists()]
print("HTML", out_html)
print("missing", missing or "none")
