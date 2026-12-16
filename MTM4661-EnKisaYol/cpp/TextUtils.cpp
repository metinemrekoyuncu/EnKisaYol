// TextUtils.cpp  —  4. Kişi
#include "TextUtils.h"

#include <algorithm>
#include <cctype>

namespace {

// UTF-8 -> kod noktaları. Geçersiz bayt görülürse olduğu gibi aktarılır.
std::vector<char32_t> decode(const std::string& s) {
    std::vector<char32_t> out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        int len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;
        if (len == 0 || i + len > s.size()) { out.push_back(c); ++i; continue; }
        char32_t cp = len == 1 ? c : len == 2 ? (c & 0x1F) : len == 3 ? (c & 0x0F) : (c & 0x07);
        bool ok = true;
        for (int k = 1; k < len; ++k) {
            unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if ((cc >> 6) != 0x2) { ok = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (!ok) { out.push_back(c); ++i; continue; }
        out.push_back(cp);
        i += len;
    }
    return out;
}

std::string encode(const std::vector<char32_t>& cps) {
    std::string out;
    for (char32_t cp : cps) {
        if (cp < 0x80) out += static_cast<char>(cp);
        else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    return out;
}

char32_t lowerTr(char32_t c) {
    if (c == U'I') return U'ı';                       // Türkçe: I -> ı
    if (c == U'İ') return U'i';                       // Türkçe: İ -> i
    if (c < 0x80) return static_cast<char32_t>(std::tolower(static_cast<int>(c)));
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 0x20;   // Ç Ö Ü Â Î Û ...
    if (c >= 0x100 && c <= 0x17F && c % 2 == 0 && c != 0x130) return c + 1; // Ğ Ş ...
    return c;
}

char32_t foldTr(char32_t c) {
    switch (c) {
        case U'ç': return U'c';  case U'ğ': return U'g';  case U'ı': return U'i';
        case U'ö': return U'o';  case U'ş': return U's';  case U'ü': return U'u';
        case U'â': return U'a';  case U'î': return U'i';  case U'û': return U'u';
        case U'é': return U'e';  case U'è': return U'e';  case U'ä': return U'a';
        default:   return c;
    }
}

} // namespace

namespace text {

std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

std::string toLowerTr(const std::string& s) {
    auto cps = decode(s);
    for (auto& c : cps) c = lowerTr(c);
    return encode(cps);
}

std::string foldKey(const std::string& s) {
    std::vector<char32_t> out;
    bool lastSpace = true;                 // baştaki boşlukları at
    for (char32_t c : decode(s)) {
        if (c == U' ' || c == U'\t' || c == U'\r' || c == U'\n') {
            if (!lastSpace) out.push_back(U' ');
            lastSpace = true;
            continue;
        }
        out.push_back(foldTr(lowerTr(c)));
        lastSpace = false;
    }
    if (!out.empty() && out.back() == U' ') out.pop_back();
    return encode(out);
}

size_t displayWidth(const std::string& s) {
    size_t w = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++w;   // devam baytlarını sayma
    return w;
}

std::string padRight(const std::string& s, size_t width) {
    size_t w = displayWidth(s);
    return w >= width ? s : s + std::string(width - w, ' ');
}

std::string padLeft(const std::string& s, size_t width) {
    size_t w = displayWidth(s);
    return w >= width ? s : std::string(width - w, ' ') + s;
}

int levenshtein(const std::string& a, const std::string& b) {
    auto x = decode(a), y = decode(b);
    std::vector<int> prev(y.size() + 1), cur(y.size() + 1);
    for (size_t j = 0; j <= y.size(); ++j) prev[j] = static_cast<int>(j);
    for (size_t i = 1; i <= x.size(); ++i) {
        cur[0] = static_cast<int>(i);
        for (size_t j = 1; j <= y.size(); ++j)
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1,
                               prev[j - 1] + (x[i - 1] == y[j - 1] ? 0 : 1)});
        std::swap(prev, cur);
    }
    return prev[y.size()];
}

} // namespace text
