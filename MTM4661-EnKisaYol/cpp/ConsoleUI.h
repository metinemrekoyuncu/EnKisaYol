// ============================================================================
// ConsoleUI.h  —  4. Aşama: Kullanıcı Arayüzü (UI / UX)
//
// Görevleri (mimari şemadaki Aşama 4):
//   1) Kullanıcıdan algoritmayı, başlangıç/hedef şehri, uğranacak ara
//      durakları, atlanacak (engelli) şehirleri ve kapalı yolları alır.
//   2) Girdileri doğrular ve 3. Aşamanın beklediği RouteRequest'e çevirir.
//      Şehir adları büyük/küçük harf ve Türkçe karakter duyarsız eşlenir
//      ("istanbul", "ISTANBUL" -> "İstanbul"); 3. Aşamaya her zaman veri
//      dosyasındaki doğru yazım gönderilir.
//   3) 3. Aşamadan dönen RouteResponse'u okunaklı biçimde gösterir:
//      güzergah tablosu, etaplar, performans metrikleri, karşılaştırma ve
//      ölçeklenebilirlik tabloları.
//
// Giriş/çıkış akışları dışarıdan verilebildiği için otomatik test edilebilir.
// ============================================================================
#pragma once
#include <iostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Graph.h"
#include "RouteManager.h"

class ConsoleUI {
public:
    explicit ConsoleUI(const Graph& graph, std::istream& in = std::cin,
                       std::ostream& out = std::cout);

    // ---- Şehir arama / doğrulama -----------------------------------------
    int findCity(const std::string& input) const;            // yoksa -1
    std::vector<std::string> suggest(const std::string& input, size_t maxCount = 3) const;

    // ---- Kullanıcıdan girdi alma -----------------------------------------
    bool readLine(const std::string& prompt, std::string& line);   // false: girdi bitti
    // Geçerli şehir girilene kadar sorar. Boş Enter -> -1
    int askCity(const std::string& prompt, const std::string& emptyHint = "iptal: boş Enter");
    int askInt(const std::string& prompt, int minVal, int maxVal, int defaultVal);
    bool askYesNo(const std::string& prompt, bool defaultVal);
    Algorithm askAlgorithm(Algorithm defaultAlgo);
    std::vector<int> askIntList(const std::string& prompt, const std::vector<int>& defaults,
                                int minVal, int maxVal);

    // Rota sihirbazı: tüm parametreleri sorar ve RouteRequest'i doldurur.
    // Kullanıcı iptal ederse false döner.
    bool askRouteRequest(RouteRequest& request);

    bool inputClosed() const { return closed_; }

    // ---- Çıktı -----------------------------------------------------------
    void printBanner(const std::string& dataFile) const;
    void printMenu() const;
    void printRequestSummary(const RouteRequest& r, bool showAlgorithm = true) const;
    void printResponse(const RouteResponse& r) const;
    void printComparison(const RouteResponse& dijkstra, const RouteResponse& aStar) const;
    void printScalability(const std::vector<ScalabilityResult>& rows) const;
    void printCityList(const std::string& filter, size_t limit = 100) const;
    void printGraphInfo(const std::string& dataFile) const;

    void info(const std::string& msg) const  { out_ << "  " << msg << "\n"; }
    void error(const std::string& msg) const { out_ << "  [!] " << msg << "\n"; }

    // Yardımcılar (testlerde de kullanılır)
    std::string routeLine(const std::vector<int>& pathIds) const;   // kümülatif km'li güzergah
    static std::string algorithmName(Algorithm a);
    static std::string formatKm(double km);
    static std::string formatDuration(double ms);

private:
    const Graph& graph_;
    std::istream& in_;
    std::ostream& out_;
    bool closed_ = false;
    std::unordered_map<std::string, int> index_;   // foldKey(şehir adı) -> ID

    void buildIndex();
    void line() const;
};
