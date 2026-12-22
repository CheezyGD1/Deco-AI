const MODEL = "@cf/zai-org/glm-4.7-flash";
const ALLOWED_IDS = new Set([1, 939, 1020, 1021, 1764, 1765, 1766, 1767]);
const MAX_PLACEMENTS = 240;
const MAX_BODY_BYTES = 160_000;

function json(data, status = 200) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" }
  });
}

function safeEqual(a, b) {
  if (typeof a !== "string" || typeof b !== "string" || a.length !== b.length) return false;
  let mismatch = 0;
  for (let i = 0; i < a.length; i++) mismatch |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return mismatch === 0;
}

function parseModelJson(raw) {
  let text = String(raw || "").trim();
  text = text.replace(/^```(?:json)?\s*/i, "").replace(/\s*```$/, "");
  const first = text.indexOf("{");
  const last = text.lastIndexOf("}");
  if (first < 0 || last <= first) throw new Error("Model did not return a JSON object");
  return JSON.parse(text.slice(first, last + 1));
}

function clamp(value, min, max, fallback) {
  const number = Number(value);
  return Number.isFinite(number) ? Math.max(min, Math.min(max, number)) : fallback;
}

async function runEditorPlanner(input, env) {
  const b = input.bounds || {};
  const bounds = {
    minX: Number(b.minX), maxX: Number(b.maxX),
    minY: Number(b.minY), maxY: Number(b.maxY)
  };
  if (!Object.values(bounds).every(Number.isFinite) ||
      bounds.maxX - bounds.minX < 1 || bounds.maxY - bounds.minY < 1) {
    return json({ error: "Invalid selected-area bounds." }, 400);
  }

  const selectedObjects = Array.isArray(input.selectedObjects) ? input.selectedObjects.slice(0, 180) : [];
  const density = String(input.density || "MED").slice(0, 12);
  const style = String(input.style || "AUTO").slice(0, 24);
  const template = String(input.template || "AMETHYST").slice(0, 32);
  const agent = String(input.agent || "ARCHITECT").toUpperCase().slice(0, 16);
  const agentBrief = ({
    ARCHITECT: "Act as the ARCHITECT: design the macro layout first, with clear framing, focal hierarchy, symmetry or intentional asymmetry, and open gameplay lanes.",
    ARTIST: "Act as the ARTIST: create a cohesive visual theme, color rhythm, layered silhouettes, and memorable motifs without clutter.",
    DETAILER: "Act as the DETAILER: add restrained accents, small repeating motifs, edge highlights, and finishing details while preserving negative space."
  })[agent] || "Act as the ARCHITECT and prioritize a clear macro composition.";
  const templateBrief = ({
    AMETHYST: "Amethyst: deep violet base, purple crystal geometry, cyan highlights, elegant central focal motif.",
    TECH: "Tech Grid: precise panel lines, circuit-like framing, cool blue/cyan accents, modular repetition.",
    TEAL: "Teal Core: dark teal base, bright aqua structures, clean geometric rings and a strong central core.",
    CLASSIC: "Classic: readable traditional Geometry Dash block framing, balanced color blocking, restrained glow.",
    INFERNO: "Inferno: charcoal and ember palette, angular flame-like silhouettes, orange/red focal accents.",
    ARCTIC: "Arctic: icy blue and white palette, crystalline framing, crisp open spaces and cool highlights.",
    ORGANIC: "Organic: flowing natural silhouettes, leaf-like repetition, forest greens and warm natural accents.",
    MONOCHROME: "Monochrome: grayscale contrast, bold silhouettes, disciplined value hierarchy and sparse accent color."
  })[template] || "Use the requested style as a coherent visual reference.";
  const system = [
    "You are Deco-AI, an expert Geometry Dash 2.2 level decorator.",
    "Design a cohesive, intentional decoration composition for the selected level section.",
    agentBrief,
    templateBrief,
    "Use the supplied bounds and selected object positions as spatial context.",
    "Do not place objects randomly or spam repeated objects.",
    "Distribute objects across the full usable width and height; never pile most placements around one coordinate.",
    "Use distinct structural layers: broad framing, medium motifs, and sparse small accents. Vary spacing deliberately.",
    "Build visual hierarchy with coherent framing, block-design structures, balanced motifs, controlled negative space, repeated rhythm, and one clear focal point.",
    "Keep the gameplay path readable and avoid covering existing gameplay objects.",
    "Use ONLY these vanilla Geometry Dash object IDs: 1, 939, 1020, 1021, 1764, 1765, 1766, 1767. Never invent IDs.",
    "Keep placements within the supplied selected bounds plus at most 100 units.",
    "Use scaleX and scaleY from 0.2 to 1.8, rotation from -360 to 360, and RGB color values from 0 to 255.",
    "Return 20 to 100 placements when the selected area is large enough, fewer for small areas.",
    "Return ONLY JSON: { \"placements\": [{ \"objectId\": 939, \"x\": 100, \"y\": 100, \"scaleX\": 1, \"scaleY\": 1, \"rotation\": 0, \"color\": [150,80,240] }] }.",
    "No markdown or explanations."
  ].join(" ");
  const prompt = {
    bounds, selectedObjects, style, template, density, agent,
    maxPlacements: MAX_PLACEMENTS
  };

  const result = await env.AI.run(env.DECO_AI_MODEL || MODEL, {
    messages: [
      { role: "system", content: system },
      { role: "user", content: JSON.stringify(prompt) }
    ],
    max_tokens: 4096,
    temperature: 0.35,
    chat_template_kwargs: { enable_thinking: false },
    response_format: { type: "json_object" }
  });
  const raw = result?.response || result?.result?.response || result?.output || "";
  const plan = parseModelJson(raw);
  if (!Array.isArray(plan.placements)) throw new Error("AI response has no placements array");

  const margin = 100;
  const minSpacing = density === "LOW" ? 30 : density === "HIGH" ? 12 : 20;
  const accepted = [];
  const candidates = plan.placements.slice(0, MAX_PLACEMENTS).filter(p =>
    p && ALLOWED_IDS.has(Number(p.objectId)) &&
    [p.x, p.y, p.scaleX, p.scaleY, p.rotation].every(v => Number.isFinite(Number(v))) &&
    Number(p.x) >= bounds.minX - margin && Number(p.x) <= bounds.maxX + margin &&
    Number(p.y) >= bounds.minY - margin && Number(p.y) <= bounds.maxY + margin
  ).map(p => ({
    objectId: Number(p.objectId),
    x: Number(p.x), y: Number(p.y),
    scaleX: clamp(p.scaleX, 0.15, 2.5, 1),
    scaleY: clamp(p.scaleY, 0.15, 2.5, 1),
    rotation: clamp(p.rotation, -360, 360, 0),
    color: Array.isArray(p.color) && p.color.length === 3
      ? p.color.map(v => Math.round(clamp(v, 0, 255, 157)))
      : [157, 82, 245]
  }));
  for (const p of candidates) {
    const tooClose = accepted.some(q => {
      const dx = q.x - p.x, dy = q.y - p.y;
      return dx * dx + dy * dy < minSpacing * minSpacing;
    });
    if (!tooClose) accepted.push(p);
  }
  const placements = accepted;
  if (!placements.length) throw new Error("AI returned no valid Geometry Dash placements");
  return json({ placements, model: env.DECO_AI_MODEL || MODEL, agent, template, count: placements.length });
}

async function runBackendPlanner(input, env) {
  if (!Array.isArray(input.available_objects) || !input.available_objects.length ||
      !input.bounds || !Number.isInteger(input.max_new_objects)) {
    return json({ error: "Missing bounds, available object catalog, or object limit." }, 400);
  }
  const b = input.bounds;
  const allowed = new Set(input.available_objects.slice(0, 300).map(o => Number(o.object_id)));
  const system = [
    "You are Deco-AI, an expert Geometry Dash level decorator.",
    "Design a deliberate composition with hierarchy, repeated motifs, readable gameplay space and negative space.",
    "Use ONLY object_id values from the supplied editor object catalog. Never invent IDs.",
    "Respect bounds. Return JSON with theme, rationale, placements, warnings.",
    "Each placement uses object_id, x, y, rotation, scale, color (#RRGGBB), z_layer, group_ids.",
    "Return JSON only."
  ].join(" ");
  const result = await env.AI.run(env.DECO_AI_MODEL || MODEL, {
    messages: [
      { role: "system", content: system },
      { role: "user", content: JSON.stringify({
        level_description: String(input.level_description || "").slice(0, 4000),
        style: String(input.style || "modern glow").slice(0, 80),
        difficulty: String(input.difficulty || "medium").slice(0, 40),
        bounds: b, available_objects: input.available_objects.slice(0, 300),
        existing_objects: Array.isArray(input.existing_objects) ? input.existing_objects.slice(0, 500) : [],
        max_new_objects: Math.min(500, Math.max(1, input.max_new_objects))
      }) }
    ],
    max_tokens: 4096,
    temperature: 0.25,
    chat_template_kwargs: { enable_thinking: false },
    response_format: { type: "json_object" }
  });
  const raw = result?.response || result?.result?.response || result?.output || "";
  const plan = parseModelJson(raw);
  if (!Array.isArray(plan.placements)) throw new Error("AI response has no placements array");
  const placements = plan.placements.filter(p => {
    return p && allowed.has(Number(p.object_id)) &&
      Number.isFinite(Number(p.x)) && Number.isFinite(Number(p.y)) &&
      Number(p.x) >= b.min_x && Number(p.x) <= b.max_x &&
      Number(p.y) >= b.min_y && Number(p.y) <= b.max_y;
  }).slice(0, input.max_new_objects).map(p => ({
    object_id: Number(p.object_id),
    x: Number(p.x), y: Number(p.y),
    rotation: clamp(p.rotation, -360, 360, 0),
    scale: clamp(p.scale, 0.25, 4, 1),
    color: /^#[0-9a-fA-F]{6}$/.test(p.color || "") ? p.color : "#FFFFFF",
    z_layer: Number.isInteger(p.z_layer) ? Math.max(-10, Math.min(10, p.z_layer)) : 1,
    group_ids: Array.isArray(p.group_ids) ? p.group_ids.filter(Number.isInteger).slice(0, 10) : []
  }));
  if (!placements.length) throw new Error("AI returned no valid catalog placements");
  return json({
    ok: true,
    planner: "cloudflare-workers-ai",
    format: "cheezyt.deco-plan.v1",
    plan: {
      theme: String(plan.theme || input.style || "AI decoration").slice(0, 80),
      rationale: String(plan.rationale || "AI-generated layout").slice(0, 1000),
      placements,
      warnings: Array.isArray(plan.warnings) ? plan.warnings.map(String).slice(0, 20) : []
    }
  });
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (request.method === "GET" && url.pathname === "/health") {
      return json({
        ok: true, service: "deco-ai-planner",
        provider: "cloudflare-workers-ai",
        configured: Boolean(env.AI),
        model: env.DECO_AI_MODEL || MODEL
      });
    }
    if (request.method !== "POST" || !["/", "/v1/deco/plan"].includes(url.pathname)) {
      return json({ error: "Not found" }, 404);
    }

    const isBackend = url.pathname === "/v1/deco/plan";
    // The public game-mod route is keyless. Keep the server-to-server CheezyT
    // route protected by the private secret; never ship that secret in a mod.
    if (isBackend) {
      const expected = env.DECOAI_ACCESS_KEY;
      const supplied = (request.headers.get("authorization") || "").replace(/^Bearer\\s+/i, "");
      if (!expected || !safeEqual(supplied, expected)) return json({ error: "Unauthorized" }, 401);
    }
    if (!env.AI) return json({ error: "Workers AI binding is missing" }, 503);

    // Approximate per-IP guard for the public endpoint. Cloudflare's rate-limit
    // counters are regional and shared mobile IPs can share this allowance.
    if (!isBackend && env.PUBLIC_LIMITER) {
      const ip = request.headers.get("cf-connecting-ip") || "unknown";
      const { success } = await env.PUBLIC_LIMITER.limit({ key: ip });
      if (!success) return json({ error: "Rate limit reached. Please wait a minute and try again." }, 429);
    }

    const length = Number(request.headers.get("content-length") || 0);
    if (length > MAX_BODY_BYTES) return json({ error: "Request too large" }, 413);
    let input;
    try {
      const raw = await request.text();
      if (raw.length > MAX_BODY_BYTES) return json({ error: "Request too large" }, 413);
      input = JSON.parse(raw);
    } catch {
      return json({ error: "Request body must be valid JSON." }, 400);
    }

    try {
      return isBackend ? await runBackendPlanner(input, env) : await runEditorPlanner(input, env);
    } catch (error) {
      return json({
        error: "AI planning failed.",
        detail: String(error?.message || error).slice(0, 240)
      }, 502);
    }
  }
};
