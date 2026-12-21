# DECO AI

AUTO DECO is an AI-powered Geometry Dash 2.2091 / Geode 6.1.0 decorator.

## How the AI pipeline works

1. The mod reads the selected section's bounds and selected object positions.
2. Choose one of eight visual templates and one of three specialist AI roles (Architect, Artist, Detailer), plus style and density.
3. The mod sends that context to the configured Deco-AI Worker.
4. Cloudflare Workers AI runs the configured model with role- and template-specific instructions.
5. The Worker validates the plan against the vanilla Geometry Dash object allowlist, selected region, and minimum spacing rules to reject clustered placements.
6. The C++ mod validates the response again and creates actual vanilla Geometry Dash editor objects.
7. UNDO removes the last generated batch.

This is a model-backed planner, not a hard-coded random layout generator. If the Worker or model request fails, generation stops rather than pretending a procedural fallback is AI.

## Connect to the shared Worker

The project is preconfigured with the shared CheezyT Worker URL:

```
https://cheezyt-deco-ai.reynardabeyie98.workers.dev
```

1. Install the DECO AI mod.
2. Open Geode's DECO AI settings in Geometry Dash.
3. The **AI Worker URL** is prefilled. Keep that URL.
4. Enter the private **Worker Access Key** supplied by the project owner.
5. Select a section in the editor and press GENERATE.

The Worker access key is separate from a Cloudflare account API token. Never paste your Cloudflare account token into the mod or publish the Worker access key.

## Deploy your own Worker

Use the `worker/` folder and Wrangler:

```sh
npx wrangler login
npx wrangler secret put DECOAI_ACCESS_KEY
npx wrangler deploy
```

Then set the resulting Worker URL and the same secret in the Geode settings.

## Validation and limitations

- Only allowlisted vanilla Geometry Dash object IDs are accepted.
- The Worker and the mod both validate coordinates and placement fields.
- A generated batch is capped at 240 objects.
- Template presets: Amethyst, Tech Grid, Teal Core, Classic, Inferno, Arctic, Organic, and Monochrome.
- Specialist AI roles: Architect (overall layout), Artist (theme and motifs), and Detailer (finishing accents). These are prompt roles using the configured Workers AI model, not three separate model providers.
- The Worker applies a minimum-distance filter to reduce tight clusters; this cannot guarantee perfect composition.
- Selected object positions are sent to the configured Worker for inference.
- The mod creates real GD objects; it does not paste screenshots into levels.
- The AI can still make imperfect design decisions. Review the result and use UNDO if needed; a model-generated layout is not automatically rate-worthy.

## Build and test

Pushes to `main` trigger the Geode multi-platform build workflow. A successful compile does not prove in-game visuals or editor behavior; test on Geometry Dash iOS 2.2091 before treating a build as release-ready.
