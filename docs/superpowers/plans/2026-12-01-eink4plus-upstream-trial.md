# Metalio Plus upstream trial Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Merge `upstream/feat-metalio-eink4plus` (d69f78d2) into `thai-eink4plus-upstream` so the owner can try the upstream AI key and refresh behavior with all Thai features.

**Architecture:** One merge commit on a trial branch, conflicts resolved per the spec table, then a small Thai translation commit. Upstream SDK replaces our SDK fork for this branch only.

**Tech Stack:** C++ firmware, PlatformIO (pioarduino core 6.2.0 in `~/.platformio-eink4plus`), git submodules, YAML i18n.

**Spec:** `docs/superpowers/specs/2026-12-01-eink4plus-upstream-trial-design.md`

## Global Constraints

- Work only in worktree `/Users/thaitop/Documents/GitHub/crosspoint-thai-eink4plus`, branch `thai-eink4plus-upstream`.
- Do not change `thai-eink4plus`, `thai-2.0.0`, or SDK fork branch `fix/plus-single-flash`.
- SDK: `https://github.com/Free-Ink/freeink-sdk.git`, branch `main`, commit `8f27ca358d44597f9a5c879b03256843a524aa69`.
- `SECTION_FILE_VERSION = 78`.
- Build: `PLATFORMIO_CORE_DIR=~/.platformio-eink4plus ~/.platformio-eink4plus/penv/bin/pio run -e metalio_eink4_plus`.
- Commits need explicit owner approval; never push without an explicit push instruction.

## Review Focus

- Old cached Thai sections (v77 from either side) on the SD card: must rebuild, not misrender → Task 1 bumps to 78.
- Thai UI glyphs in upstream's shrunk built-in font tables (#4609): Thai menu text must still render → Task 3 build + owner check of Thai menus.
- AI key with `frontButtonConfirm` remapped: Confirm still reachable on the front buttons → owner hardware check.
- Firmware size after merge: must fit the app partition → Task 3 size check.
- Thai word breaking after upstream ParsedText/EpdFont changes → Task 3 host tests.

---

### Task 1: Merge upstream and resolve conflicts

**Files:**
- Modify: `.gitmodules`, `freeink-sdk` (gitlink), `src/activities/boot_sleep/SleepActivity.cpp`, `lib/Epub/Epub/Section.cpp`, `docs/file-formats.md`, `README.md`

- [ ] **Step 1:** `git merge --no-ff --no-commit upstream/feat-metalio-eink4plus`. Expected conflicts: exactly the 5 paths above (plus `.gitmodules` if git reports it).
- [ ] **Step 2:** SDK: `git checkout --theirs .gitmodules`; in `freeink-sdk` run `git fetch https://github.com/Free-Ink/freeink-sdk.git main && git checkout 8f27ca358d44597f9a5c879b03256843a524aa69`; then `git submodule sync && git add .gitmodules freeink-sdk`.
- [ ] **Step 3:** `git checkout --theirs src/activities/boot_sleep/SleepActivity.cpp && git add` it.
- [ ] **Step 4:** `Section.cpp`: take upstream's side, set `SECTION_FILE_VERSION = 78`. `docs/file-formats.md`: keep both v77 notes merged into one `### Version 78` entry saying it combines the Thai dictionary line breaks and the upstream layout changes and rebuilds cached sections.
- [ ] **Step 5:** `README.md`: keep our Thai sections, take upstream text elsewhere.
- [ ] **Step 6:** `git diff --check` and `grep -rn '^<<<<<<<\|^>>>>>>>' --include='*.{cpp,h,md,ini,yaml}' .` → no output. `git submodule update --init --recursive` → succeeds.
- [ ] **Step 7:** Hold the merge uncommitted until Task 3 passes; then commit with owner approval.

### Task 2: Thai strings for the AI key

**Files:**
- Modify: `lib/I18n/translations/thai.yaml` (next to `STR_HOME_BUTTON_LONG_PRESS`, line ~661)

- [ ] **Step 1:** Add, matching the Home-button wording style:
  - `STR_SHORTCUT_BUTTON_TAP: "แตะปุ่มลัด"`
  - `STR_SHORTCUT_BUTTON_DOUBLE_TAP: "แตะปุ่มลัดสองครั้ง"`
  - `STR_SHORTCUT_BUTTON_LONG_PRESS: "กดปุ่มลัดค้าง"`
- [ ] **Step 2:** Run the i18n generator as the build does (part of Task 3 build); expected no missing-key warning for these three.

### Task 3: Verify

- [ ] **Step 1:** Firmware build (command in Global Constraints). Expected: SUCCESS; Flash usage line < 100%. Record the percentage.
- [ ] **Step 2:** Host tests: `uvx cmake --build build/host-test && (cd build/host-test && uvx --from cmake ctest --output-on-failure)` (reconfigure with `uvx cmake -S test -B build/host-test` if needed). Expected: all pass, including `thai_word_break`.
- [ ] **Step 3:** `uvx --from clang-format clang-format --dry-run --Werror` on changed C/C++ files → no output.
- [ ] **Step 4:** Commit merge (Task 1) and translations (Task 2) as two commits, after owner approval.
- [ ] **Step 5:** Owner flashes over USB (`-t upload --upload-port /dev/cu.usbmodem*`) and checks the spec's hardware list.
