// The palette of the terminal of the editor.
//
// The terminal of the editor is drawn by the page, and the page needs a
// colour for every part of it: the background of the screen, the colour of
// the words, the colour of the cursor, the colour of the selection, and the
// sixteen colours of the escape sequences.
//
// The palette is built from the theme that the user has chosen. A theme that
// says nothing about the terminal still gets one: the colours of the editor
// are the baseline, and the colours of the terminal are made out of them, so
// that the terminal belongs to the theme instead of standing beside it.

#pragma once

#include <map>
#include <string>

namespace vrutti::core::theme {

    // The colours of one terminal.
    //
    // The names of the sixteen colours are the names of the escape
    // sequences: `ansiBlack` is the colour of the sequence `ESC[30m`, and
    // `ansiBrightBlack` is the colour of `ESC[90m`.
    struct TerminalPalette {
        std::string background;
        std::string foreground;
        std::string cursor;
        std::string cursorForeground;
        std::string selectionBackground;
        std::string border;

        // The sixteen colours, in the order of the escape sequences.
        std::string ansi[16];
    };

    // Builds the palette of the terminal out of the colours of a theme.
    //
    // The colours of the theme are the ones of its `colors` object, with the
    // names of the reference editor: `editor.background`, `terminal.ansiRed`
    // and so on. The colours that the theme does not name are made out of
    // the ones it does.
    //
    // The second argument says whether the theme is a dark one. A theme that
    // does not say is a dark one when its background is dark.
    TerminalPalette buildTerminalPalette(
        const std::map<std::string, std::string>& colors,
        bool dark);

    // The colour of the terminal in the form of the CSS variables of the
    // page: `--vrutti-terminal-ansi-red` and the like.
    std::map<std::string, std::string> terminalPaletteVariables(
        const TerminalPalette& palette);

} // namespace vrutti::core::theme
