#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace DecoAI {
    inline constexpr const char* MOD_NAME = "DECO AI";

    enum class Difficulty {
        Beginner,
        Intermediate,
        Advanced
    };

    struct Tutorial {
        std::string title;
        std::vector<std::string> steps;
        std::vector<std::string> objects;
        std::vector<std::string> colors;
    };
}
