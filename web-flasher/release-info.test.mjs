// Run: node --test web-flasher/
import assert from "node:assert/strict";
import { test } from "node:test";
import { formatSize, inlineSegments } from "./release-info.js";

test("bold marks become bold segments", () => {
  assert.deepEqual(inlineSegments("A **b** c"), [
    { text: "A ", bold: false },
    { text: "b", bold: true },
    { text: " c", bold: false },
  ]);
});

test("plain text is one segment", () => {
  assert.deepEqual(inlineSegments("no bold"), [{ text: "no bold", bold: false }]);
});

test("an unclosed ** stays as text", () => {
  assert.deepEqual(inlineSegments("open **x"), [{ text: "open **x", bold: false }]);
});

test("inline segments keep raw HTML as text", () => {
  assert.deepEqual(inlineSegments("<script>x</script>"), [{ text: "<script>x</script>", bold: false }]);
});

test("size in MB with one decimal", () => {
  assert.equal(formatSize(5767168), "5.5 MB");
});
