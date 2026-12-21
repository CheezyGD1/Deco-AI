# Deploying the Deco-AI Worker

This Worker is the actual model-backed decoration planner used by the Geode mod.

## Deploy with Wrangler

From this directory:

```sh
npx wrangler secret put DECOAI_ACCESS_KEY
npx wrangler deploy
```

When prompted for `DECOAI_ACCESS_KEY`, enter a long random value. Use that exact value in the mod's **Worker Access Key** setting. Do not use your Cloudflare account API token as this value.

The `wrangler.toml` file declares the Workers AI binding as `AI`. If you deploy through the Cloudflare dashboard instead, make sure the Worker has a Workers AI binding named `AI` and add the secret `DECOAI_ACCESS_KEY`.

After deployment, copy the Worker URL into the AUTO DECO Geode setting **AI Worker URL**.

## Model and free usage

The Worker calls `@cf/zai-org/glm-4.7-flash`. Cloudflare's free Workers AI allocation is currently 10,000 Neurons per day; availability and quotas can change. Requests stop working if the account reaches its free allocation until the quota resets.

## Request contract

The mod sends selected-area bounds, up to 180 selected object positions, and style/template/density preferences. The Worker returns a validated `placements` array. It never receives or stores the user's Cloudflare account token.
