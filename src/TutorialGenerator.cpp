#include "TutorialGenerator.hpp"

namespace DecoAI {

Tutorial generateTutorial(
    const std::string& prompt,
    Difficulty difficulty
) {
    Tutorial tutorial;

    tutorial.title = "Decoration: " + prompt;

    tutorial.objects = {
        "Glow objects",
        "Basic blocks",
        "Outline objects",
        "Pulse triggers"
    };

    tutorial.colors = {
        "#211044",
        "#7029B8",
        "#B56CFF",
        "#FFFFFF"
    };

    if (difficulty == Difficulty::Beginner) {
        tutorial.steps = {
            "Build the main block structure.",
            "Add a dark outline around the blocks.",
            "Place glow objects behind the structure.",
            "Apply the purple color palette.",
            "Add small details to finish the design."
        };
    }
    else if (difficulty == Difficulty::Intermediate) {
        tutorial.steps = {
            "Create the main structure using multiple block layers.",
            "Add outlines and inner detailing.",
            "Place glow objects behind the main structure.",
            "Use purple gradients for depth.",
            "Add pulse triggers for subtle animation.",
            "Balance the lighting and contrast."
        };
    }
    else {
        tutorial.steps = {
            "Create a detailed multi-layer structure.",
            "Build depth using foreground and background layers.",
            "Add custom outlines and intricate detailing.",
            "Create layered glow effects.",
            "Use gradients and controlled color transitions.",
            "Add animated pulse effects.",
            "Polish the composition with small decorative details."
        };
    }

    return tutorial;
}

}
