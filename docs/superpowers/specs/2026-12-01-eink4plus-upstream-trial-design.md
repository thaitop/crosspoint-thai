# Try the 2026-11-30 upstream Metalio Plus update (design)

## Intent

The owner wants to try the whole upstream update on the Metalio E-Ink4-Plus:
the configurable AI (side shortcut) key and the upstream fix for screen
flashing. "Whole" includes the upstream SDK, replacing our own single-flash
SDK fork for this trial.

## Goals

- Merge `upstream/feat-metalio-eink4plus` (d69f78d2) into a trial branch
  `thai-eink4plus-upstream`, made from `thai-eink4plus` (5f3f7cc3).
- Plus works as upstream does: AI key tap / double tap / long press actions,
  upstream refresh behavior, upstream frontlight behavior.
- All Thai features keep working (Thai text, word breaking, Calendar and
  Shelf home, Thai UI fonts).

## Non-goals

- No change to `thai-eink4plus`, `thai-2.0.0` (X4 Pro), or the SDK fork branch
  `fix/plus-single-flash`.
- No new features beyond what upstream added.

## Anti-goals

- The trial must not lose the way back: `thai-eink4plus` stays flashable.
- No stale reader cache: an old cached section must not be read with the
  new format.

## Approaches

- **Trial branch (picked).** Merge on a new branch. If the owner likes it,
  fast-forward `thai-eink4plus` later; if not, keep using `thai-eink4plus`.
  Picked because the owner wants to try it first, and the parts it replaces
  (flash fix, frontlight) were already hardware-accepted.
- Merge straight into `thai-eink4plus`: one step less, but going back means
  reverting a merge.
- Replay Thai work onto fresh upstream: much more work for the same result.

## Conflict decisions

| Path | Decision |
| --- | --- |
| `freeink-sdk`, `.gitmodules` | Upstream: Free-Ink `freeink-sdk` main, commit 8f27ca3. |
| `src/activities/boot_sleep/SleepActivity.cpp` | Upstream version (#4620); drop our app-side flash change. |
| `lib/Epub/Epub/Section.cpp`, `docs/file-formats.md` | Both sides use `SECTION_FILE_VERSION = 77` for different formats. Set 78 and document it. |
| `README.md` | Keep our Thai sections, take upstream text elsewhere. |

## Other work

- Translate the three new strings (`STR_SHORTCUT_BUTTON_*`) into Thai.
- Build `metalio_eink4_plus` with the 6.2.0 core
  (`PLATFORMIO_CORE_DIR=~/.platformio-eink4plus`); check that the app still fits the
  partition (it was 96.6% with `custom_i18n_builtin_langs = th`).
- Run host tests that cover Thai text and merged code.

## Left to the builder

- Resolution of the README conflict text.
- Any small compile fixes the merge needs, kept to the merge commit.

## Verification (owner, on hardware)

Flash over USB. Check: AI key actions, flashing on screen change, wake, and
sleep, frontlight brightness and warmth, Thai reading and home screens.
