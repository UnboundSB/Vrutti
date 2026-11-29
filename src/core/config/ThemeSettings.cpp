#include "ThemeSettings.h"
#include "SettingsManager.h"
#include "../utils/Json.h"

namespace vrutti::core::config {

    const char* const kColorThemeSetting = "workbench.colorTheme";
    const char* const kIconThemeSetting = "workbench.iconTheme";

    namespace {

        // The name of the setting that keeps the theme that was chosen.
        const char* settingFor(bool icons) {
            return icons ? kIconThemeSetting : kColorThemeSetting;
        }

    } // namespace

    void rememberThemeChoice(bool icons, const std::string& name) {
        // The escape puts the quotes around the name: the setting holds a
        // text, not a piece of JSON that has to be built by hand.
        const std::string text =
            vrutti::core::utils::JsonSerializer::escapeString(name);
        SettingsManager::getInstance().updateSetting(settingFor(icons), text);
    }

    std::string rememberedThemeChoice(bool icons) {
        const std::string settings = SettingsManager::getInstance().getSettingsJson();
        auto root = vrutti::core::utils::JsonParser::parse(settings);
        if (!root || root->type != vrutti::core::utils::JsonNode::Type::Object) {
            return std::string();
        }
        auto value = root->get(settingFor(icons));
        if (!value || value->type != vrutti::core::utils::JsonNode::Type::String) {
            return std::string();
        }
        return std::string(value->stringValue);
    }

} // namespace vrutti::core::config
