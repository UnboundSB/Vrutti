// -----------------------------------------------------------------------------
// The theme that was chosen last.
//
// The user chooses a theme, and the editor keeps that choice: the theme of
// the last time is the theme of this time. The cache of the page is only a
// quick way to have the theme before the core answers -- the truth is in
// the settings of the core, and it is there even when the cache is cleared.
//
// The test writes its settings in a folder of its own, so that the settings
// of the user are not touched.
// -----------------------------------------------------------------------------

#include "../../core/config/ThemeSettings.h"
#include "../../core/config/SettingsManager.h"

#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

using vrutti::core::config::rememberedThemeChoice;
using vrutti::core::config::rememberThemeChoice;

namespace {

    int g_failures = 0;
    int g_checks = 0;

    void check(bool condition, const std::string& what) {
        ++g_checks;
        if (condition) {
            std::cout << "  [PASS] " << what << "\n";
        } else {
            std::cerr << "  [FAIL] " << what << "\n";
            ++g_failures;
        }
    }

} // namespace

int main() {
    std::cout << "[ThemeSettingsTest] The theme that was chosen last.\n\n";

    // The settings of the test go into a folder of their own.
    const auto folder = std::filesystem::temp_directory_path() / "vrutti-theme-settings";
    std::error_code ec;
    std::filesystem::remove_all(folder, ec);
    std::filesystem::create_directories(folder, ec);
#ifdef _WIN32
    _putenv_s("VRUTTI_SETTINGS_DIR", folder.string().c_str());
#else
    setenv("VRUTTI_SETTINGS_DIR", folder.string().c_str(), 1);
#endif

    // --- nothing is chosen yet ------------------------------------------------
    std::cout << "-- nothing is chosen yet\n";
    {
        check(rememberedThemeChoice(false).empty(),
              "no theme of the colours is remembered when nothing was chosen");
        check(rememberedThemeChoice(true).empty(),
              "no theme of the icons is remembered when nothing was chosen");
    }

    // --- the choice of the colours -------------------------------------------
    std::cout << "\n-- the choice of the colours\n";
    {
        rememberThemeChoice(false, "Vrutti Glass Dark");
        check(rememberedThemeChoice(false) == "Vrutti Glass Dark",
              "the theme of the colours that was chosen is remembered");
        check(rememberedThemeChoice(true).empty(),
              "the theme of the icons is not touched by the theme of the colours");
    }

    // --- the choice of the icons ---------------------------------------------
    std::cout << "\n-- the choice of the icons\n";
    {
        rememberThemeChoice(true, "runescape-icon-theme.runescape-icon-theme");
        check(rememberedThemeChoice(true) == "runescape-icon-theme.runescape-icon-theme",
              "the theme of the icons that was chosen is remembered");
        check(rememberedThemeChoice(false) == "Vrutti Glass Dark",
              "the theme of the colours is not touched by the theme of the icons");
    }

    // --- the default ----------------------------------------------------------
    std::cout << "\n-- the default\n";
    {
        rememberThemeChoice(true, "default");
        check(rememberedThemeChoice(true) == "default",
              "the colours of the editor itself can be chosen again");
    }

    // --- a name with a sign in it ---------------------------------------------
    std::cout << "\n-- a name with a sign in it\n";
    {
        rememberThemeChoice(false, "A \"quoted\" theme\\with a slash");
        check(rememberedThemeChoice(false) == "A \"quoted\" theme\\with a slash",
              "a name with signs in it comes back as it was");
    }

    // --- the settings are on the disk -----------------------------------------
    std::cout << "\n-- the settings are on the disk\n";
    {
        // The settings are written in the background. The test waits a little
        // and looks at the file.
        for (int i = 0; i < 40; ++i) {
            const auto file = folder / "settings.json";
            std::error_code readEc;
            if (std::filesystem::exists(file, readEc)) {
                std::ifstream stream(file);
                std::string text((std::istreambuf_iterator<char>(stream)),
                                 std::istreambuf_iterator<char>());
                if (text.find("workbench.colorTheme") != std::string::npos) break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        const auto file = folder / "settings.json";
        check(std::filesystem::exists(file),
              "the settings are written in the folder that was chosen");
        std::ifstream stream(file);
        std::string text((std::istreambuf_iterator<char>(stream)),
                         std::istreambuf_iterator<char>());
        check(text.find("workbench.colorTheme") != std::string::npos &&
              text.find("workbench.iconTheme") != std::string::npos,
              "the settings on the disk hold both themes");
    }

    std::cout << "\n";
    if (g_failures == 0) {
        std::cout << "[ThemeSettingsTest] All checks passed\n";
        return 0;
    }
    std::cout << "[ThemeSettingsTest] FAILURES\n";
    return 1;
}
