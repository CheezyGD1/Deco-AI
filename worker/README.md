# Deploying the Deco-AI Worker

This is the model-backed planner called directly by the AUTO DECO Geode mod. It returns a structured plan that the mod validates and turns into real Geometry Dash editor objects.

## Shared Cloudflare Worker

The project is configured to use:

```
https://cheezyt-deco-ai.reynardabeyie98.workers.dev
```

The Geode mod sends `POST /` with an `X-DecoAI-Key` header. The Worker checks the secret `DECOAI_ACCESS_KEY`, invokes Workers AI, and returns real object placements in the format expected by `src/main.cpp`.

## Deploy your own copy

From this directory:

```sh
npx wrangler login
npx wrangler secret put DECOAI_ACCESS_KEY
npx wrangler deploy
```

Enter a long random value when prompted, then enter the same value in the Geode setting **Worker Access Key**. Do not use your Cloudflare account API token as this value.

The `wrangler.toml` declares the Workers AI binding named `AI`. If deploying through the Cloudflare dashboard, add that binding and the `DECOAI_ACCESS_KEY` secret.

## Model and free usage

The Worker uses `@cf/zai-org/glm-4.7-flash` through Cloudflare Workers AI. Availability, pricing, and free allocations can change; check your Cloudflare dashboard for the current account quota.

## Request and response

The mod sends selected-area bounds, up to 180 selected object positions, and style/template/density preferences. The Worker returns a `placements` array containing vanilla Geometry Dash object IDs, positions, scales, rotations, and RGB colors.

The Worker never receives or stores your Cloudflare account API token. The access key is a separate secret used only to protect your planner endpoint.
