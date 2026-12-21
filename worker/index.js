const MODEL = "@cf/zai-org/glm-4.7-flash";
const ALLOWED_IDS = new Set([1, 939, 1020, 1021, 1764, 1765, 1766, 1767]);
const MAX_PLACEMENTS = 240;

function json(data, status = 200) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" }
  });
}

export default {
  async fetch(request, env) {
    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: {
        "Access-Control-Allow-Origin": "*",
        "Access-Control-Allow-Methods": "POST, OPTIONS",
        "Access-Control-Allow-Headers": "Content-Type, X-DecoAI-Key"
      }});
    }
    if (request.method !== "POST") return json({ error: "POST required" }, 405);
    if (!env.DECOAI_ACCESS_KEY || request.headers.get("X-DecoAI-Key") !== env.DECOAI_ACCESS_KEY) {
      return json({ error: "Unauthorized. Configure the Worker access key." }, 401);
    }

    let input;
    try { input = await request.json(); }
    catch { return json({ error: "Request body must be JSON." }, 400); }

    const b = input.bounds || {};
    const bounds = {
      minX: Number(b.minX), maxX: Number(b.maxX),
      minY: Number(b.minY), maxY: Number(b.maxY)
    };
    if (!Object.values(bounds).every(Number.isFinite) ||
        bounds.maxX - bounds.minX < 1 || bounds.maxY - bounds.minY < 1) {
      return json({ error: "Invalid selected-area bounds." }, 400);
    }

    const system = [
      "You are Deco-AI, an expert Geometry Dash 2.2 level decorator.",
      "Design a cohesive, intentional decoration composition for the user's selected level section.",
      "Use the supplied bounds and selected object positions as spatial context.",
      "Do not place objects randomly. Build visual hierarchy: coherent framing, block-design structures,",
      "balanced motifs, controlled negative space, repeated rhythm, and a clear focal point.",
      "Avoid covering the gameplay path. Keep all placements within the selected bounds plus a small margin.",
      "Use only these real vanilla Geometry Dash object IDs: 1, 939, 1020, 1021, 1764, 1765, 1766, 1767.",
      "Choose scaleX and scaleY from 0.2 to 1.8, rotation from -360 to 360, RGB color values from 0 to 255.",
      "Create between 20 and 100 placements depending on the area and density.",
      "Return ONLY valid JSON: { \"placements\": [{ \"objectId\": 939, \"x\": 100, \"y\": 100, \"scaleX\": 1, \"scaleY\": 1, \"rotation\": 0, \"color\": [150,80,240] }] }.",
      "No markdown, no explanations, no code fences."
    ].join(" ");

    const prompt = {
      bounds,
      selectedObjects: Array.isArray(input.selectedObjects) ? input.selectedObjects.slice(0, 180) : [],
      requestedStyle: String(input.style || "AUTO").slice(0, 24),
      visualReference: String(input.template || "AMETHYST").slice(0, 32),
      density: String(input.density || "MED").slice(0, 12),
      maxPlacements: MAX_PLACEMENTS
    };

    let result;
    try {
      result = await env.AI.run(MODEL, {
        messages: [
          { role: "system", content: system },
          { role: "user", content: JSON.stringify(prompt) }
        ],
        max_tokens: 3500,
        temperature: 0.45
      });
    } catch (error) {
      return json({ error: "AI inference failed.", detail: String(error).slice(0, 300) }, 502);
    }

    let raw = typeof result === "string" ? result :
      (result && (result.response || result.output || result.result));
    if (typeof raw !== "string") raw = JSON.stringify(raw || result);
    raw = raw.trim().replace(/^\x60{3}(?:json)?\s*/i, "").replace(/\s*\x60{3}$/i, "");
    const first = raw.indexOf("{");
    const last = raw.lastIndexOf("}");
    if (first < 0 || last <= first) return json({ error: "Model did not return a JSON decoration plan." }, 502);

    let plan;
    try { plan = JSON.parse(raw.slice(first, last + 1)); }
    catch { return json({ error: "Model returned malformed JSON." }, 502); }
    if (!Array.isArray(plan.placements)) return json({ error: "Plan has no placements array." }, 502);

    const margin = 100;
    const placements = plan.placements.slice(0, MAX_PLACEMENTS).filter(p => {
      return p && ALLOWED_IDS.has(Number(p.objectId)) &&
        [p.x, p.y, p.scaleX, p.scaleY, p.rotation].every(v => Number.isFinite(Number(v))) &&
        Number(p.x) >= bounds.minX - margin && Number(p.x) <= bounds.maxX + margin &&
        Number(p.y) >= bounds.minY - margin && Number(p.y) <= bounds.maxY + margin;
    }).map(p => ({
      objectId: Number(p.objectId),
      x: Number(p.x), y: Number(p.y),
      scaleX: Math.max(0.15, Math.min(2.5, Number(p.scaleX))),
      scaleY: Math.max(0.15, Math.min(2.5, Number(p.scaleY))),
      rotation: Math.max(-360, Math.min(360, Number(p.rotation))),
      color: Array.isArray(p.color) && p.color.length === 3
        ? p.color.map(v => Math.max(0, Math.min(255, Math.round(Number(v) || 0))))
        : [157, 82, 245]
    }));
    return json({ placements, model: MODEL, count: placements.length });
  }
};
