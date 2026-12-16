// ============================================================================
// ConsoleIO.h  —  4. Aşama: Windows/Linux konsolunda UTF-8 giriş-çıkış
//
// Windows konsolu varsayılan olarak Türkçe karakterleri (İ, ş, ğ ...) UTF-8
// olarak okuyamaz; std::cin ile "İstanbul" yazılırsa bozuk baytlar gelir.
// Bu yüzden Windows'ta konsol satırı ReadConsoleW ile (UTF-16) okunup
// UTF-8'e çevrilir. Böylece kullanıcının yazdığı isim, UTF-8 CSV dosyasındaki
// isimle birebir eşleşir. Girdi dosyadan/yönlendirmeden geliyorsa normal
// std::getline kullanılır (otomatik testler bu yolu kullanır).
// ============================================================================
#pragma once
#include <istream>
#include <string>

namespace io {

// Konsolu UTF-8 çıktı/girdi için hazırlar (Windows'ta SetConsoleOutputCP).
void setupConsole();

// Bir satır okur (sonundaki \r\n temizlenir). Girdi bittiyse (Ctrl+Z/Ctrl+D) false.
bool readLine(std::istream& in, std::string& out);

} // namespace io
