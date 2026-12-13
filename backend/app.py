import os
import secrets
import time
from collections import defaultdict, deque
from typing import Literal

from fastapi import FastAPI, HTTPException, Request
from openai import AsyncOpenAI
from pydantic import BaseModel, Field, conint, confloat

app = FastAPI(title="DECO AI Backend", version="0.1.0")

# API credentials are read only from the server environment. Never put them in the mod.
client = AsyncOpenAI(api_key=os.environ.get("OPENAI_API_KEY")) if os.environ.get("OPENAI_API_KEY") else None
MODEL = os.environ.get("DECO_AI_MODEL", "gpt-4.1-mini")
ACCESS_TOKEN = os.environ.get("DECO_API_TOKEN", "")
MAX_REQUESTS_PER_MINUTE = int(os.environ.get("MAX_REQUESTS_PER_MINUTE", "12"))
_requests: dict[str, deque[float]] = defaultdict(deque)

# These are the vanilla object IDs already used by the mod. The server cannot
# instruct the client to create arbitrary/custom objects.
ALLOWED_OBJECT_IDS = {1, 939, 1020, 1021, 1764, 1765, 1766, 1767}


class Bounds(BaseModel):
    min_x: confloat(ge=-100000, le=100000)
    max_x: confloat(ge=-100000, le=100000)
    min_y: confloat(ge=-100000, le=100000)
    max_y: confloat(ge=-100000, le=100000)


class DecorateRequest(BaseModel):
    bounds: Bounds
    selected_count: conint(ge=1, le=5000)
    style: Literal["neon", "nature", "lava", "cosmic", "ice", "auto"] = "auto"
    density: Literal["low", "medium", "high"] = "medium"
    prompt: str = Field(default="Create polished, cohesive Geometry Dash decoration.", max_length=500)


class Placement(BaseModel):
    # Coordinates are offsets from the selected section's center.
    x: confloat(ge=-10000, le=10000)
    y: confloat(ge=-10000, le=10000)
    object_id: int
    scale_x: confloat(ge=0.1, le=5)
    scale_y: confloat(ge=0.1, le=5)
    rotation: confloat(ge=-360, le=360)
    color: conint(ge=0, le=3)


class DecorateResponse(BaseModel):
    style: str
    palette: list[list[conint(ge=0, le=255)]]
    placements: list[Placement]


@app.get("/health")
def health():
    return {"ok": True, "service": "deco-ai", "ai_configured": client is not None}


@app.post("/v1/decorate", response_model=DecorateResponse)
async def decorate(payload: DecorateRequest, request: Request):
    if not ACCESS_TOKEN:
        raise HTTPException(status_code=503, detail="Service access is not configured on the server.")
    authorization = request.headers.get("authorization", "")
    supplied_token = authorization.removeprefix("Bearer ").strip()
    if not supplied_token or not secrets.compare_digest(supplied_token, ACCESS_TOKEN):
        raise HTTPException(status_code=401, detail="Unauthorized.")
    now = time.monotonic()
    key = request.client.host if request.client else "unknown"
    window = _requests[key]
    while window and now - window[0] > 60:
        window.popleft()
    if len(window) >= MAX_REQUESTS_PER_MINUTE:
        raise HTTPException(status_code=429, detail="Rate limit reached. Please wait a minute.")
    window.append(now)

    b = payload.bounds
    if b.max_x < b.min_x or b.max_y < b.min_y:
        raise HTTPException(status_code=422, detail="The selected section must have a non-zero width and height.")

    if client is None:
        raise HTTPException(status_code=503, detail="AI service is not configured on the server.")


    width, height = max(1.0, b.max_x - b.min_x), max(1.0, b.max_y - b.min_y)
    center_x, center_y = (b.min_x + b.max_x) / 2, (b.min_y + b.max_y) / 2
    max_items = {"low": 80, "medium": 150, "high": 240}[payload.density]
    # Keep the model output bounded, even if the prompt asks for more.
    max_items = min(max_items, 240)

    instructions = f"""
You are a professional Geometry Dash level decorator. Design a cohesive, rate-worthy
visual decoration plan for a selected level section. Favor intentional composition,
clear focal hierarchy, balanced negative space, layered framing, consistent motifs,
and a restrained palette. Avoid clutter and random scatter. Do not obstruct gameplay
or alter the selected gameplay objects.

Return JSON only with this exact shape:
{{
  "style": "short style name",
  "palette": [[r,g,b],[r,g,b],[r,g,b],[r,g,b]],
  "placements": [
    {{"x":0,"y":0,"object_id":1,"scale_x":1,"scale_y":1,"rotation":0,"color":0}}
  ]
}}
Coordinates x/y are offsets from the selection center, in Geometry Dash editor units.
Use only these vanilla object IDs: {sorted(ALLOWED_OBJECT_IDS)}.
Use only color indices 0,1,2,3. Palette must contain exactly four RGB colors.
Every placement must be inside the selection bounds plus a margin of 80 units.
Do not return more than {max_items} placements.
Selection size: width={width:.1f}, height={height:.1f}.
Density: {payload.density}. Preferred style: {payload.style}.
User design direction: {payload.prompt}
"""

    try:
        result = await client.chat.completions.create(
            model=MODEL,
            messages=[
                {"role": "system", "content": "You create valid, safe, structured Geometry Dash decoration plans. Follow the schema exactly."},
                {"role": "user", "content": instructions},
            ],
            response_format={"type": "json_object"},
            temperature=0.8,
        )
        import json
        data = json.loads(result.choices[0].message.content or "{}")
        placements = data.get("placements", [])
        if not isinstance(placements, list) or len(placements) > max_items:
            raise ValueError("Invalid placement count")

        clean = []
        margin_x, margin_y = width / 2 + 80, height / 2 + 80
        for item in placements:
            p = Placement.model_validate(item)
            if p.object_id not in ALLOWED_OBJECT_IDS:
                continue
            if abs(p.x) > margin_x or abs(p.y) > margin_y:
                continue
            clean.append(p)

        palette = data.get("palette", [])
        if len(palette) != 4 or any(not isinstance(c, list) or len(c) != 3 for c in palette):
            raise ValueError("Invalid palette")
        palette = [[max(0, min(255, int(v))) for v in c] for c in palette]
        style = str(data.get("style", payload.style))[:32]
        return DecorateResponse(style=style, palette=palette, placements=clean)
    except HTTPException:
        raise
    except Exception:
        # Do not expose provider errors, prompts, or credentials to clients.
        raise HTTPException(status_code=502, detail="The decoration AI could not create a valid plan. Please try again.")
