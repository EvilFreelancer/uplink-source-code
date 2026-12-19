#include "localization.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace Localization {
namespace {
bool russian = false;
bool available = true;
struct Entry { const char *english, *translation; };
const Entry entries[] = {
#include "ru/menu.inc"
#include "ru/world.inc"
#include "ru/story.inc"
#include "ru/local.inc"
#include "ru/contracts.inc"
#include "ru/remote.inc"
#include "ru/tasks.inc"
};

// The original game saves formatted messages, not the format and arguments.
// Split a template into literal spans and capture fields without evaluating it.
struct Pattern {
    std::vector<std::string> spans;
    std::string types;

    explicit Pattern(const char *source) : spans(1) {
        for (const char *p = source; *p; ++p) {
            if (*p == '%' && p[1] == '%') {
                ++p;
            } else if (*p == '%') {
                const char *end = p + 1 + strspn(p + 1, "-+0.123456789hl");
                if (*end && strchr("sdiufgc", *end)) {
                    types += *end;
                    spans.emplace_back();
                    p = end;
                    continue;
                }
            }
            spans.back() += *p;
        }
    }
};

struct Template {
    Pattern from, to;
    bool equipment, reply;
    std::vector<bool> translatedFields;
    explicit Template(const Entry &entry) : from(entry.english), to(entry.translation),
        equipment(from.spans.front().find("Unfortunately, your new gateway") == 0),
        reply(from.spans.front() == "I have completed the following mission:\n") {
        // Only localize fields known to contain UI text, never names, codes or addresses.
        for (size_t i = 0; i < from.types.size(); ++i) {
            const std::string &before = from.spans[i];
            translatedFields.push_back(reply || equipment ||
                (i == 4 && !strcmp(entry.english, "%.2d:%.2d.%.2d, %d %s %d")) ||
                (i == 0 && !strcmp(entry.english, "'%s', From '%s'")) ||
                before == "RE your email\n'" || before == "Uplink rating : " || before == "\nNeuromancer   : " ||
                before.find("\nRating: ") != std::string::npos || before.find("Your rating is now ") != std::string::npos ||
                before.find("Your new rating is ") != std::string::npos);
        }
    }

    bool match(const std::string &text, std::string &result) const {
        const auto &parts = from.spans;
        if (text.compare(0, parts.front().size(), parts.front()) != 0) return false;
        if (text.size() < parts.back().size() ||
            text.compare(text.size() - parts.back().size(), parts.back().size(), parts.back()) != 0) return false;
        size_t pos = parts.front().size();
        std::string out = to.spans.front();
        for (size_t i = 0; i < from.types.size(); ++i) {
            const std::string &next = parts[i + 1];
            size_t end;
            if (from.types[i] == 's') {
                end = i + 1 == from.types.size() ? text.size() - next.size() : text.find(next, pos);
                if (end == std::string::npos || end < pos || (!equipment && !reply && text.find('\n', pos) < end)) return false;
            } else if (from.types[i] == 'c') {
                if (pos == text.size()) return false;
                end = pos + 1;
            } else {
                end = pos + strspn(text.c_str() + pos, " ");
                if (text[end] == '-' || text[end] == '+') ++end;
                end += strspn(text.c_str() + end, "0123456789");
                if ((from.types[i] == 'f' || from.types[i] == 'g') && text[end] == '.')
                    end += 1 + strspn(text.c_str() + end + 1, "0123456789");
                while (end > pos && text[end - 1] == ' ') --end;
                if (end == pos || !isdigit(static_cast<unsigned char>(text[end - 1]))) return false;
            }
            if (text.compare(end, next.size(), next) != 0) return false;
            if (translatedFields[i])
                out += Display(text.substr(pos, end - pos).c_str());
            else out.append(text, pos, end - pos);
            out += to.spans[i + 1];
            pos = end + next.size();
        }
        if (pos != text.size()) return false;
        result.swap(out);
        return true;
    }
};

struct Catalog {
    std::unordered_map<std::string, std::string> exact;
    std::vector<Template> formats;

    Catalog() {
        for (const Entry &entry : entries) {
            if (!exact.emplace(entry.english, entry.translation).second) continue;
            if (!strchr(entry.english, '%')) continue;
            Template format(entry);
            if (format.from.types.empty() || format.from.types != format.to.types) continue;
            // Avoid matching arbitrary user names, IPs or purely numeric strings.
            if (!strncmp(entry.english, "%.2d:", 5) || std::any_of(format.from.spans.begin(), format.from.spans.end(), [](const std::string &s) {
                    return s.find_first_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") != std::string::npos;
                })) formats.push_back(format);
        }
        std::stable_sort(formats.begin(), formats.end(), [](const Template &a, const Template &b) {
            return a.from.spans.front().size() + a.from.spans.back().size() >
                   b.from.spans.front().size() + b.from.spans.back().size();
        });
    }

    bool lookup(const std::string &text, std::string &result) const {
        auto it = exact.find(text);
        if (it != exact.end()) {
            result = it->second;
            return true;
        }
        if (text.size() < 3) return false;
        for (const auto &format : formats)
            if (format.match(text, result)) return true;
        return false;
    }
};
} // namespace

void DisableRussian() { available = russian = false; }
bool RussianAvailable() { return available; }
void SetRussian(bool enabled) { russian = enabled && available; }
bool IsRussian() { return russian; }

std::string Display(const char *text) {
    if (!text || !*text) return {};
    // The original raid notification names the sender instead of the target.
    // Correct its subject in the inbox, tooltip and reply, including old saves.
    if (!strcmp(text, "Arunmor has been busted")) text = "ARC has been busted";
    else if (!strcmp(text, "Subject : Arunmor has been busted")) text = "Subject : ARC has been busted";
    else if (!strcmp(text, "'Arunmor has been busted', From 'internal@Arunmor.net'"))
        text = "'ARC has been busted', From 'internal@Arunmor.net'";
    else if (!strcmp(text, "RE your email\n'Arunmor has been busted'\n\n"))
        text = "RE your email\n'ARC has been busted'\n\n";
    if (!russian) return text;
    if (!strpbrk(text, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") && !strchr(text, ':')) return text;
    static const Catalog catalog;
    std::string source(text), result;
    // Separate the mail envelope from its payload before matching multiline bodies.
    for (const char *prefix : {"Subject : ", "Date : "}) {
        size_t length = strlen(prefix);
        if (!source.compare(0, length, prefix)) {
            size_t pos = 0;
            while (!source.compare(pos, length, prefix)) pos += length;
            return std::string(prefix[0] == 'S' ? "Тема: " : "Дата: ") + Display(text + pos);
        }
    }
    for (const char *marker : {"\n\nLinks included : \n", "\n\nCodes included : \n", "\n\nData included : \n"}) {
        const size_t pos = source.find(marker);
        if (pos != std::string::npos && pos > 0)
            return Display(source.substr(0, pos).c_str()) + "\n\n" + Display(text + pos + 2);
    }
    if (catalog.lookup(source, result)) return result;
    // Contract forms and mail may contain several independently generated lines.
    if (source.find('\n') == std::string::npos) return source;
    const size_t paragraph = source.find("\n\n");
    if (paragraph != std::string::npos) {
        size_t start = 0;
        while (start < source.size()) {
            const size_t end = source.find("\n\n", start);
            result += Display(source.substr(start, end - start).c_str());
            if (end == std::string::npos) break;
            result += "\n\n";
            start = end + 2;
        }
        return result;
    }
    size_t start = 0;
    while (start < source.size()) {
        const size_t end = source.find('\n', start);
        const std::string line = source.substr(start, end - start);
        std::string translated;
        if (end != std::string::npos && catalog.lookup(line + '\n', translated)) result += translated;
        else {
            result += catalog.lookup(line, translated) ? translated : line;
            if (end != std::string::npos) result += '\n';
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return result;
}

std::wstring Glyphs(const std::string &text) {
    // Keep legacy single-byte Latin-1 profile data readable alongside UTF-8 labels.
    std::wstring result;
    for (size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = text[i];
        unsigned n = c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : 0;
        unsigned code = n == 1 ? c & 31 : c & 15;
        bool valid = n && i + n < text.size();
        for (unsigned j = 1; valid && j <= n; ++j) {
            valid = (text[i+j] & 0xc0) == 0x80;
            code = (code << 6) | (text[i+j] & 63);
        }
        if (valid && (n != 2 || code >= 0x800) && (code < 0xd800 || code > 0xdfff)) {
            result += static_cast<wchar_t>(code);
            i += n;
        } else result += c;
    }
    return result;
}

std::string Reveal(const char *target, size_t visibleBytes) {
    std::string caption = Display(target);
    const size_t total = strlen(target);
    if (visibleBytes < total) {
        size_t end = visibleBytes * caption.size() / total;
        while (end && (caption[end] & 0xc0) == 0x80) --end;
        caption.resize(end);
    }
    return caption;
}
} // namespace Localization
