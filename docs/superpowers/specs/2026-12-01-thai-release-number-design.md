# Thai release number on the device, web flasher, and OTA (design)

## Intent

People who install CrossPoint Thai should be able to read the version on their
device and compare it with the web flasher at a glance. Today they cannot: the
flasher shows the release tag (`th-2026.11.28`), the device shows the upstream
version (`2.0.0-x4pro`, or `2.1.0` on the Plus).

The device should also tell them when a newer Thai release exists. Today Wi-Fi
OTA checks **upstream** releases (`src/network/OtaUpdater.cpp:22`); when upstream
ships a newer x.y.z, a Thai device offers it, and installing it removes Thai.

## Goals

- One short Thai release number, `thN`, shown the same way everywhere:
  - Device: `CROSSPOINT_VERSION` = `<upstream x.y.z>-th<N>`, for example
    `2.0.0-th4` (X4 Pro and other `thai-2.0.0` boards) and `2.1.0-th4`
    (Plus, `thai-eink4plus`). No board suffix (`-x4pro`, `-metalio_eink4`, ...).
  - Git tag and GitHub release: `th-<N>`, for example `th-4`.
  - Web flasher badge: `th<N>`, with the release date beside it
    (for example "th4 · 1 ธ.ค. 2026").
- Numbering: the three existing date releases count as th1-th3
  (`th-2026.11.26`, `th-2026.11.27`, `th-2026.11.28`). The next release is th4.
  Old tags stay as they are.
- Wi-Fi OTA checks `thaitop/crosspoint-thai` releases and offers an update only
  when the latest release's N is greater than the device's N.

## Non-goals

- No renaming of old tags or releases.
- No change to how the web flasher installs firmware.
- No change for upstream builds (`version = x.y.z` stays the upstream base).

## Anti-goals

- A Thai device must never be offered upstream firmware through OTA.
- A device must never install firmware for another board through OTA (the
  existing board-tag check stays).
- The number on a device must never differ from the release it was built for:
  a release whose tag does not match the source must not be published.

## Constraints

- Two branches build one release: `thai-2.0.0` (8 builds, core 6.1.19) and
  `thai-eink4plus` (Plus, core 6.2.0). Each has its own `platformio.ini`; both
  must carry the same N.
- Version text must still start with `x.y.z`: plugins receive it as
  `{firmware_version}` (`src/activities/plugins/PluginCatalogActivity.cpp:451`).
- The X4 Pro has no USB; owners update by SD card or OTA.
- Commits need the owner's approval; pushes need an explicit instruction.

## Approaches

Where N comes from (picked: 1).

1. **Picked: N lives in `platformio.ini`** as `thai_release = <N>` under
   `[crosspoint]`. `CROSSPOINT_VERSION` appends `-th${crosspoint.thai_release}`.
   Before a release, one commit on each branch bumps N. CI refuses to build if
   the tag's N differs from the file's. Local USB builds show the real number.
2. CI injects N from the tag: no file bump, but local builds have no number
   (`-th-dev`), so the owner's own test flashes can't be compared.

OTA source (picked: A).

- **Picked: A. OTA follows the fork's releases.** Users get Thai updates from
  the device, which matters most for the X4 Pro.
- B. Hide OTA in Thai builds: smaller, but users must watch the flasher.

Display format: `2.0.0-th4` was picked over a full date
(`2.0.0-th.2026.11.28`, too long for the Settings header) and over short dates
(`th.11.28` repeats next year; `th.261128` is hard to read).

## Decided design

### Version string

- `platformio.ini` `[crosspoint]` gains `thai_release = 4` on both branches.
- *[call]* Every firmware env in this fork that sets `-DCROSSPOINT_VERSION` uses
  `${crosspoint.version}-th${crosspoint.thai_release}`. Board suffixes are
  dropped. RC envs (`-rc+hash`) may keep their RC suffix after the th part.

### OTA

- `latestReleaseUrl` points to
  `https://api.github.com/repos/thaitop/crosspoint-thai/releases/latest`.
  `releases/latest` excludes pre-releases, matching the flasher deploy rule.
- Asset name stays `crosspoint-<tag_name><suffix>.bin`, so for tag `th-4` the
  X4 Pro looks for `crosspoint-th-4-x4pro.bin`, and X3/X4 for
  `crosspoint-th-4-x3-x4.bin`. Suffix rules stay as they are (board name from
  `FirmwareBoardTag`, `x3-x4` for the C3 image).
- `isUpdateNewer()` compares only N: parse N from the tag (`th-<N>`) and from
  `CROSSPOINT_VERSION` (after `-th`). Not newer when either cannot be parsed.

### Release workflow (`.github/workflows/release-thai.yml`)

(Builder's-call items below are marked *[call]*: decided by the agent, open to
the owner's correction.)

- Accepts tags `th-<N>`. It already filters on the `th-` prefix.
- *[call]* A release starts as a **pre-release** `th-<N>` (pre-releases are
  hidden from `releases/latest`, so OTA and the flasher deploy ignore it). CI
  checks N, builds, uploads, then promotes it to a full release, which makes it
  latest and deploys the flasher. On any failure it stays a pre-release. The
  workflow trigger and permissions change to support this.
- Fails before building if any build's `crosspoint.thai_release` differs from
  the tag's N.
- *[call]* The Plus is pinned per release: the owner tags the Plus commit
  `th-<N>-plus`, and the Plus matrix row builds that tag instead of the
  `thai-eink4plus` tip. CI fails if `th-<N>-plus` is missing. Old releases
  (th1-th3) are not rebuilt.
- Uploads, beside the existing `<id>-firmware.bin` assets, a copy named for
  OTA: `crosspoint-th-<N>-<board suffix>.bin` for every build that OTA serves.

### Web flasher

- `assemble.py` writes `version: "th<N>"` (from tag `th-<N>`) and the release
  date to each manifest. The badge shows "th4 · 1 ธ.ค. 2026".
- Old date tags (`th-2026.*`) are never re-assembled, so no special case is
  needed.

### Docs

- README (Thai): how to read the version and how OTA updates now work.
- Release steps (where the owner keeps them): bump N on both branches, push
  both, tag the Plus commit `th-<N>-plus`, create release `th-<N>` as a
  pre-release; CI promotes it.

## Left to the builder

- Exact parsing code and its host test.
- The OTA asset suffix for the Plus (its `FirmwareBoardTag` name on
  `thai-eink4plus`), and whether Picco is served by OTA. It installs only the
  app at 0xE0000; follow what the device's OTA path expects.
- Thai date formatting on the flasher.
- Where the release checklist lives.

## Verification

- Host test: N comparison (`th4` vs `th5`, equal, missing, malformed, upstream
  tags like `2.1.0`, which must never be newer).
- Build both branches; boot screen, Settings header, About and the web server
  `/api/status` show `2.0.0-th4` / `2.1.0-th4`.
- CI dry run with a mismatched tag fails before building.
- Hardware (owner's choice: the real releases are the test, no test repo or
  configurable OTA URL): install th4 by SD or USB; when th5 is released, use
  Settings → OTA to find th5, download the right board's file, and boot
  `...-th5`. If OTA fails, users still update by the flasher or SD card.
- *[call]* `release.yml` (`v*` tags) is left as is; this fork does not create
  `v*` tags.
