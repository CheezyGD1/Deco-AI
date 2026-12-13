# DECO AI online backend

This service receives selected-section geometry and returns a bounded JSON decoration plan. The Geode mod is responsible for converting that plan into actual Geometry Dash objects.

## Requirements

- Python 3.12+
- An OpenAI API key with API access
- A hosting service that can run the included Dockerfile (for example, a container app service)

## Run locally

```sh
cd backend
python -m venv .venv
# Activate the virtual environment, then:
pip install -r requirements.txt
export OPENAI_API_KEY="your-key"
export DECO_API_TOKEN="a-long-random-client-token"
uvicorn app:app --host 127.0.0.1 --port 8080
```

Check `GET /health`. For `POST /v1/decorate`, send the configured access token in an `Authorization: Bearer <token>` header and use the JSON shape below:

```json
{
  "bounds": {"min_x": 0, "max_x": 500, "min_y": 0, "max_y": 300},
  "selected_count": 12,
  "style": "auto",
  "density": "medium",
  "prompt": "Dark purple futuristic city, layered structures, clean glow accents"
}
```

## Deploy

1. Create a new web service/container app from this repository.
2. Set its Dockerfile path to `backend/Dockerfile` (or set the service root directory to `backend`).
3. Add `OPENAI_API_KEY` and `DECO_API_TOKEN` as secret environment variables in the hosting dashboard. Generate a long random value for `DECO_API_TOKEN`; it is the revocable client access token, not the model API key.
4. Optionally set `DECO_AI_MODEL` and `MAX_REQUESTS_PER_MINUTE`.
5. Deploy and confirm that `/health` returns `ok: true` and `ai_configured: true`.
6. Configure the deployed HTTPS endpoint in the Geode mod before enabling online decoration.

Do not put the API key in the repository, the Geode mod, a client-side config file, or a public issue. The included `.env.example` contains placeholders only.

## API

- `GET /health`: service status (does not expose secrets).
- `POST /v1/decorate`: accepts section bounds, selection count, style, density, and a short design prompt.

The backend limits request size, request frequency per client IP, generated placement count, coordinate range, scale, rotation, palette shape, and object IDs. The allowed object IDs are intentionally restricted to the vanilla IDs currently used by the mod. Review those IDs against the target Geometry Dash version before production use.

## Important

The backend is source code, not a live hosted service. A successful backend response also does not prove that the resulting placements look good in-game. Test the endpoint and the iOS mod together before release. Hosting and model API usage may incur charges.
