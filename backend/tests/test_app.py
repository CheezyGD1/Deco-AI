import json
from types import SimpleNamespace

from fastapi.testclient import TestClient

import app as backend


client = TestClient(backend.app)


def payload():
    return {
        "bounds": {"min_x": 0, "max_x": 500, "min_y": 0, "max_y": 300},
        "selected_count": 10,
        "style": "auto",
        "density": "medium",
        "prompt": "Purple futuristic structures",
    }


def test_health_does_not_expose_credentials(monkeypatch):
    monkeypatch.setattr(backend, "client", None)
    response = client.get("/health")
    assert response.status_code == 200
    assert response.json() == {
        "ok": True,
        "service": "deco-ai",
        "ai_configured": False,
    }


def test_generation_requires_server_side_key(monkeypatch):
    monkeypatch.setattr(backend, "client", None)
    monkeypatch.setattr(backend, "ACCESS_TOKEN", "test-token")
    response = client.post("/v1/decorate", json=payload(), headers={"Authorization": "Bearer test-token"})
    assert response.status_code == 503


def test_invalid_bounds_are_rejected(monkeypatch):
    monkeypatch.setattr(backend, "client", None)
    monkeypatch.setattr(backend, "ACCESS_TOKEN", "test-token")
    body = payload()
    body["bounds"] = {"min_x": 20, "max_x": 10, "min_y": 0, "max_y": 5}
    response = client.post("/v1/decorate", json=body, headers={"Authorization": "Bearer test-token"})
    assert response.status_code == 422


def test_zero_height_selection_is_supported(monkeypatch):
    monkeypatch.setattr(backend, "client", None)
    monkeypatch.setattr(backend, "ACCESS_TOKEN", "test-token")
    body = payload()
    body["bounds"] = {"min_x": 0, "max_x": 100, "min_y": 20, "max_y": 20}
    # The request gets past bounds validation and fails only because no model key is configured.
    response = client.post("/v1/decorate", json=body, headers={"Authorization": "Bearer test-token"})
    assert response.status_code == 503


def test_generation_filters_unsupported_object_ids(monkeypatch):
    generated = {
        "style": "neon",
        "palette": [[10, 20, 30], [40, 50, 60], [70, 80, 90], [100, 110, 120]],
        "placements": [
            {"x": 0, "y": 0, "object_id": 1, "scale_x": 1, "scale_y": 1, "rotation": 0, "color": 0},
            {"x": 0, "y": 0, "object_id": 999999, "scale_x": 1, "scale_y": 1, "rotation": 0, "color": 0},
        ],
    }

    class FakeCompletions:
        async def create(self, **kwargs):
            return SimpleNamespace(
                choices=[SimpleNamespace(message=SimpleNamespace(content=json.dumps(generated)))]
            )

    fake_client = SimpleNamespace(chat=SimpleNamespace(completions=FakeCompletions()))
    monkeypatch.setattr(backend, "client", fake_client)
    monkeypatch.setattr(backend, "ACCESS_TOKEN", "test-token")
    backend._requests.clear()

    response = client.post("/v1/decorate", json=payload(), headers={"Authorization": "Bearer test-token"})
    assert response.status_code == 200
    data = response.json()
    assert len(data["placements"]) == 1
    assert data["placements"][0]["object_id"] == 1


def test_requests_without_access_token_are_rejected(monkeypatch):
    monkeypatch.setattr(backend, "ACCESS_TOKEN", "server-token")
    response = client.post("/v1/decorate", json=payload())
    assert response.status_code == 401
