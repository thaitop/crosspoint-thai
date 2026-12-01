# What's new on the web flasher (short design)

## Intent

On the install panel of each device, show the latest release's number, size,
date and "what's new" list, like the upstream flasher. It serves people who
already run CrossPoint Thai (compare with `thN` on their device and decide to
update) and first-time visitors.

## Goals

- Each device panel shows, above the install button:
  `CrossPoint ภาษาไทย th<N>`, `<size> · <Thai date>`, "มีอะไรใหม่" with the
  release's list, and a link "ดูรุ่นก่อนหน้า" to the GitHub Releases page.
- The list comes from the GitHub release notes: the bullet list under the line
  `มีอะไรใหม่:`, up to the next blank line followed by a non-bullet line or a
  heading. Nested bullets and `**bold**` are kept.
- Items for one device only are labelled by the owner inside the item text,
  for example "(E-Ink4-Plus)". Every device shows the same list.

## Non-goals / anti-goals

- No older releases on the page (link only).
- No GitHub API calls from the visitor's browser.
- Release-note text must never become raw HTML on the page (escape it).
- A release without `มีอะไรใหม่:` must still deploy; the panel then omits that
  part.

## Approach

Picked: bake into each device manifest at deploy time.
`pages-flasher.yml` passes the release notes to `assemble.py`, which writes
`notes` (list of items, each with optional sub-items, as plain strings with
`**bold**` kept as a marker) and `size` (bytes of the file the panel installs)
into `<id>.json`. The page already fetches that manifest; flasher.js renders it.
Rejected: browser fetches the GitHub API (60 requests/hour/IP, can disagree with
the deployed files); writing into the HTML at deploy (manifests already carry
per-release data).

## Left to the builder

- Exact JSON shape, Markdown subset parsing (`-`/`*` bullets, two-space nesting,
  `**bold**`), size formatting (MB, one decimal), panel styling within the
  existing Paper Green look (`web-flasher/DESIGN.md`, green/yellow only).
- Which file's size to show for split vs app-only devices (the bytes written).
- Tests in `web-flasher/test_site.py` for parsing (normal notes, missing
  section, nested items, HTML in notes is escaped on render).
