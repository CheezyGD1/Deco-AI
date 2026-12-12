# DECO AI

An offline Geometry Dash decoration tutor for Geode.

## What it does

Enter a decoration idea, choose Beginner, Intermediate, or Advanced, and generate a guide containing:
- Suggested objects and decoration types
- A coordinated color palette
- Background, glow, structure, and detail layers
- Step-by-step building suggestions

The generator uses built-in keyword and theme rules. It does **not** use a remote AI model, require an API key, or automatically edit/place objects in your level. You build the suggested design manually in the Geometry Dash editor.

## Compatibility

- Geometry Dash: 2.2091
- Geode metadata: 6.0.0
- Build targets configured: iOS, Android 32-bit, Android 64-bit

A successful CI build does not by itself prove that the resulting package installs on every device. Use the matching mobile package and verify it in Geode.

## Build

This repository uses the official Geode build action. Open **Actions → Build DECO AI** and run the workflow, or push a commit to `main`.

The workflow builds iOS, Android 32-bit, and Android 64-bit separately, then combines the platform outputs into the `DECO-AI-Mobile` artifact.

## Install

1. Download the combined artifact from a successful GitHub Actions run.
2. Extract the ZIP archive.
3. Install the `.geode` package in Geode on a supported Geometry Dash installation.
4. Restart Geometry Dash if Geode requests it.

If Geode reports that no binary exists for the current platform, do not rename the file or install a different platform build. Check that the combined archive actually contains the matching platform binary.

## Project layout

- `src/main.cpp` — menu button, popup UI, offline guide generation
- `mod.json` — Geode mod metadata
- `about.md` — mod description
- `.github/workflows/multi-platform.yml` — mobile build and packaging workflow
- `CMakeLists.txt` — CMake / Geode SDK configuration

## License

See the repository's license file if one is added. No license is currently included.
