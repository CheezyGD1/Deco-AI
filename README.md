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


## Picture-based style references

The in-game **TEMPLATE** selector now offers four hand-arranged layouts inspired by real Geometry Dash editor/deco references. These reference pictures are hosted by their original publishers and are linked here for visual guidance; they are not copied into the mod or redistributed as game assets.

### Amethyst
![Geometry Dash amethyst-style editor reference](https://fiverr-res.cloudinary.com/images/t_main1%2Cq_auto%2Cf_auto%2Cq_auto%2Cf_auto/gigs/497409187/original/242ce99f5b9fc8efdde75dab5f3fdb23349fd081/decorate-your-geometry-dash-level-build-gp-for-you.png)

Source: [Fiverr reference image](https://www.fiverr.com/tesdi_gd/decorate-your-geometry-dash-level-build-gp-for-you)

### Purple glow / tech
![Geometry Dash purple glow editor reference](https://fiverr-res.cloudinary.com/images/t_main1%2Cq_auto%2Cf_auto%2Cq_auto%2Cf_auto/gigs/478880785/original/9c18f018478e7d9d79fa5f005dfc383290fccfd1/do-geometry-dash-decoration-gd-deco-gameplay-texture-pack-thumbnail-level-layout.png)

Source: [Fiverr reference image](https://www.fiverr.com/miracle_kelvin/do-geometry-dash-decoration-gd-deco-gameplay-texture-pack-thumbnail-level-layout)

### Teal tech
![Geometry Dash teal editor reference](https://m.gjcdn.net/fireside-post-image/900/44248572-hv8cbrwi-v4.webp)

Source: [Game Jolt Geometry Dash community](https://gamejolt.com/realm/geometry-dash)

### Block template workflow
![Geometry Dash 2.2 block template editor](https://steamuserimages-a.akamaihd.net/ugc/2273819444667145469/A1A638726F9E79E446B054A8DE951C0DBFDE54DF/)

Source: [Steam Community guide to 2.2 block templates](https://steamcommunity.com/sharedfiles/filedetails/?id=3118408382)

The templates are built from vanilla Geometry Dash objects at runtime. The pictures are visual references only; AUTO DECO does not paste screenshots or external images into levels.
