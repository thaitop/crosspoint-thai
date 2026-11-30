// Counts finished web-flasher installs per device in KV.
// POST /flash/<device id>  -> 204, one KV write
// GET  /count              -> {"total": n, "devices": {"<id>": n}}
import devices from "../devices.json" with { type: "json" };

const IDS = new Set(devices.map((d) => d.id));

function json(body, origin) {
  return new Response(JSON.stringify(body), {
    headers: {
      "content-type": "application/json",
      "access-control-allow-origin": origin,
      "cache-control": "max-age=60",
    },
  });
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    const match = url.pathname.match(/^\/flash\/([a-z0-9_]+)$/);

    if (request.method === "POST" && match) {
      // Only the Pages site counts; other callers and unknown ids are ignored.
      if (request.headers.get("origin") !== env.ALLOWED_ORIGIN || !IDS.has(match[1])) {
        return new Response(null, { status: 403 });
      }
      // Read-then-write: two installs in the same moment may count as one.
      const key = `flash:${match[1]}`;
      const count = Number(await env.COUNTS.get(key)) || 0;
      await env.COUNTS.put(key, String(count + 1));
      return new Response(null, { status: 204 });
    }

    if (request.method === "GET" && url.pathname === "/count") {
      const counts = {};
      let total = 0;
      for (const id of IDS) {
        const n = Number(await env.COUNTS.get(`flash:${id}`)) || 0;
        counts[id] = n;
        total += n;
      }
      return json({ total, devices: counts }, env.ALLOWED_ORIGIN);
    }

    return new Response("not found", { status: 404 });
  },
};
