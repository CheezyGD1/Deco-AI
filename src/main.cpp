#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <alphalaneous.editortab_api/API.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr size_t kMaxPlacements = 240;
    constexpr std::array<int, 6> kAllowedObjectIDs = { 1, 939, 1020, 1021, 1764, 1765 };

    enum class Style { Auto, Neon, Nature, Lava, Cosmic, Ice };
    static Style g_style = Style::Auto;
    static int g_density = 1;
    static CCLabelBMFont* g_styleLabel = nullptr;
    static CCLabelBMFont* g_densityLabel = nullptr;
    static std::vector<Ref<GameObject>> g_lastBatch;

    struct Bounds {
        float minX = 0.f, maxX = 0.f, minY = 0.f, maxY = 0.f;
    };

    static const char* styleName() {
        switch (g_style) {
            case Style::Neon: return "NEON";
            case Style::Nature: return "NATURE";
            case Style::Lava: return "LAVA";
            case Style::Cosmic: return "COSMIC";
            case Style::Ice: return "ICE";
            default: return "AUTO";
        }
    }

    static const char* densityName() {
        return g_density == 0 ? "LOW" : g_density == 2 ? "HIGH" : "MED";
    }

    static bool selectionBounds(EditorUI* editor, Bounds& out, size_t& count) {
        if (!editor) return false;
        auto selected = editor->getSelectedObjects();
        count = selected ? selected->count() : 0;
        if (!count) return false;

        bool first = true;
        for (unsigned int i = 0; i < count; ++i) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;
            auto p = object->getPosition();
            if (first) {
                out = { p.x, p.x, p.y, p.y };
                first = false;
            } else {
                out.minX = std::min(out.minX, p.x);
                out.maxX = std::max(out.maxX, p.x);
                out.minY = std::min(out.minY, p.y);
                out.maxY = std::max(out.maxY, p.y);
            }
        }
        return !first;
    }

    static void removeLastBatch(EditorUI* editor) {
        if (!editor || !editor->m_editorLayer) return;
        auto layer = editor->m_editorLayer;
        for (auto& object : g_lastBatch) {
            if (object && object->getParent()) layer->removeObject(object.data(), true);
        }
        g_lastBatch.clear();
    }

    static bool isAllowedObject(int id) {
        return std::find(kAllowedObjectIDs.begin(), kAllowedObjectIDs.end(), id) != kAllowedObjectIDs.end()
            || id == 1766 || id == 1767;
    }

    static bool readNumber(matjson::Value const& value, char const* key, double& out) {
        auto result = value.get(key);
        if (!result) return false;
        auto number = result.unwrap().asDouble();
        if (!number) return false;
        out = number.unwrap();
        return std::isfinite(out);
    }

    static bool readInteger(matjson::Value const& value, char const* key, int& out) {
        auto result = value.get(key);
        if (!result) return false;
        auto number = result.unwrap().asInt();
        if (!number) return false;
        out = static_cast<int>(number.unwrap());
        return true;
    }

    static bool readPalette(matjson::Value const& root, std::array<ccColor3B, 4>& palette) {
        auto result = root.get("palette");
        if (!result) return false;
        auto colors = result.unwrap().asArray();
        if (!colors || colors.unwrap().size() != 4) return false;

        for (size_t i = 0; i < 4; ++i) {
            auto channels = colors.unwrap()[i].asArray();
            if (!channels || channels.unwrap().size() != 3) return false;
            int rgb[3] = {};
            for (size_t c = 0; c < 3; ++c) {
                auto channel = channels.unwrap()[c].asInt();
                if (!channel) return false;
                rgb[c] = std::clamp(static_cast<int>(channel.unwrap()), 0, 255);
            }
            palette[i] = { static_cast<GLubyte>(rgb[0]), static_cast<GLubyte>(rgb[1]), static_cast<GLubyte>(rgb[2]) };
        }
        return true;
    }

    static size_t placePlan(EditorUI* editor, Bounds const& bounds, matjson::Value const& root) {
        if (!editor || !editor->m_editorLayer) return 0;

        std::array<ccColor3B, 4> palette{};
        if (!readPalette(root, palette)) return 0;

        auto placementsResult = root.get("placements");
        if (!placementsResult) return 0;
        auto placements = placementsResult.unwrap().asArray();
        if (!placements) return 0;

        const float centerX = (bounds.minX + bounds.maxX) * 0.5f;
        const float centerY = (bounds.minY + bounds.maxY) * 0.5f;
        const float marginX = (bounds.maxX - bounds.minX) * 0.5f + 80.f;
        const float marginY = (bounds.maxY - bounds.minY) * 0.5f + 80.f;

        size_t placed = 0;
        for (auto const& item : placements.unwrap()) {
            if (placed >= kMaxPlacements) break;
            double x = 0, y = 0, sx = 1, sy = 1, rotation = 0;
            int objectID = 0, color = 0;
            if (!readNumber(item, "x", x) || !readNumber(item, "y", y) ||
                !readNumber(item, "scale_x", sx) || !readNumber(item, "scale_y", sy) ||
                !readNumber(item, "rotation", rotation) ||
                !readInteger(item, "object_id", objectID) || !readInteger(item, "color", color)) continue;
            if (!isAllowedObject(objectID) || color < 0 || color > 3 ||
                std::abs(x) > marginX || std::abs(y) > marginY ||
                sx < 0.1 || sx > 5.0 || sy < 0.1 || sy > 5.0 ||
                std::abs(rotation) > 360.0) continue;

            auto object = editor->m_editorLayer->createObject(
                objectID, { centerX + static_cast<float>(x), centerY + static_cast<float>(y) }, true
            );
            if (!object) continue;
            object->m_isNoTouch = true;
            object->setRotation(static_cast<float>(rotation));
            object->updateCustomScaleX(static_cast<float>(sx));
            object->updateCustomScaleY(static_cast<float>(sy));
            object->setObjectColor(palette[static_cast<size_t>(color)]);
            g_lastBatch.emplace_back(object);
            ++placed;
        }
        return placed;
    }
}

class $modify(DecoAIEditorUI, EditorUI) {
    struct Fields {
        TaskHolder<web::WebResponse> m_aiRequest;
    };

    static void onModify(auto& self) {
        static auto listener = alpha::editor_tabs::AllTabsInitializedEvent().listen([] {
            if (g_editor) static_cast<DecoAIEditorUI*>(g_editor)->addDecoAITab();
        });
        (void)listener;
        (void)self;
    }

    static EditorUI* g_editor;

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        g_editor = this;
        g_lastBatch.clear();
        addDecoAITab();
        return true;
    }

    void addDecoAITab() {
        auto buildMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Build);
        if (!buildMode || buildMode->getTab("cheez.gd.decoai/auto-deco")) return;

        auto tab = alpha::editor_tabs::EditorTab::create();
        if (!tab) return;
        tab->setItemless(true);

        auto title = CCLabelBMFont::create("AUTO DECO", "bigFont.fnt");
        if (title) {
            title->setScale(0.43f);
            title->setPosition({ 90.f, 105.f });
            tab->addChild(title);
        }

        g_styleLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_styleLabel) {
            g_styleLabel->setScale(0.39f);
            auto button = CCMenuItemSpriteExtra::create(g_styleLabel, this, menu_selector(DecoAIEditorUI::onStyle));
            auto menu = CCMenu::create();
            if (button && menu) {
                menu->addChild(button);
                menu->setPosition({ 90.f, 78.f });
                tab->addChild(menu);
            }
        }

        g_densityLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_densityLabel) {
            g_densityLabel->setScale(0.39f);
            auto button = CCMenuItemSpriteExtra::create(g_densityLabel, this, menu_selector(DecoAIEditorUI::onDensity));
            auto menu = CCMenu::create();
            if (button && menu) {
                menu->addChild(button);
                menu->setPosition({ 90.f, 53.f });
                tab->addChild(menu);
            }
        }

        updateOptionLabels();
        auto makeButton = [&](char const* text, float y, SEL_MenuHandler handler) {
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            if (!label) return;
            label->setScale(0.43f);
            auto button = CCMenuItemSpriteExtra::create(label, this, handler);
            auto menu = CCMenu::create();
            if (!button || !menu) return;
            menu->addChild(button);
            menu->setPosition({ 90.f, y });
            tab->addChild(menu);
        };
        makeButton("GENERATE", 25.f, menu_selector(DecoAIEditorUI::onAutoDeco));
        makeButton("UNDO", 2.f, menu_selector(DecoAIEditorUI::onUndoDeco));

        auto icon = CCLabelBMFont::create("AI", "bigFont.fnt");
        if (icon) buildMode->createTab("cheez.gd.decoai/auto-deco", tab, icon, 14);
    }

    void updateOptionLabels() {
        if (g_styleLabel) g_styleLabel->setString((std::string("STYLE: ") + styleName()).c_str());
        if (g_densityLabel) g_densityLabel->setString((std::string("DENSITY: ") + densityName()).c_str());
    }

    void onStyle(CCObject*) {
        g_style = static_cast<Style>((static_cast<int>(g_style) + 1) % 6);
        updateOptionLabels();
    }

    void onDensity(CCObject*) {
        g_density = (g_density + 1) % 3;
        updateOptionLabels();
    }

    void onAutoDeco(CCObject*) {
        Bounds bounds;
        size_t selectedCount = 0;
        if (!selectionBounds(this, bounds, selectedCount)) {
            Notification::create("Select a section first", NotificationIcon::Error)->show();
            return;
        }

        auto endpoint = Mod::get()->getSettingValue<std::string>("backend-url");
        while (!endpoint.empty() && endpoint.back() == '/') endpoint.pop_back();
        if (endpoint.rfind("https://", 0) != 0) {
            Notification::create("Set the HTTPS AI server URL in mod settings", NotificationIcon::Error)->show();
            return;
        }

        auto token = Mod::get()->getSettingValue<std::string>("backend-token");
        if (token.empty()) {
            Notification::create("Set your backend access token in mod settings", NotificationIcon::Error)->show();
            return;
        }

        auto density = densityName();
        auto style = styleName();
        auto prompt = Mod::get()->getSettingValue<std::string>("design-prompt");
        auto payload = matjson::makeObject({
            { "bounds", matjson::makeObject({
                { "min_x", bounds.minX }, { "max_x", bounds.maxX },
                { "min_y", bounds.minY }, { "max_y", bounds.maxY }
            })},
            { "selected_count", static_cast<int>(selectedCount) },
            { "style", style == std::string("AUTO") ? "auto" : style },
            { "density", density == std::string("LOW") ? "low" : density == std::string("HIGH") ? "high" : "medium" },
            { "prompt", prompt.substr(0, 500) }
        });

        web::WebRequest request;
        request.header("Content-Type", "application/json");
        request.header("Authorization", "Bearer " + token);
        request.timeout(std::chrono::seconds(90));
        request.bodyJSON(payload);

        Notification::create("AI is designing your section...", NotificationIcon::Info)->show();
        m_fields->m_aiRequest.spawn(
            "DECO AI generation",
            request.post(endpoint + "/v1/decorate"),
            [this, bounds](web::WebResponse response) {
                if (!response.ok()) {
                    Notification::create(
                        fmt::format("AI server error ({})", response.code()),
                        NotificationIcon::Error
                    )->show();
                    return;
                }

                auto parsed = response.json();
                if (!parsed) {
                    Notification::create("AI returned invalid data", NotificationIcon::Error)->show();
                    return;
                }

                auto root = parsed.unwrap();
                auto countResult = root.get("placements");
                if (!countResult || !countResult.unwrap().isArray()) {
                    Notification::create("AI response is missing placements", NotificationIcon::Error)->show();
                    return;
                }

                // Only replace the previous generated batch after a valid response arrives.
                removeLastBatch(this);
                const auto placed = placePlan(this, bounds, root);
                if (!placed) {
                    Notification::create("AI plan had no usable objects", NotificationIcon::Error)->show();
                    return;
                }
                Notification::create(
                    fmt::format("AI placed {} decoration objects", placed),
                    NotificationIcon::Success
                )->show();
            }
        );
    }

    void onUndoDeco(CCObject*) {
        if (g_lastBatch.empty()) {
            Notification::create("Nothing to undo", NotificationIcon::Error)->show();
            return;
        }
        removeLastBatch(this);
        Notification::create("Generated decoration removed", NotificationIcon::Success)->show();
    }
};

EditorUI* DecoAIEditorUI::g_editor = nullptr;
