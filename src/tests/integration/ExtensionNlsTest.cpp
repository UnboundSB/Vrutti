// -----------------------------------------------------------------------------
// The language of an extension.
//
// A manifest may hold a key of the language where the words should be:
// `"title": "%view.picker%"`. The words live in the file `package.nls.json`
// beside the manifest.
//
// The test writes an extension of its own in a folder of its own, so that the
// extensions of the user are not touched.
// -----------------------------------------------------------------------------

#include "../../core/extensions/ExtensionNls.h"
#include "../../core/extensions/ExtensionService.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using vrutti::core::extensions::ExtensionNls;
using vrutti::core::extensions::ExtensionService;
using vrutti::core::utils::JsonParser;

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

    void writeFile(const std::filesystem::path& path, const std::string& text) {
        std::ofstream out(path, std::ios::binary);
        out << text;
    }

    std::string textOf(const std::shared_ptr<vrutti::core::utils::JsonNode>& node,
                       const std::string& key) {
        if (!node) return "";
        auto value = node->get(key);
        if (!value || value->type != vrutti::core::utils::JsonNode::Type::String) return "";
        return std::string(value->stringValue);
    }

} // namespace

int main() {
    std::cout << "[ExtensionNlsTest] The language of an extension.\n\n";

    const auto folder = std::filesystem::temp_directory_path() / "vrutti-extension-nls";
    std::error_code ec;
    std::filesystem::remove_all(folder, ec);
    std::filesystem::create_directories(folder, ec);

    // --- a key that is known ----------------------------------------------------
    std::cout << "-- a key that is known\n";
    {
        auto nls = ExtensionNls::fromText(R"({ "view.picker": "Live Wallpaper Studio" })");
        check(nls.resolve("%view.picker%") == "Live Wallpaper Studio",
              "a key of the language is replaced by its words");
        check(nls.resolve("nothing here") == "nothing here",
              "a text without a key is left alone");
        check(nls.resolve("%unknown.key%") == "%unknown.key%",
              "a key that the language does not know is left alone");
        check(nls.resolve("%view.picker% and %view.picker%") ==
                  "Live Wallpaper Studio and Live Wallpaper Studio",
              "the same key may be used twice in one text");
        check(nls.resolve("a %view.picker% b") == "a Live Wallpaper Studio b",
              "a key may be used inside of a text");
        check(nls.resolve("%view.picker") == "%view.picker",
              "a key that is never closed is not a key");
        check(nls.resolve("100% sure") == "100% sure",
              "a sign of a percentage is not a key");
    }

    // --- a key that is written as a tree ----------------------------------------
    std::cout << "\n-- a key that is written as a tree\n";
    {
        auto nls = ExtensionNls::fromText(R"({ "view": { "picker": "Live Wallpaper Studio" } })");
        check(nls.resolve("%view.picker%") == "Live Wallpaper Studio",
              "a key that is written as a tree is found by its whole name");
    }

    // --- the file of the language of the folder ---------------------------------
    std::cout << "\n-- the file of the language of the folder\n";
    {
        const auto extension = folder / "extension";
        std::filesystem::create_directories(extension, ec);
        writeFile(extension / "package.nls.json",
                  R"({ "view.picker": "Live Wallpaper Studio" })");

        auto nls = ExtensionNls::forFolder(extension);
        check(!nls.empty(), "the words of the language are read from the folder");
        check(nls.resolve("%view.picker%") == "Live Wallpaper Studio",
              "the words of the folder are used");

        const auto empty = ExtensionNls::forFolder(folder / "nowhere");
        check(empty.empty(), "a folder without a file of the language has no words");
    }

    // --- the language of the editor ---------------------------------------------
    std::cout << "\n-- the language of the editor\n";
    {
        const auto extension = folder / "extension";
        writeFile(extension / "package.nls.json",
                  R"({ "view.picker": "Live Wallpaper Studio", "only.english": "English" })");
        writeFile(extension / "package.nls.pt-br.json",
                  R"({ "view.picker": "Estudio de Papel de Parede" })");

#ifdef _WIN32
        _putenv_s("VRUTTI_LOCALE", "pt-br");
#else
        setenv("VRUTTI_LOCALE", "pt-br", 1);
#endif
        auto nls = ExtensionNls::forFolder(extension);
        check(nls.resolve("%view.picker%") == "Estudio de Papel de Parede",
              "the file of the language of the editor wins over the plain file");
        check(nls.resolve("%only.english%") == "English",
              "a word that is missing in the language of the editor falls back to the plain file");

#ifdef _WIN32
        _putenv_s("VRUTTI_LOCALE", "");
#else
        setenv("VRUTTI_LOCALE", "", 1);
#endif
        auto plain = ExtensionNls::forFolder(extension);
        check(plain.resolve("%view.picker%") == "Live Wallpaper Studio",
              "the plain file is used when there is no language of the editor");
    }

    // --- the words of a whole tree ----------------------------------------------
    std::cout << "\n-- the words of a whole tree\n";
    {
        auto root = JsonParser::parse(R"({
            "name": "wallpaper",
            "displayName": "%view.picker%",
            "contributes": {
                "viewsContainers": {
                    "activitybar": [
                        { "id": "wallpaperStudio", "title": "%view.picker%" }
                    ]
                },
                "commands": [ { "title": "%command.open%", "command": "wallpaper.open" } ]
            }
        })");

        auto nls = ExtensionNls::fromText(R"({
            "view.picker": "Live Wallpaper Studio",
            "command.open": "Open the picker"
        })");
        nls.resolveTree(root);

        check(textOf(root, "displayName") == "Live Wallpaper Studio",
              "the words of the name of the extension are put back");

        auto contributes = root->get("contributes");
        check(contributes != nullptr, "the contributions of the extension are still there");

        auto containers = contributes->get("viewsContainers");
        auto activity = containers ? containers->get("activitybar") : nullptr;
        bool titleIsWords = false;
        if (activity && activity->type == vrutti::core::utils::JsonNode::Type::Array &&
            !activity->arrayElements.empty()) {
            titleIsWords = textOf(activity->arrayElements[0], "title") == "Live Wallpaper Studio";
        }
        check(titleIsWords,
              "the words of a view of the activity bar are put back");

        auto commands = contributes->get("commands");
        bool commandIsWords = false;
        if (commands && commands->type == vrutti::core::utils::JsonNode::Type::Array &&
            !commands->arrayElements.empty()) {
            commandIsWords = textOf(commands->arrayElements[0], "title") == "Open the picker";
        }
        check(commandIsWords, "the words of a command are put back");
    }

    // --- the manifest of an extension -------------------------------------------
    std::cout << "\n-- the manifest of an extension\n";
    {
        const auto extension = folder / "manifest-extension";
        std::filesystem::create_directories(extension, ec);
        writeFile(extension / "package.json", R"({
            "name": "wallpaper",
            "publisher": "derekhoang",
            "version": "1.3.1",
            "displayName": "%view.picker%",
            "description": "%view.description%",
            "contributes": {
                "viewsContainers": {
                    "activitybar": [
                        { "id": "wallpaperStudio", "title": "%view.picker%" }
                    ]
                }
            }
        })");
        writeFile(extension / "package.nls.json", R"({
            "view.picker": "Live Wallpaper Studio",
            "view.description": "The wallpapers of the computer"
        })");

        vrutti::core::extensions::ExtensionDescription description;
        std::string error;
        const bool read = ExtensionService::readManifest(extension, description, error);
        check(read, "the manifest of the extension is read");
        check(description.displayName == "Live Wallpaper Studio",
              "the name of the extension is shown in its own words");
        check(description.description == "The wallpapers of the computer",
              "the description of the extension is shown in its own words");

        bool titleIsWords = false;
        if (description.contributes) {
            auto containers = description.contributes->get("viewsContainers");
            auto activity = containers ? containers->get("activitybar") : nullptr;
            if (activity && activity->type == vrutti::core::utils::JsonNode::Type::Array &&
                !activity->arrayElements.empty()) {
                titleIsWords =
                    textOf(activity->arrayElements[0], "title") == "Live Wallpaper Studio";
            }
        }
        check(titleIsWords,
              "the view of the activity bar is given to the page in its own words");
    }

    std::filesystem::remove_all(folder, ec);

    std::cout << "\n" << (g_checks - g_failures) << "/" << g_checks << " checks passed\n";
    if (g_failures > 0) {
        std::cerr << "[ExtensionNlsTest] FAILED\n";
        return 1;
    }
    std::cout << "[ExtensionNlsTest] PASSED\n";
    return 0;
}
