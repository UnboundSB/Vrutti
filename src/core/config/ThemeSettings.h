#pragma once

#include <string>

namespace vrutti::core::config {

    // The name of the setting that keeps the theme of the colours.
    extern const char* const kColorThemeSetting;

    // The name of the setting that keeps the theme of the icons.
    extern const char* const kIconThemeSetting;

    // Keeps the choice of the user.
    //
    // The theme of the last time is the theme of this time: the core writes
    // the name of the theme in the settings, and the page asks for it when
    // the editor starts. The cache of the page is only a quick way to have
    // the theme before the core answers -- the truth is in the settings, and
    // it is there even when the cache is cleared.
    //
    // The name "default" means the colours of the editor itself.
    void rememberThemeChoice(bool icons, const std::string& name);

    // The theme that was chosen last, or an empty name when there was none.
    std::string rememberedThemeChoice(bool icons);

} // namespace vrutti::core::config
