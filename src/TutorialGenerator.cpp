
#include "TutorialGenerator.hpp"

namespace DecoAI {

Tutorial generateTutorial(
    const std::string& prompt,
    Difficulty difficulty
) {
    Tutorial t;

    std::string p = prompt;
    for (char& c : p) {
        c = static_cast<char>(
            std::tolower(static_cast<unsigned char>(c))
        );
    }

    bool purple = p.find("purple") != std::string::npos;
    bool glow = p.find("glow") != std::string::npos;
    bool tech = p.find("tech") != std::string::npos ||
                p.find("cyber") != std::string::npos;
    bool nature = p.find("nature") != std::string::npos ||
                  p.find("forest") != std::string::npos;
    bool fire = p.find("fire") != std::string::npos ||
                p.find("lava") != std::string::npos;

    t.title = "Decoration: " + prompt;

    if (tech) {
        t.objects = {
            "Geometric blocks",
            "Thin outline objects",
            "Glow decorations",
            "Small mechanical details"
        };

        t.colors = {
            "#100D20 - dark background",
            "#5725A8 - main purple",
            "#A45CFF - bright highlights",
            "#E5D5FF - light details"
        };

        t.layers = {
            "Background: dark geometric shapes",
            "Glow: soft light behind structures",
            "Structure: layered tech blocks",
            "Details: thin lines and small panels"
        };
    }
    else if (nature) {
        t.objects = {
            "Natural block shapes",
            "Leaf-like decorations",
            "Rock details",
            "Soft glow objects"
        };

        t.colors = {
            "#10251C - deep green",
            "#286B45 - forest green",
            "#79B77B - light green",
            "#D2E8B5 - highlights"
        };

        t.layers = {
            "Background: distant forest silhouettes",
            "Middle: trees and large shapes",
            "Foreground: rocks and plants",
            "Details: leaves and lighting"
        };
    }
    else if (fire) {
        t.objects = {
            "Rock-like blocks",
            "Flame decorations",
            "Glow objects",
            "Small sparks"
        };

        t.colors = {
            "#240D0B - dark red",
            "#9C2515 - deep orange",
            "#FF6A20 - bright orange",
            "#FFD36A - hot highlights"
        };

        t.layers = {
            "Background: dark red atmosphere",
            "Glow: orange light behind structures",
            "Structure: dark rocky blocks",
            "Details: flames and sparks"
        };
    }
    else {
        t.objects = {
            "Basic blocks",
            "Outline objects",
            "Glow objects",
            "Small decorative details"
        };

        t.colors = purple
            ? std::vector<std::string>{
                "#160D29 - dark purple",
                "#51258A - main purple",
                "#A45CFF - bright purple",
                "#E8D7FF - highlights"
            }
            : std::vector<std::string>{
                "#171727 - dark base",
                "#394A75 - secondary",
                "#779BCE - highlights",
                "#FFFFFF - details"
            };

        t.layers = {
            "Background: dark shapes behind the design",
            "Glow: lighting behind the main structure",
            "Structure: main blocks and outlines",
            "Details: small decorations and highlights"
        };
    }

    if (difficulty == Difficulty::Beginner) {
        t.steps = {
            "Create a simple outline for your main structure.",
            "Fill the structure with basic blocks.",
            "Place a few background decorations.",
            "Add glow behind the main structure.",
            "Finish with small details using your palette."
        };
    }
    else if (difficulty == Difficulty::Intermediate) {
        t.steps = {
            "Build the background using several depth layers.",
            "Create the main structure with varied block shapes.",
            "Add outlines and inner details.",
            "Place glow objects behind important sections.",
            "Apply your color palette consistently.",
            "Add smaller decorations to fill empty spaces."
        };
    }
    else {
        t.steps = {
            "Plan the composition with foreground and background depth.",
            "Construct the main structure using multiple block layers.",
            "Add custom outlines and detailed interior patterns.",
            "Create controlled glow around important shapes.",
            "Use contrasting colors to establish visual hierarchy.",
            "Add secondary structures and decorative elements.",
            "Polish the design with small details and lighting."
        };
    }

    if (glow) {
        t.steps.push_back(
            "Emphasize the glow effect around the main structure."
        );
    }

    return t;
}

}
