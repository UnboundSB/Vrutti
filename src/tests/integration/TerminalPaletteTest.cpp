// Integration test for the palette of the terminal.
//
// The terminal of the editor is drawn by the page, and the page needs a
// colour for every part of it. The colours of the theme that the user has
// chosen are the baseline: a theme that names the colours of the terminal is
// obeyed, and a theme that does not name them gets a palette that is made
// out of the colours it does name.
//
// The test is the proof that the terminal belongs to the theme: a palette
// that is made out of the colours of the theme has to carry the background
// of the theme, and every one of its colours has to be readable on it.

#include "../../core/theme/TerminalPalette.h"

#include <cmath>
#include <cstdio>
#include <iostream>
#include <map>
#include <string>

namespace {

    int g_failures = 0;

    void check(bool condition, const std::string& what) {
        if (condition) {
            std::cout << "  [PASS] " << what << "\n";
        } else {
            std::cout << "  [FAIL] " << what << "\n";
            g_failures++;
        }
    }

    // Reads a colour of the form `#rrggbb`.
    struct Rgb {
        double r = 0;
        double g = 0;
        double b = 0;
    };

    bool parseColor(const std::string& text, Rgb& out) {
        if (text.size() != 7 || text[0] != '#') return false;
        auto part = [&](size_t index) -> double {
            auto digit = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            const int high = digit(text[index]);
            const int low = digit(text[index + 1]);
            if (high < 0 || low < 0) return -1;
            return (high * 16 + low) / 255.0;
        };
        out.r = part(1);
        out.g = part(3);
        out.b = part(5);
        return true;
    }

    double luminance(const Rgb& color) {
        return 0.2126 * color.r + 0.7152 * color.g + 0.0722 * color.b;
    }

    double contrast(const Rgb& one, const Rgb& other) {
        const double a = luminance(one);
        const double b = luminance(other);
        return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
    }

    bool isColor(const std::string& text) {
        // The form with the alpha is `#rrggbbaa`: the selection of the
        // terminal is one of them.
        if (text.size() != 7 && text.size() != 9) return false;
        if (text[0] != '#') return false;
        for (size_t index = 1; index < text.size(); ++index) {
            const char c = text[index];
            const bool hex = (c >= '0' && c <= '9') ||
                             (c >= 'a' && c <= 'f') ||
                             (c >= 'A' && c <= 'F');
            if (!hex) return false;
        }
        return true;
    }

} // namespace

void runTerminalPaletteTest() {
    std::cout << "[TerminalPaletteTest] Building the palettes...\n";

    using vrutti::core::theme::TerminalPalette;
    using vrutti::core::theme::buildTerminalPalette;
    using vrutti::core::theme::terminalPaletteVariables;

    // --- A theme that says nothing about the terminal ------------------------

    std::map<std::string, std::string> plain;
    plain["editor.background"] = "#101216";
    plain["editor.foreground"] = "#d8dee9";
    plain["focusBorder"] = "#88c0d0";

    const TerminalPalette dark = buildTerminalPalette(plain, true);

    check(dark.background == "#101216",
          "the background of the terminal is the background of the editor");
    check(dark.foreground == "#d8dee9",
          "the words of the terminal are the words of the editor");
    check(dark.cursor == "#88c0d0",
          "the cursor of the terminal is the accent of the theme");
    check(isColor(dark.cursorForeground),
          "the letter under the cursor has a colour of its own");
    check(isColor(dark.selectionBackground),
          "the selection of the terminal has a colour of its own");

    // Every one of the sixteen colours has to be there.
    bool allSixteen = true;
    for (int index = 0; index < 16; ++index) {
        if (!isColor(dark.ansi[index])) allSixteen = false;
    }
    check(allSixteen, "the sixteen colours of the terminal are made");

    // Every one of the sixteen colours has to be readable on the background.
    Rgb background;
    bool readable = parseColor(dark.background, background);
    double worst = 100.0;
    for (int index = 0; index < 16 && readable; ++index) {
        Rgb color;
        if (!parseColor(dark.ansi[index], color)) {
            readable = false;
            break;
        }
        const double value = contrast(color, background);
        if (value < worst) worst = value;
        if (value < 3.0) readable = false;
    }
    check(readable,
          "every colour of the terminal can be read on its background");
    std::cout << "  the smallest contrast is " << worst << "\n";

    // The black of the terminal is darker than the white of the terminal.
    Rgb black;
    Rgb white;
    bool ordered = parseColor(dark.ansi[0], black) && parseColor(dark.ansi[7], white);
    check(ordered && luminance(black) < luminance(white),
          "the black of the terminal is darker than its white");

    // The bright colours are lighter than the plain ones.
    Rgb plainRed;
    Rgb brightRed;
    const bool bright = parseColor(dark.ansi[1], plainRed) &&
                        parseColor(dark.ansi[9], brightRed);
    check(bright && luminance(brightRed) >= luminance(plainRed),
          "the bright colours are lighter than the plain ones");

    // --- A theme that names the colours of the terminal ----------------------

    std::map<std::string, std::string> named;
    named["editor.background"] = "#101216";
    named["editor.foreground"] = "#d8dee9";
    named["terminal.background"] = "#20242c";
    named["terminal.foreground"] = "#eeeeee";
    named["terminal.cursor"] = "#ffcc00";
    named["terminal.ansiRed"] = "#ff0000";

    const TerminalPalette obeys = buildTerminalPalette(named, true);
    check(obeys.background == "#20242c",
          "a theme that names the background of the terminal is obeyed");
    check(obeys.foreground == "#eeeeee",
          "a theme that names the words of the terminal is obeyed");
    check(obeys.cursor == "#ffcc00",
          "a theme that names the cursor of the terminal is obeyed");
    check(obeys.ansi[1] == "#ff0000",
          "a theme that names a colour of the terminal is obeyed");

    // --- A light theme --------------------------------------------------------

    std::map<std::string, std::string> light;
    light["editor.background"] = "#ffffff";
    light["editor.foreground"] = "#24292f";

    const TerminalPalette pale = buildTerminalPalette(light, false);
    check(pale.background == "#ffffff",
          "the background of a light theme is the background of the theme");

    Rgb lightBackground;
    bool lightReadable = parseColor(pale.background, lightBackground);
    for (int index = 0; index < 16 && lightReadable; ++index) {
        Rgb color;
        if (!parseColor(pale.ansi[index], color)) {
            lightReadable = false;
            break;
        }
        if (contrast(color, lightBackground) < 3.0) lightReadable = false;
    }
    check(lightReadable,
          "every colour of a light terminal can be read on its background");

    // --- The variables of the page --------------------------------------------

    const auto variables = terminalPaletteVariables(dark);
    check(variables.size() == 22,
          "the palette is handed to the page as twenty-two variables");
    check(variables.count("--vrutti-terminal-bg") == 1,
          "the background of the terminal has a variable");
    check(variables.count("--vrutti-terminal-ansi-red") == 1,
          "the red of the terminal has a variable");
    check(variables.count("--vrutti-terminal-ansi-bright-white") == 1,
          "the bright white of the terminal has a variable");
    check(variables.count("--vrutti-terminal-cursor") == 1,
          "the cursor of the terminal has a variable");

    std::cout << (g_failures == 0 ? "[TerminalPaletteTest] All checks passed\n"
                                   : "[TerminalPaletteTest] FAILURES\n");
}

int main() {
    runTerminalPaletteTest();
    return g_failures == 0 ? 0 : 1;
}
