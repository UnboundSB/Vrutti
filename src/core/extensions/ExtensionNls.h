#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>

#include "core/utils/Json.h"

namespace vrutti::core::extensions {

    // -------------------------------------------------------------------------
    // The language of an extension.
    //
    // A manifest may hold a key of the language where the words should be:
    // `"title": "%view.picker%"`. The words themselves live in the file
    // `package.nls.json` beside the manifest, and a file of a language of a
    // country may hold them as well (`package.nls.pt-br.json`).
    //
    // This is the one place that knows how to put the words back. Every place
    // that reads a manifest -- the installer, the list of the extensions, the
    // scanner of the host and the service of the themes -- goes through it,
    // so that no extension is shown with the keys of its language and that
    // every extension is treated the same way.
    //
    // A key that the file of the language does not hold is left alone: the
    // words are then exactly what the extension asked for.
    // -------------------------------------------------------------------------
    class ExtensionNls {
    public:
        // The name of the file that holds the words of the language.
        static constexpr const char* LANGUAGE_FILE = "package.nls.json";

        // Reads the language of the extension in the given folder.
        //
        // A folder without a file of the language has no words to put back.
        // The file of the language of the editor wins over the plain file, and
        // a key that is missing in it falls back to the plain file.
        static ExtensionNls forFolder(const std::filesystem::path& extensionRoot);

        // Reads the language out of text that was already read.
        //
        // This is the way for a file that is not on the disk yet: the file of
        // the language inside of an archive, for instance.
        static ExtensionNls fromText(const std::string& text);

        // The language of the editor, such as "pt-br".
        //
        // The environment variable `VRUTTI_LOCALE` names it. An empty name
        // means that only the plain file of the language is used.
        static std::string currentLocale();

        // Whether there are any words to put back.
        bool empty() const { return mWords.empty(); }

        // The words, by key.
        const std::map<std::string, std::string>& words() const { return mWords; }

        // Puts the words back into a text.
        //
        // Every key of the language in the text is replaced by its words. A
        // key that is not known is left as it is.
        std::string resolve(std::string_view text) const;

        // Puts the words back into every string of a tree.
        //
        // The tree is changed in place: this is the way for the manifest of
        // an extension, whose words are spread over the whole of it.
        void resolveTree(const std::shared_ptr<vrutti::core::utils::JsonNode>& node) const;

    private:
        // Reads a file of the language and adds its words.
        //
        // `overwrite` tells whether the words of the file replace the words
        // that are already known: the file of a language of a country
        // replaces them, the plain file only fills in what is missing.
        void readFile(const std::filesystem::path& path, bool overwrite);

        // The words, by key.
        std::map<std::string, std::string> mWords;
    };

} // namespace vrutti::core::extensions
