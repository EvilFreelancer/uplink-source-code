#pragma once

#include <string>

namespace Localization {
    void DisableRussian();
    bool RussianAvailable();
    void SetRussian(bool enabled);
    bool IsRussian();
    // Translate presentation text only. Saves, commands and button IDs stay in English.
    std::string Display(const char *text);
    std::wstring Glyphs(const std::string &text);
    std::string Reveal(const char *target, size_t visibleBytes);
}
