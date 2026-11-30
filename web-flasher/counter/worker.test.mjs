// Run: node --test web-flasher/
import assert from "node:assert/strict";
import { test } from "node:test";
import worker from "./worker.js";

const ORIGIN = "https://thaitop.github.io";

function env() {
  const store = new Map();
  return {
    ALLOWED_ORIGIN: ORIGIN,
    COUNTS: { get: async (k) => store.get(k) ?? null, put: async (k, v) => void store.set(k, v) },
  };
}

const post = (path, origin = ORIGIN) =>
  new Request(`https://w.example${path}`, { method: "POST", headers: { origin } });

test("counts finished installs per device", async () => {
  const e = env();
  assert.equal((await worker.fetch(post("/flash/x4"), e)).status, 204);
  assert.equal((await worker.fetch(post("/flash/x4"), e)).status, 204);
  assert.equal((await worker.fetch(post("/flash/picco"), e)).status, 204);
  const body = await (await worker.fetch(new Request("https://w.example/count"), e)).json();
  assert.equal(body.total, 3);
  assert.equal(body.devices.x4, 2);
  assert.equal(body.devices.picco, 1);
  assert.equal(body.devices.x4pro, 0);
});

test("ignores other origins and unknown devices", async () => {
  const e = env();
  assert.equal((await worker.fetch(post("/flash/x4", "https://evil.example"), e)).status, 403);
  assert.equal((await worker.fetch(post("/flash/nope"), e)).status, 403);
  assert.equal((await worker.fetch(post("/flash/x4", null), e)).status, 403);
  const body = await (await worker.fetch(new Request("https://w.example/count"), e)).json();
  assert.equal(body.total, 0);
});
