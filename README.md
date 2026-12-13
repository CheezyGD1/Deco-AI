# DECO AI

An offline Geometry Dash auto-decoration tool for Geode.

## What it does

Select a group of objects in the Geometry Dash editor, open the **DECO AI** editor tab, choose a visual style and density, then press **AUTO DECO**.

The generator adds real Geometry Dash objects to the level:
- Five visual styles: Neon, Nature, Lava, Cosmic, and Ice
- Low, Medium, and High decoration density
- A frame around the selected section plus themed details inside and around it
- Vanilla decorative objects such as tiny shapes, rotating shines, and flowers
- Direct palette colors applied to generated objects
- **UNDO DECO** removes the most recently generated batch
- Generating again replaces the previous DECO AI batch without deleting the user's original objects

The current in-game generator is still procedural. An online AI backend scaffold is now included under `backend/`; it accepts selected-section geometry and returns a validated decoration plan. The editor-side network integration and live backend deployment are not complete yet.

## Compatibility

- Geometry Dash: 2.2091
- Geode: 6.1.0
- Build targets: iOS, Android 32-bit, Android 64-bit

A successful CI build does not prove that the mod works correctly in-game on every device. Test editor placement, colors, and undo in Geometry Dash before treating a build as release-ready.

## Online AI backend

See [`backend/README.md`](backend/README.md) for local setup and deployment. The backend keeps the model API key server-side. Hosting and model API usage may incur charges. Do not treat online AI as available in-game until the mod is connected to a deployed HTTPS endpoint and tested.

## Build

Open **Actions → Build DECO AI** and run the workflow, or push a commit to `main`.

The workflow builds iOS, Android 32-bit, and Android 64-bit, then combines the outputs into the `DECO-AI-Mobile` artifact.

## Install

1. Download the combined artifact from a successful GitHub Actions run.
2. Extract the ZIP archive.
3. Install the matching platform `.geode` package in Geode.
4. Restart Geometry Dash if Geode requests it.

If Geode reports that no binary exists for the current platform, check that the archive contains the matching platform build. Do not rename a package from another platform.

## Project layout

- `src/main.cpp` — editor tab, selection bounds, procedural decoration, and undo
- `mod.json` — Geode mod metadata
- `about.md` — mod description
- `.github/workflows/multi-platform.yml` — mobile build and packaging workflow
- `CMakeLists.txt` — CMake / Geode SDK configuration
