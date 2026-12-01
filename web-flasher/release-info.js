// Helpers for the "what's new" block. Release-note text is only ever placed
// with textContent; these return plain strings.

// Split text on **bold** pairs. An unpaired ** stays as text.
export function inlineSegments(text) {
  const segments = [];
  let rest = text;
  for (;;) {
    const open = rest.indexOf("**");
    const close = open < 0 ? -1 : rest.indexOf("**", open + 2);
    if (close < 0) break;
    if (open > 0) segments.push({ text: rest.slice(0, open), bold: false });
    segments.push({ text: rest.slice(open + 2, close), bold: true });
    rest = rest.slice(close + 2);
  }
  if (rest || segments.length === 0) segments.push({ text: rest, bold: false });
  return segments;
}

export function formatSize(bytes) {
  return `${(bytes / 1048576).toFixed(1)} MB`;
}

// "2026-12-01" -> "1 ธ.ค. 2026" (Gregorian year, as on the hero badge).
export function formatThaiDate(isoDate) {
  return new Date(`${isoDate}T00:00:00`).toLocaleDateString("th-TH", {
    day: "numeric",
    month: "short",
    year: "numeric",
    calendar: "gregory",
  });
}
