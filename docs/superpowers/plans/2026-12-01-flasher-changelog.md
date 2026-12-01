# Flasher "what's new" Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Each device panel on the web flasher shows the latest release's thN, size, date and "มีอะไรใหม่" list from the release notes.

**Architecture:** `assemble.py` parses the release notes (passed by `pages-flasher.yml`) and writes `notes` and `size` into every `<id>.json` manifest. A small module `web-flasher/release-info.js` turns `**bold**` text into segments; `flasher.js` fetches the shown panel's manifest and builds the block with DOM nodes (`textContent` only).

**Tech Stack:** Python 3 (unittest), vanilla JS ES modules (node test like `partitions.test.mjs`), GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-01-flasher-changelog-design.md`

## Global Constraints

- Notes source: bullets under the line `มีอะไรใหม่:` in the GitHub release body; nested bullets (two-space indent) and `**bold**` kept.
- No GitHub API calls from the browser; no release-note text through `innerHTML`.
- Missing section → manifest `notes: []`, panel hides the list; deploy still succeeds.
- Panel copy: `CrossPoint ภาษาไทย <version>`, `<size> MB · <Thai date>`, heading `มีอะไรใหม่`, link `ดูรุ่นก่อนหน้า` → `https://github.com/thaitop/crosspoint-thai/releases`.
- Style: existing Paper Green look (green/yellow only, `web-flasher/DESIGN.md`).
- Commits need owner approval; no push without instruction.

## Review Focus

- Notes containing `<script>` or `<b>` text → shown as literal text (Task 2 node test `inline segments keep raw HTML as text` + DOM built with textContent).
- CRLF line endings in the release body (GitHub UI edits) → parsed the same (Task 1 test `test_notes_crlf`).
- Section followed by `### ไฟล์` heading or a plain paragraph → list stops there (Task 1 test `test_notes_stop_at_heading`).
- Unclosed `**` → text kept, no bold (Task 2 test).
- Manifest fetch fails → panel shows no block, install button still works (Task 3 manual check).

---

### Task 1: Parse notes and size in `assemble.py`

**Files:** `web-flasher/assemble.py`, `web-flasher/test_site.py`, `.github/workflows/pages-flasher.yml`

**Interfaces:**
- Produces: `parse_notes(body: str) -> list[dict]` — each item `{"text": str, "items": [str]}`; manifest keys `notes` (that list) and `size` (int bytes = sum of the device's `expected_parts` files). `assemble(site, tag, date, notes_body="")`; CLI `assemble.py <site_dir> <tag> <date> [notes_file]`.

- [ ] **Step 1: Tests** in `test_site.py`:
  - `test_notes_parsed`: body `"intro\n\nมีอะไรใหม่:\n- A **b**\n  - a1\n- C\n\n### ไฟล์\n- x"` → `[{"text":"A **b**","items":["a1"]},{"text":"C","items":[]}]`.
  - `test_notes_stop_at_heading`: list ends at `### ไฟล์` and at a non-bullet paragraph.
  - `test_notes_crlf`: same body with `\r\n` → same result.
  - `test_notes_missing`: body without the line → `[]`.
  - `test_manifest_notes_and_size`: `assemble(site, "th-4", "2026-12-01", body)` → x4pro manifest `notes` equals parsed list, `size == sum of its parts' bytes`; picco `size` = its firmware.bin bytes; `check_site` passes.
- [ ] **Step 2:** `python3 -m unittest web-flasher/test_site.py` → new tests fail.
- [ ] **Step 3:** Implement. Bullet = line starting `- ` or `* ` at indent 0 (item) or 2+ (sub-item); blank lines inside the list allowed only if the next non-blank line is a bullet.
- [ ] **Step 4:** Tests pass.
- [ ] **Step 5:** `pages-flasher.yml`: `gh release view "$TAG" ... --json body -q .body > notes.md`, pass `notes.md` as 4th arg. `actionlint` → clean.

### Task 2: Inline formatting module

**Files:** Create `web-flasher/release-info.js`, `web-flasher/release-info.test.mjs`; add to the Pages copy list in `pages-flasher.yml` and to `check_site.py` required files if it lists modules (like `partitions.js`).

**Interfaces:**
- Produces: `export function inlineSegments(text: string): {text: string, bold: boolean}[]`; `export function formatSize(bytes: number): string` → `"5.5 MB"` (one decimal, 1 MB = 1,048,576 bytes).

- [ ] **Step 1: Tests** (`node --test web-flasher/release-info.test.mjs`): `"A **b** c"` → `[A ,b(bold), c]`; `"no bold"` → one segment; `"open **x"` → one plain segment `"open **x"`; `"<script>x</script>"` → one plain segment with that exact text; `formatSize(5767168)` → `"5.5 MB"`.
- [ ] **Step 2:** Run → fails (module missing).
- [ ] **Step 3:** Implement.
- [ ] **Step 4:** Run → pass; `node --test web-flasher/partitions.test.mjs` still passes.

### Task 3: Panel block

**Files:** `web-flasher/flasher.js`, `web-flasher/index.html` (one empty `<div class="release-info" data-release-info hidden></div>` in each `.device-body` before the install button), `web-flasher/style.css`, `web-flasher/check_site.py` / `test_site.py` if they assert panel markup.

- [ ] **Step 1:** In `showPanel`, when a panel is shown and its block is still empty, fetch `panel.dataset.flash` once and render: title, `formatSize(m.size) · date` (same Thai date format as the hero badge), `มีอะไรใหม่` + `<ul>` from `m.notes` (sub-`<ul>` for `items`, `<strong>` for bold segments, all text via `textContent`), link `ดูรุ่นก่อนหน้า`. On fetch error leave it hidden. Omit the list when `notes` is empty.
- [ ] **Step 2:** Style within Paper Green; readable on mobile width.
- [ ] **Step 3:** Local check: copy `web-flasher/` to a scratch dir, run `assemble.py` with fake bins (as test_site does) and a sample notes file containing `<script>`, serve with `python3 -m http.server`, open in Chrome (chrome-devtools MCP) → screenshot X4 Pro and Picco panels; `<script>` shows as text; console has no errors.
- [ ] **Step 4:** `python3 -m unittest web-flasher/test_site.py`, both node tests, `actionlint` → all pass.
- [ ] **Step 5:** Commit (after owner approval) `feat(web-flasher): show what's new for the latest release`.
