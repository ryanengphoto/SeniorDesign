# Teammate prompt: export AI usage rows for Appendix G

Paste the block below into whatever agent can see your past chats (Cursor, Gemini, ChatGPT, etc.).  
Send the resulting markdown table to Rye. Rye pastes it into `teammate_inbox.md` and merges into the appendix.

Every row must name the **model**, not just the app. Include a **User** column with your first name.

---

## Copy everything below this line

```text
You are helping me fill Senior Design Appendix G (AI usage log) for Group 19
(hardware-secure 4-to-1 USB hub). Do not invent sessions I did not have.

Goal: produce a markdown table of MY AI-assisted work on this project only,
using my past chats / history that you can access, plus anything I paste below.

Columns (exact headers, pipe table):
| Date | User | Tool / Model Version | Area | Prompt Summary | Output Usage & Verification |

Rules:
1. Only include work I actually did with AI on this project.
2. User column: my first name on every row (e.g. Kyle, Victor).
3. Tool / Model Version MUST name the model, not only the product. Examples:
   - "Cursor Auto (Composer)"
   - "Cursor (Claude Sonnet 4.5)" if that model was selected
   - "Google Gemini 3.8 Flash"
   - "ChatGPT (GPT-5)"
   - "GitHub Copilot (GPT-4.1)"
   Use the model name shown in the product UI when known. If only the product is known, say so plainly (e.g. "Cursor Auto (model unknown)").
4. Prefer my accessible chat history as the primary source. Also use any notes or exports I paste below.
5. If you cannot access enough history and I pasted nothing useful, ask me for 5-15 bullet memories instead of fabricating rows.
6. Merge related back-and-forth into ONE row per topic/session (not every message).
7. Skip tiny one-liners that produced no project output, unless they changed a design decision.
8. Paraphrase prompts; do not dump full chat logs.
9. Keep cells short (1-2 sentences). Plain ASCII only: no arrows, em dashes, fancy quotes, or special symbols.
10. Dates: MM-DD-YYYY or MM-DD-YYYY to MM-DD-YYYY for multi-day spans.
11. Area: short label (FPGA, Firmware, GUI, PCB, Docs, Website, Report, Research, etc.).
12. Output Usage & Verification: what we did with the answer (files changed, design choice, sim/bench check, report edit). Be honest if it was advice-only.
13. Sort rows by date ascending.
14. Output ONLY:
    - one short line listing tools/models covered
    - then the markdown table
    - then a one-line note listing anything I still need to add manually
   No intro essay. No HTML unless I ask.

Optional notes / pasted history from me (may be empty):
---
<PASTE EXPORTS OR BULLET LIST HERE>
---
```

---

## What Rye does next

1. Paste their table into `Agents/teammate_inbox.md`
2. In Cursor: `merge teammate_inbox into the appendix`
