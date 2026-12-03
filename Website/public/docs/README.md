# Website documents

Synced automatically by `./deploy-maverick.sh` (via `scripts/sync_docs.sh`).

| Public file / media | Site page | Source of truth |
| --- | --- | --- |
| YouTube embed `BccnFK4jjdM` | `/documents/` (featured primary) | Mini demo video assignment |
| `final-report.pdf` | `/documents/final/` (primary) | `Docs/Official_SD_docs/grp_19_final_report.pdf` |
| `midterm-milestone.pdf` | `/documents/midterm/` | `Docs/Official_SD_docs/grp_19_midterm_milestone.pdf` |
| `divide-and-conquer.pdf` | `/documents/divide-and-conquer/` | `Docs/Official_SD_docs/D_and_C_SD1_v2.pdf` |

Do **not** edit copies under `public/docs/` by hand for official PDFs — update the file in `Docs/Official_SD_docs/`, then redeploy. The deploy script copies newer/changed sources into `public/docs/` and rebuilds when documents change.
