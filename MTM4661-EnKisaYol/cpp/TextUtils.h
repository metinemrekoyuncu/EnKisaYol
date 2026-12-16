// ============================================================================
// TextUtils.h  —  UTF-8 / Türkçe metin yardımcıları (4. Kişi)
//
// std::tolower yalnızca ASCII ile çalışır; "İSTANBUL" veya "ÇANAKKALE"
// gibi girişleri doğru küçültemez. Bu yüzden UTF-8 metin kod noktalarına
// (code point) çözülüp Türkçe kurallarına göre işlenir.
// ============================================================================
#pragma once
#include <string>
#include <vector>

namespace text {

std::string trim(const std::string& s);

// Türkçe kurallarla küçük harfe çevirir: İ->i, I->ı, Ç->ç, Ğ->ğ, Ö->ö, Ş->ş, Ü->ü
std::string toLowerTr(const std::string& s);

// Karşılaştırma anahtarı: küçük harf + Türkçe karakterleri ASCII'ye indirger
// + boşlukları sadeleştirir.  "  İSTANBUL " , "istanbul", "Istanbul" -> "istanbul"
//                              "ÇANAKKALE", "canakkale"              -> "canakkale"
std::string foldKey(const std::string& s);

// Ekranda kaplayacağı karakter sayısı (UTF-8 bayt sayısı değil!)
size_t displayWidth(const std::string& s);
std::string padRight(const std::string& s, size_t width);
std::string padLeft(const std::string& s, size_t width);

// İki metin arasındaki düzenleme uzaklığı (öneri sistemi için)
int levenshtein(const std::string& a, const std::string& b);

} // namespace text
