# AUTO DECO

AUTO DECO v1.3.0 is an **offline procedural decorator** for Geometry Dash 2.2091 and Geode 6.1.0.

## Use it

1. Open a level in the Geometry Dash editor.
2. Select the section you want to decorate.
3. Open the **AUTO DECO** tab in the Build tab row.
4. Tap **STYLE** to cycle through Auto, Neon, Nature, Lava, Cosmic, and Ice.
5. Tap **DENSITY** to choose Low, Medium, or High.
6. Tap **GENERATE**. Decorations are created locally as real vanilla Geometry Dash objects.
7. Tap **UNDO** to remove the most recently generated batch.

## Offline by design

- No AI API, API key, account, token, backend, hosting, or internet connection.
- No network requests or remote services.
- Procedural layouts, palettes, and placement are generated on-device.
- Generated decorations are actual in-game objects, not a screenshot or pasted image.
- The generator is deterministic for the same selected area and selection size, so pressing Generate again on the same selection produces a consistent arrangement.

The generator now builds a restrained composition instead of scattering decorations across the selection: an aligned outer frame, a few structural ribs, one focal cluster, and a sparse grid of supporting accents. Low, Medium, and High change the grid spacing and frame rhythm; they do not multiply random objects. The layout is deterministic for the same selection. It is still procedural rather than AI and cannot guarantee a rated or rate-worthy result.

## Compatibility

- Geometry Dash: 2.2091
- Geode: 6.1.0
- Build targets: iOS, Android 32-bit, Android 64-bit

## Build and verification

Pushes to `main` trigger the multi-platform Geode build workflow. CI verifies that the mod compiles and packages for supported targets. A successful CI build does not prove in-game visuals or editor behavior; test on the target device before treating a build as release-ready.
