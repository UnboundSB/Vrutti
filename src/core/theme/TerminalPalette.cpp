// The palette of the terminal of the editor.
//
// The colours of a theme are made out of hexadecimal numbers. The colours
// of the terminal are made out of them, and the work of this file is to turn
// one into the other: a colour is read, mixed with another one, turned into
// a hue, and written back.

#include "TerminalPalette.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace vrutti::core::theme {

    namespace {

        // A colour of three parts and an alpha.
        struct Rgb {
            double r = 0;
            double g = 0;
            double b = 0;
            double a = 1;
        };

        int hexValue(char c) {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        }

        // Reads a colour of a theme.
        //
        // The forms that are understood are the ones the themes use: `#rgb`,
        // `#rrggbb`, `#rrggbbaa` and `#rrggbbcc`. A colour that cannot be
        // read is the colour that is asked for in the second argument, so
        // that a theme with a broken colour still gets a palette.
        Rgb parseColor(const std::string& text, const Rgb& fallback) {
            Rgb out = fallback;
            std::string body = text;
            // The form `#rgb` is the short form of `#rrggbb`.
            if (body.size() == 4 && body[0] == '#') {
                int r = hexValue(body[1]);
                int g = hexValue(body[2]);
                int b = hexValue(body[3]);
                if (r < 0 || g < 0 || b < 0) return fallback;
                out.r = (r * 17) / 255.0;
                out.g = (g * 17) / 255.0;
                out.b = (b * 17) / 255.0;
                return out;
            }
            if (body.size() >= 7 && body[0] == '#') {
                int values[3];
                for (int i = 0; i < 3; ++i) {
                    const int high = hexValue(body[1 + i * 2]);
                    const int low = hexValue(body[2 + i * 2]);
                    if (high < 0 || low < 0) return fallback;
                    values[i] = high * 16 + low;
                }
                out.r = values[0] / 255.0;
                out.g = values[1] / 255.0;
                out.b = values[2] / 255.0;
                if (body.size() >= 9) {
                    const int high = hexValue(body[7]);
                    const int low = hexValue(body[8]);
                    if (high >= 0 && low >= 0) {
                        out.a = (high * 16 + low) / 255.0;
                    }
                }
                return out;
            }
            return fallback;
        }

        std::string writeColor(const Rgb& color) {
            auto part = [](double value) {
                int number = (int)std::lround(value * 255.0);
                if (number < 0) number = 0;
                if (number > 255) number = 255;
                return number;
            };
            char buffer[16];
            if (color.a >= 0.999) {
                std::snprintf(buffer, sizeof(buffer), "#%02x%02x%02x",
                              part(color.r), part(color.g), part(color.b));
            } else {
                std::snprintf(buffer, sizeof(buffer), "#%02x%02x%02x%02x",
                              part(color.r), part(color.g), part(color.b),
                              part(color.a));
            }
            return std::string(buffer);
        }

        // The brightness of a colour, as the eye sees it.
        double luminance(const Rgb& color) {
            return 0.2126 * color.r + 0.7152 * color.g + 0.0722 * color.b;
        }

        // The contrast between two colours, as the rule of the page reads it.
        double contrast(const Rgb& one, const Rgb& other) {
            const double a = luminance(one);
            const double b = luminance(other);
            const double light = std::max(a, b);
            const double dark = std::min(a, b);
            return (light + 0.05) / (dark + 0.05);
        }

        // A colour between two colours.
        Rgb mix(const Rgb& one, const Rgb& other, double amount) {
            Rgb out;
            out.r = one.r + (other.r - one.r) * amount;
            out.g = one.g + (other.g - one.g) * amount;
            out.b = one.b + (other.b - one.b) * amount;
            out.a = one.a + (other.a - one.a) * amount;
            return out;
        }

        // A colour of a hue, with a lightness and a saturation.
        Rgb fromHsl(double hue, double saturation, double lightness) {
            const double h = std::fmod(std::fmod(hue, 360.0) + 360.0, 360.0) / 60.0;
            const double c = (1.0 - std::fabs(2.0 * lightness - 1.0)) * saturation;
            const double x = c * (1.0 - std::fabs(std::fmod(h, 2.0) - 1.0));
            double r = 0;
            double g = 0;
            double b = 0;
            if (h < 1) { r = c; g = x; }
            else if (h < 2) { r = x; g = c; }
            else if (h < 3) { g = c; b = x; }
            else if (h < 4) { g = x; b = c; }
            else if (h < 5) { r = x; b = c; }
            else { r = c; b = x; }
            const double m = lightness - c / 2.0;
            Rgb out;
            out.r = r + m;
            out.g = g + m;
            out.b = b + m;
            return out;
        }

        // The colour of the text of a theme, with the alpha it may have.
        Rgb withAlpha(Rgb color, double alpha) {
            color.a = alpha;
            return color;
        }

        const char* const kAnsiNames[16] = {
            "ansiBlack",       "ansiRed",         "ansiGreen",       "ansiYellow",
            "ansiBlue",        "ansiMagenta",     "ansiCyan",        "ansiWhite",
            "ansiBrightBlack", "ansiBrightRed",   "ansiBrightGreen", "ansiBrightYellow",
            "ansiBrightBlue",  "ansiBrightMagenta", "ansiBrightCyan", "ansiBrightWhite",
        };

        // The hue of every colour of the escape sequences.
        //
        // The hues are the ones that the world agrees on: the red of the
        // errors, the green of what is right, the yellow of the warnings.
        // They are the baseline of the colours that a theme does not name,
        // and they are the only thing that a theme without colours of the
        // terminal can be built from.
        const double kHues[6] = { 0.0, 120.0, 45.0, 215.0, 300.0, 185.0 };

        // Looks a colour up in the colours of a theme.
        //
        // The name is the name of the reference editor. A theme that does not
        // have it has nothing to say about that part of the terminal.
        std::string colorOf(const std::map<std::string, std::string>& colors,
                            const std::string& name) {
            auto found = colors.find(name);
            if (found == colors.end()) return "";
            return found->second;
        }

        // Makes a colour of the terminal that can be read on the background.
        //
        // A colour that is too close to the background cannot be read. The
        // lightness of the colour is then pushed away from the background,
        // until the contrast is enough.
        Rgb readableOn(const Rgb& color, const Rgb& background, double wanted) {
            if (contrast(color, background) >= wanted) return color;
            const bool backgroundIsLight = luminance(background) > 0.5;
            Rgb out = color;
            for (int step = 0; step < 40; ++step) {
                if (backgroundIsLight) {
                    out.r *= 0.94;
                    out.g *= 0.94;
                    out.b *= 0.94;
                } else {
                    out.r = out.r + (1.0 - out.r) * 0.06;
                    out.g = out.g + (1.0 - out.g) * 0.06;
                    out.b = out.b + (1.0 - out.b) * 0.06;
                }
                if (contrast(out, background) >= wanted) return out;
            }
            return out;
        }

    } // namespace

    TerminalPalette buildTerminalPalette(
        const std::map<std::string, std::string>& colors,
        bool dark) {
        TerminalPalette palette;

        // The background and the words.
        //
        // The terminal asks the theme first. A theme that says nothing about
        // the terminal is taken from the editor: the terminal is a part of
        // the editor, and it is drawn in the colours of the editor.
        const Rgb fallbackBackground = dark
            ? Rgb{ 0.118, 0.118, 0.118, 1.0 }
            : Rgb{ 1.0, 1.0, 1.0, 1.0 };
        const Rgb fallbackForeground = dark
            ? Rgb{ 0.8, 0.8, 0.8, 1.0 }
            : Rgb{ 0.2, 0.2, 0.2, 1.0 };

        std::string backgroundText = colorOf(colors, "terminal.background");
        if (backgroundText.empty()) backgroundText = colorOf(colors, "editor.background");
        std::string foregroundText = colorOf(colors, "terminal.foreground");
        if (foregroundText.empty()) foregroundText = colorOf(colors, "editor.foreground");

        const Rgb background = parseColor(backgroundText, fallbackBackground);
        const Rgb foreground = parseColor(foregroundText, fallbackForeground);

        // The cursor.
        //
        // The cursor is the accent of the theme: it is the colour that the
        // theme uses to say "this is the thing that has the focus".
        std::string cursorText = colorOf(colors, "terminal.cursor");
        if (cursorText.empty()) cursorText = colorOf(colors, "editorCursor.foreground");
        if (cursorText.empty()) cursorText = colorOf(colors, "focusBorder");
        if (cursorText.empty()) cursorText = colorOf(colors, "button.background");
        const Rgb cursor = parseColor(cursorText, mix(foreground, background, 0.2));

        // The selection.
        //
        // The selection is the accent with a part of it: the words that are
        // chosen have to be readable, and the accent has to be seen.
        std::string selectionText = colorOf(colors, "terminal.selectionBackground");
        if (selectionText.empty()) selectionText = colorOf(colors, "editor.selectionBackground");
        Rgb selection = parseColor(selectionText, cursor);
        if (selectionText.empty()) {
            selection = withAlpha(cursor, 0.35);
        }

        // The border of the panel of the terminal.
        std::string borderText = colorOf(colors, "terminal.border");
        if (borderText.empty()) borderText = colorOf(colors, "panel.border");
        const Rgb border = parseColor(borderText, mix(foreground, background, 0.75));

        // The sixteen colours of the escape sequences.
        //
        // A theme that names them is obeyed. A theme that does not name them
        // gets the colours of the world, made to fit the background of the
        // theme: the same hues, with a lightness that the background of the
        // theme can carry.
        const double normalLightness = dark ? 0.62 : 0.38;
        const double brightLightness = dark ? 0.76 : 0.28;
        const double normalSaturation = dark ? 0.62 : 0.72;
        const double brightSaturation = dark ? 0.70 : 0.80;

        for (int index = 0; index < 16; ++index) {
            const std::string name = std::string("terminal.") + kAnsiNames[index];
            const std::string named = colorOf(colors, name);
            if (!named.empty()) {
                palette.ansi[index] = named;
                continue;
            }

            Rgb made;
            const bool bright = index >= 8;
            const int slot = index % 8;
            switch (slot) {
            case 0: // black
                // The dimmest of the four. On a dark theme it is a colour
                // between the background and the words, and on a light theme
                // it is a colour that is dark enough to be read.
                made = mix(foreground, background, dark ? 0.48 : 0.85);
                made = readableOn(made, background, bright ? 3.8 : 4.5);
                break;
            case 7: // white
                // The lightest of the four that may be read. On a light
                // theme the words of the theme are dark, so the white of
                // the theme is a colour that is still darker than its
                // background: a shell that writes in white is still read.
                made = mix(foreground, background,
                           bright ? (dark ? 0.0 : 0.40) : (dark ? 0.14 : 0.55));
                made = readableOn(made, background, 3.0);
                break;
            default: {
                const int hueIndex = slot - 1;
                const double hue = kHues[hueIndex];
                const double lightness = bright ? brightLightness : normalLightness;
                const double saturation = bright ? brightSaturation : normalSaturation;
                made = fromHsl(hue, saturation, lightness);
                // The colour has to be read on the background of the theme.
                made = readableOn(made, background, bright ? 5.0 : 3.5);
                break;
            }
            }
            palette.ansi[index] = writeColor(made);
        }

        palette.background = writeColor(background);
        palette.foreground = writeColor(foreground);
        palette.cursor = writeColor(cursor);
        // The letter under the cursor is drawn in the background of the
        // terminal, so that it can be read under the cursor itself.
        palette.cursorForeground = writeColor(background);
        palette.selectionBackground = writeColor(selection);
        palette.border = writeColor(border);
        return palette;
    }

    std::map<std::string, std::string> terminalPaletteVariables(
        const TerminalPalette& palette) {
        std::map<std::string, std::string> out;
        out["--vrutti-terminal-bg"] = palette.background;
        out["--vrutti-terminal-fg"] = palette.foreground;
        out["--vrutti-terminal-cursor"] = palette.cursor;
        out["--vrutti-terminal-cursor-fg"] = palette.cursorForeground;
        out["--vrutti-terminal-selection"] = palette.selectionBackground;
        out["--vrutti-terminal-border"] = palette.border;
        for (int index = 0; index < 16; ++index) {
            std::string name = "--vrutti-terminal-";
            for (const char* p = kAnsiNames[index]; *p; ++p) {
                if (*p >= 'A' && *p <= 'Z') {
                    name += '-';
                    name += (char)(*p - 'A' + 'a');
                } else {
                    name += *p;
                }
            }
            out[name] = palette.ansi[index];
        }
        return out;
    }

} // namespace vrutti::core::theme
