# AUTO DECO

An online-AI-powered Geometry Dash editor decoration mod for Geode.

## In the editor

1. Select the objects/section to decorate.
2. Open the **AUTO DECO** tab in the Build tab row.
3. Choose a preferred style and density.
4. Press **GENERATE**. The mod sends the selected bounds to the configured AI backend.
5. The AI returns a bounded JSON plan. The mod validates object IDs, coordinates, scale, rotation, and palette before creating real vanilla Geometry Dash objects.
6. Press **UNDO** to remove the most recently generated batch.

The mod does not paste a rendered image into the level. It creates real game objects.

## Configure the online service

1. Deploy the container in `backend/` using the instructions in [backend/README.md](backend/README.md).
2. Set `OPENAI_API_KEY` and `DECO_API_TOKEN` as secret environment variables on the host. The model API key never goes in the mod. Set the matching revocable `DECO_API_TOKEN` in the Geode mod settings.
3. Confirm `GET /health` reports `ok: true` and `ai_configured: true`.
4. In Geode's AUTO DECO mod settings, set **AI backend URL** to the service's HTTPS base URL (no trailing slash required).
5. Set **Decoration direction** to describe the theme you want.

The repository does not include a deployed service or API credentials. Hosting and model API usage may incur charges. Until a real HTTPS URL is configured, GENERATE will display a setup notification rather than silently using the old procedural generator.

## Backend

See [backend/README.md](backend/README.md). The FastAPI service validates input, limits output size and placement bounds, restricts object IDs, and keeps the model key server-side.

## Compatibility

- Geometry Dash: 2.2091
- Geode: 6.1.0
- Build targets: iOS, Android 32-bit, Android 64-bit

## Build and verification

Pushes to `main` trigger the mobile build workflow. The workflow also runs backend tests. A successful CI build proves compilation/package creation only; it does not prove in-game placement, visuals, or undo. Test on the target device before treating a build as release-ready.
