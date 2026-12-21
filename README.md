# AUTO DECO

AUTO DECO is an AI-powered Geometry Dash 2.2091 / Geode 6.1.0 decorator.

## How the AI pipeline works

1. The mod reads the selected section's bounds and object positions.
2. It sends that context, the chosen style, visual direction, and density to your configured Deco-AI Worker.
3. Cloudflare Workers AI runs `@cf/zai-org/glm-4.7-flash` and proposes a structured decoration plan.
4. The Worker validates the plan and returns object IDs, positions, scales, rotations, and RGB colors.
5. The C++ mod validates the plan again and creates actual vanilla Geometry Dash objects.
6. UNDO removes the last generated batch.

This is a genuine model-backed planner, not the old hard-coded layout generator. If the Worker is missing or the model request fails, generation stops; there is no fake procedural fallback.

## Free setup

Cloudflare Workers AI currently includes a free allocation of 10,000 Neurons per day. Quotas and model availability can change. Cloudflare currently lists `@cf/zai-org/glm-4.7-flash` among models available on Workers Free.

1. Deploy the Worker from the `worker/` folder with an AI binding named `AI`.
2. Set a Worker secret named `DECOAI_ACCESS_KEY` to a strong value you choose.
3. Deploy the Worker.
4. Open Geode's AUTO DECO settings in Geometry Dash.
5. Set **AI Worker URL** to your deployed Worker URL.
6. Set **Worker Access Key** to the same value as the Worker secret.
7. Select a section in the editor and press GENERATE.

The Cloudflare account credential is not embedded in the mod. The Worker access key is a separate shared secret used only to restrict requests to your Worker. Do not publish it. Never paste your Cloudflare account API token into the mod.

## Validation and limitations

- Only the allowlisted vanilla object IDs are accepted.
- The Worker and the mod both validate coordinates and placement fields.
- A generated batch is capped at 240 objects.
- Selected object positions are sent to your configured Worker for inference.
- The mod creates real GD objects; it does not paste screenshots into levels.
- The AI can still make imperfect design decisions. Review the result and use UNDO if needed; a model-generated layout is not automatically rate-worthy.

## Build and test

Pushes to `main` trigger the Geode multi-platform build workflow. A successful compile does not prove in-game visuals or editor behavior; test on Geometry Dash iOS 2.2091 before treating a build as release-ready.
