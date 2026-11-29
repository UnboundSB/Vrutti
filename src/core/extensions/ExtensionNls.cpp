#include "ExtensionNls.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace vrutti::core::extensions {

    namespace {

        using vrutti::core::utils::JsonNode;
        using vrutti::core::utils::JsonParser;

        // The words of a file of the language, by key.
        //
        // A key may be written in the file as it is ("view.picker") or as a
        // tree of objects ("view": { "picker": "..." }). Both are the same
        // key, and both are found by the same name.
        void collectWords(const std::shared_ptr<JsonNode>& node,
                          const std::string& prefix,
                          std::map<std::string, std::string>& out) {
            if (!node || node->type != JsonNode::Type::Object) return;
            for (const auto& property : node->objectProperties) {
                const std::string key = prefix.empty() ? property.first
                                                       : prefix + "." + property.first;
                const auto& value = property.second;
                if (!value) continue;
                if (value->type == JsonNode::Type::String) {
                    out[key] = std::string(value->stringValue);
                } else if (value->type == JsonNode::Type::Object) {
                    collectWords(value, key, out);
                }
            }
        }

    } // namespace

    std::string ExtensionNls::currentLocale() {
        const char* locale = std::getenv("VRUTTI_LOCALE");
        if (!locale || !*locale) return std::string();
        return std::string(locale);
    }

    ExtensionNls ExtensionNls::fromText(const std::string& text) {
        ExtensionNls nls;
        if (text.empty()) return nls;
        auto root = JsonParser::parse(text);
        collectWords(root, std::string(), nls.mWords);
        return nls;
    }

    void ExtensionNls::readFile(const std::filesystem::path& path, bool overwrite) {
        std::ifstream input(path, std::ios::binary);
        if (!input.is_open()) return;
        std::stringstream buffer;
        buffer << input.rdbuf();
        const std::string text = buffer.str();
        if (text.empty()) return;

        auto root = JsonParser::parse(text);
        std::map<std::string, std::string> words;
        collectWords(root, std::string(), words);
        for (const auto& word : words) {
            if (!overwrite && mWords.find(word.first) != mWords.end()) continue;
            mWords[word.first] = word.second;
        }
    }

    ExtensionNls ExtensionNls::forFolder(const std::filesystem::path& extensionRoot) {
        ExtensionNls nls;
        if (extensionRoot.empty()) return nls;

        // The file of the language of the editor.
        //
        // The file of a language of a country comes first, and the plain file
        // fills in the words that are missing in it.
        const std::string locale = currentLocale();
        if (!locale.empty()) {
            nls.readFile(extensionRoot / ("package.nls." + locale + ".json"), true);

            // A language of a country falls back to the language on its own:
            // "pt-br" looks for "package.nls.pt-br.json" and then for
            // "package.nls.pt.json".
            const size_t dash = locale.find('-');
            if (dash != std::string::npos && dash > 0) {
                nls.readFile(extensionRoot / ("package.nls." + locale.substr(0, dash) + ".json"),
                             false);
            }
        }

        nls.readFile(extensionRoot / LANGUAGE_FILE, false);
        return nls;
    }

    std::string ExtensionNls::resolve(std::string_view text) const {
        if (mWords.empty() || text.find('%') == std::string_view::npos) {
            return std::string(text);
        }

        std::string out;
        out.reserve(text.size());
        size_t at = 0;
        while (at < text.size()) {
            const size_t open = text.find('%', at);
            if (open == std::string_view::npos) {
                out.append(text.substr(at));
                break;
            }
            out.append(text.substr(at, open - at));

            const size_t close = text.find('%', open + 1);
            if (close == std::string_view::npos) {
                // A key that is never closed is not a key: it is text.
                out.append(text.substr(open));
                break;
            }

            const std::string key(text.substr(open + 1, close - open - 1));
            const auto found = mWords.find(key);
            if (found != mWords.end()) {
                out += found->second;
            } else {
                // A key that the language does not know is left alone: the
                // words are then exactly what the extension asked for.
                out.append(text.substr(open, close - open + 1));
            }
            at = close + 1;
        }
        return out;
    }

    void ExtensionNls::resolveTree(const std::shared_ptr<JsonNode>& node) const {
        if (!node || mWords.empty()) return;

        if (node->type == JsonNode::Type::String) {
            const std::string text(node->stringValue);
            const std::string resolved = resolve(text);
            if (resolved == text) return;
            // The tree keeps its own copy of the source text, so the words
            // that are put back need a buffer of their own.
            auto owner = std::make_shared<const std::string>(resolved);
            node->stringOwner = owner;
            node->stringValue = std::string_view(*owner);
            return;
        }

        for (const auto& property : node->objectProperties) {
            resolveTree(property.second);
        }
        for (const auto& element : node->arrayElements) {
            resolveTree(element);
        }
    }

} // namespace vrutti::core::extensions
