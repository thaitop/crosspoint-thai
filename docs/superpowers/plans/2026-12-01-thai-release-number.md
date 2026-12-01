# Thai release number Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Show one Thai release number (`thN`) on the device, the web flasher and GitHub releases, and make Wi-Fi OTA follow the fork's releases by that number.

**Architecture:** N lives in `platformio.ini` (`[crosspoint] thai_release`) and is appended to `CROSSPOINT_VERSION`. A small header-only parser (`src/network/ThaiRelease.h`) feeds `OtaUpdater::isUpdateNewer()`. `release-thai.yml` checks N against the tag, builds from pinned refs, attaches OTA-named copies and promotes the pre-release. `assemble.py` writes `thN` and the release date for the flasher badge.

**Tech Stack:** C++20 firmware (PlatformIO), GoogleTest host tests, GitHub Actions (bash + gh), Python 3 (web-flasher scripts), vanilla JS.

**Spec:** `docs/superpowers/specs/2026-12-01-thai-release-number-design.md`

## Global Constraints

- Device version: `<x.y.z>-th<N>`, e.g. `2.0.0-th4` (`thai-2.0.0`), `2.1.0-th4` (`thai-eink4plus`). No board suffix. RC envs keep `-rc+<hash>` after `-th<N>`; `-slim` stays after `-th<N>`.
- First value: `thai_release = 4` on both branches.
- Tags: release `th-<N>`; Plus source tag `th-<N>-plus`. Old `th-2026.*` tags are left alone and never rebuilt.
- OTA URL: `https://api.github.com/repos/thaitop/crosspoint-thai/releases/latest`.
- OTA asset: `crosspoint-<tag><suffix>.bin` (unchanged code); suffix = board name, `-x3-x4` for the C3 image; Plus = `-metalio_eink4_plus`.
- OTA offers an update only when the release's N > the device's N; anything unparsable (incl. upstream tags like `2.1.0`) is never newer.
- Flasher badge: `th<N> · <Thai date>`.
- `scripts/git_branch.py` dev versions and `release.yml` (`v*`) are unchanged.
- Commits need owner approval; no push without an explicit instruction.

## Review Focus

- Upstream-style tag `2.1.0` or `v2.1.0` as latest release → never newer (Task 1 test `UpstreamTagNeverNewer`).
- Device version without `-th` (dev build `2.0.0-dev-…`) → never newer, no crash (Task 1 test `DevBuildNeverNewer`).
- Multi-digit N (`th-10` vs `2.0.0-th9`) → newer (Task 1 test `MultiDigit`).
- Tag with trailing text (`th-4-plus`, `th-4x`) → not a release tag (Task 1 test `TagMustBeExact`).
- Pages site must not receive the OTA copies (`crosspoint-th-*.bin`) → Task 5 download filter.

---

### Task 1: Thai release parser and OTA (branch `thai-2.0.0`)

**Files:**
- Create: `src/network/ThaiRelease.h`
- Create: `test/thai_release/ThaiReleaseTest.cpp`, `test/thai_release/CMakeLists.txt` (copy the `test/home_button/CMakeLists.txt` pattern)
- Modify: `test/CMakeLists.txt` (add `add_subdirectory(thai_release)` near `release_json_parser`)
- Modify: `src/network/OtaUpdater.cpp:22` (URL), `:94-130` (`isUpdateNewer`)

**Interfaces:**
- Produces (header-only, `namespace thai_release`):
  - `int fromTag(const char* tag)` — `"th-<digits>"` exactly → N; else `-1`.
  - `int fromVersion(const char* version)` — digits right after the first `"-th"` → N (`"2.0.0-th4-rc+abc"` → 4); else `-1`.
  - `bool isNewer(const char* latestTag, const char* currentVersion)` — both parse and latest > current; or both parse, equal, and `currentVersion` contains `"-rc"`; else `false`. Null-safe.

- [ ] **Step 1: Write tests** in `ThaiReleaseTest.cpp`:
  - `FromTag`: `th-4`→4, `th-10`→10, `th-0`→0; `th-`, `th-4-plus`, `th-4x`, `th-2026.11.28`, `2.1.0`, `v2.1.0`, `""`, `nullptr` → -1 (name `TagMustBeExact`).
  - `FromVersion`: `2.0.0-th4`→4, `2.1.0-th12`→12, `2.0.0-th4-rc+abc1234`→4, `2.0.0-th4-slim`→4; `2.0.0`, `2.0.0-x4pro`, `2.0.0-th`, `nullptr` → -1.
  - `IsNewer`: `("th-5","2.0.0-th4")` true; `("th-4","2.0.0-th4")` false; `("th-3","2.0.0-th4")` false; `("th-4","2.0.0-th4-rc+abc")` true.
  - `UpstreamTagNeverNewer`: `("2.1.0","2.0.0-th4")`, `("v9.9.9","2.0.0-th4")` false.
  - `DevBuildNeverNewer`: `("th-5","2.0.0-dev-thai-2.0.0-abc1234")` false.
  - `MultiDigit`: `("th-10","2.0.0-th9")` true.
- [ ] **Step 2:** Build host tests → `ThaiReleaseTest` fails to compile (header missing).
- [ ] **Step 3:** Implement `ThaiRelease.h` (`<cstdlib>`, `<cstring>` only; no heap).
- [ ] **Step 4:** Host tests → `ThaiReleaseTest` all pass.
- [ ] **Step 5:** In `OtaUpdater.cpp`: set the URL; `isUpdateNewer()` keeps its `updateAvailable`/empty guards, then returns `thai_release::isNewer(latestVersion.c_str(), CROSSPOINT_VERSION)`. Remove the x.y.z code.
- [ ] **Step 6:** Commit `feat: OTA follows Thai releases by th number`.

### Task 2: Version string in `platformio.ini` (branch `thai-2.0.0`)

**Files:** Modify `platformio.ini` (`[crosspoint]` at line 8, every `-DCROSSPOINT_VERSION=` line).

- [ ] **Step 1:** Add `thai_release = 4` under `version = 2.0.0`.
- [ ] **Step 2:** Rewrite every `-DCROSSPOINT_VERSION=` value to `${crosspoint.version}-th${crosspoint.thai_release}` plus the existing `-rc+${sysenv.CROSSPOINT_RC_HASH}` or `-slim` tail; drop board tails (`-x4pro`, `-x4c`, `-metalio_eink4`, `-papermono`, `-eego_a4`, …).
- [ ] **Step 3:** Verify: `grep -n 'CROSSPOINT_VERSION=' platformio.ini | grep -v -- '-th\${crosspoint.thai_release}'` → no output.
- [ ] **Step 4:** Build `x4pro` (core 6.1.19, `~/.platformio`) → SUCCESS; `strings .pio/build/x4pro/firmware.bin | grep -m1 -- '-th4'` shows `2.0.0-th4`.
- [ ] **Step 5:** Commit `feat: Thai release number th4 in the firmware version`.

### Task 3: Port to `thai-eink4plus` (worktree `../crosspoint-thai-eink4plus`)

- [ ] **Step 1:** `git cherry-pick` the Task 1 commit. Resolve any conflict in `OtaUpdater.cpp` keeping the same result.
- [ ] **Step 2:** Apply Task 2 to this branch's `platformio.ini` (`version = 2.1.0`, add `thai_release = 4`; Plus env line 528 drops `-metalio_eink4_plus`).
- [ ] **Step 3:** Host tests (core dir `~/.platformio-eink4plus`) → `ThaiReleaseTest` passes; other results as before (2 known upstream failures).
- [ ] **Step 4:** Build `metalio_eink4_plus` → SUCCESS; firmware contains `2.1.0-th4`.
- [ ] **Step 5:** Commit (same messages as Tasks 1–2).

### Task 4: Release workflow (`.github/workflows/release-thai.yml`, branch `thai-2.0.0`)

- [ ] **Step 1: Trigger.** `on.release.types: [prereleased]`; keep `workflow_dispatch` (input `tag`). Header comment explains the pre-release → promote flow and the `th-<N>-plus` tag.
- [ ] **Step 2: `check` job** (runs first; `build` `needs: check`): fetch tags; `TAG` must match `^th-[0-9]+$`; `N=${TAG#th-}`; for refs `$TAG` and `$TAG-plus`, `git show <ref>:platformio.ini` must contain `thai_release = $N`; fail with a clear message naming the ref otherwise (missing `-plus` tag fails too).
- [ ] **Step 3: Plus row** `ref:` becomes the `-plus` tag (matrix value `plus`, resolved to `${TAG}-plus` in checkout). Remove the `eink4plus-commit.txt` / release-notes step or keep it reporting that tag's SHA.
- [ ] **Step 4: OTA copies** in "Prepare assets": matrix gains `ota:` suffix (`x4pro`, `metalio_eink4_plus`, `x3-x4`, `x4c`, `sticky`, `papermono`, `metalio_eink4`, `eego_a4`, `picco`); copy `firmware.bin` to `out/crosspoint-$TAG-$OTA.bin`. Publish check expects 26 `.bin` files (9 + 8 factory + 9 OTA).
- [ ] **Step 5: Promote** after upload: if the release is a pre-release, `gh release edit "$TAG" --prerelease=false --latest`. Then "Decide deploy" as today.
- [ ] **Step 6:** `actionlint` (via `uvx` or skip with a recorded reason) and `python3 -c 'import yaml,sys;yaml.safe_load(open(sys.argv[1]))' .github/workflows/release-thai.yml` → no error.
- [ ] **Step 7:** Commit `ci: th-N releases with number check, pinned Plus and OTA assets`.

### Task 5: Web flasher (branch `thai-2.0.0`)

**Files:** `web-flasher/assemble.py`, `web-flasher/test_site.py`, `web-flasher/index.html:572`, `.github/workflows/pages-flasher.yml:48-49`

- [ ] **Step 1: Tests** in `test_site.py`: `assemble(site, "th-4", "2026-12-01")` → manifest `version == "th4"`, `date == "2026-12-01"`; old tag `"th-2026.11.28"` → `version == "th-2026.11.28"`. Update existing calls to pass a date.
- [ ] **Step 2:** Run `python3 -m unittest web-flasher/test_site.py` → new tests fail.
- [ ] **Step 3:** `assemble(site: Path, tag: str, date: str)`; `manifest(device, tag, date)` writes `version` = `th<N>` for `th-<N>` tags (else the tag) and `date`. CLI: `assemble.py <site_dir> <tag> <date>`.
- [ ] **Step 4:** Tests pass; `check_site` still passes.
- [ ] **Step 5:** `pages-flasher.yml`: download only `-p '*-firmware*.bin'`; date from `gh release view "$TAG" --json publishedAt -q .publishedAt | cut -c1-10`; pass it to `assemble.py`.
- [ ] **Step 6:** `index.html`: badge shows `m.version`, plus ` · ` and the date formatted with `toLocaleDateString("th-TH", {day:"numeric", month:"short", year:"numeric", calendar:"gregory"})` when `m.date` exists. Check locally: serve `web-flasher/` with a hand-made `x4pro.json` → badge reads `th4 · 1 ธ.ค. 2026`.
- [ ] **Step 7:** Commit `feat(web-flasher): show th number and release date`.

### Task 6: Docs (both branches' README as applicable)

- [ ] **Step 1:** Thai README: where to read the version (boot screen, Settings, About), that `thN` matches the flasher badge, and that Settings → OTA now updates to the newest Thai release.
- [ ] **Step 2:** Release checklist (README section for maintainers): bump `thai_release` on both branches and push; tag Plus commit `th-<N>-plus` and push the tag; create release `th-<N>` as pre-release; CI promotes it.
- [ ] **Step 3:** Commit `docs: Thai release numbers and OTA`.

### Handoff

- Run `firmware-handoff` (four reviews) over both branches' diffs; final builds `x4pro` and `metalio_eink4_plus`; host tests on both.
- Owner hardware check: boot screen / Settings / About show `2.0.0-th4` (X4 Pro by SD card) and `2.1.0-th4` (Plus by USB); Settings → OTA on th4 says no update (latest is still `th-2026.11.28`, unparsable → not newer).
- First real OTA test happens at th5 (owner's choice).
