// ConsoleUI.cpp — 4. Aşama: Kullanıcı Arayüzü
#include "ConsoleUI.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

#include "ConsoleIO.h"
#include "TextUtils.h"

using text::padLeft;
using text::padRight;

namespace {

std::string fmtFixed(double v, int prec) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(prec) << v;
    return o.str();
}

bool contains(const std::vector<int>& v, int x) {
    return std::find(v.begin(), v.end(), x) != v.end();
}

} // namespace

ConsoleUI::ConsoleUI(const Graph& graph, std::istream& in, std::ostream& out)
    : graph_(graph), in_(in), out_(out) {
    buildIndex();
}

void ConsoleUI::buildIndex() {
    index_.clear();
    index_.reserve(static_cast<size_t>(graph_.getCityCount()));
    for (int i = 0; i < graph_.getCityCount(); ++i)
        index_.emplace(text::foldKey(graph_.getCityName(i)), i);   // ilk gelen kazanır
}

void ConsoleUI::line() const {
    out_ << "  ------------------------------------------------------------------\n";
}

// ============================================================================
// Biçimlendirme yardımcıları
// ============================================================================
std::string ConsoleUI::algorithmName(Algorithm a) {
    return a == Algorithm::AStar ? "A* (ALT)" : "Dijkstra";
}

std::string ConsoleUI::formatKm(double km) {
    if (!std::isfinite(km)) return "-";
    return km == std::floor(km) ? fmtFixed(km, 0) : fmtFixed(km, 1);
}

std::string ConsoleUI::formatDuration(double ms) {
    if (ms < 1.0) return fmtFixed(ms * 1000.0, 2) + " µs";
    if (ms < 1000.0) return fmtFixed(ms, 3) + " ms";
    return fmtFixed(ms / 1000.0, 3) + " s";
}

// ============================================================================
// Şehir arama
// ============================================================================
int ConsoleUI::findCity(const std::string& input) const {
    const std::string trimmed = text::trim(input);
    if (trimmed.empty()) return -1;
    int exact = graph_.getCityId(trimmed);                 // birebir yazım öncelikli
    if (exact != Graph::INVALID_ID) return exact;
    auto it = index_.find(text::foldKey(trimmed));         // harf/Türkçe karakter duyarsız
    return it == index_.end() ? -1 : it->second;
}

std::vector<std::string> ConsoleUI::suggest(const std::string& input, size_t maxCount) const {
    const std::string key = text::foldKey(input);
    if (key.empty()) return {};
    const int limit = std::max(2, static_cast<int>(text::displayWidth(key)) / 3);

    std::vector<std::pair<int, std::string>> cands;   // (puan, şehir adı)
    for (const auto& kv : index_) {
        int score;
        if (kv.first.rfind(key, 0) == 0) score = 0;                 // ön ek: "esk" -> Eskişehir
        else {
            score = text::levenshtein(key, kv.first);               // yazım hatası: "ankra"
            if (score > limit) continue;
        }
        cands.emplace_back(score, graph_.getCityName(kv.second));
    }
    std::sort(cands.begin(), cands.end());
    std::vector<std::string> outList;
    for (size_t i = 0; i < cands.size() && i < maxCount; ++i) outList.push_back(cands[i].second);
    return outList;
}

// ============================================================================
// Girdi alma
// ============================================================================
bool ConsoleUI::readLine(const std::string& prompt, std::string& lineOut) {
    if (closed_) return false;
    out_ << prompt << std::flush;
    if (!io::readLine(in_, lineOut)) {
        closed_ = true;
        out_ << "\n";
        lineOut.clear();
        return false;
    }
    lineOut = text::trim(lineOut);
    return true;
}

int ConsoleUI::askCity(const std::string& prompt, const std::string& emptyHint) {
    std::string s;
    while (readLine("  " + prompt + " (" + emptyHint + "): ", s)) {
        if (s.empty()) return -1;
        int id = findCity(s);
        if (id >= 0) {
            if (graph_.getCityName(id) != s) info("  -> " + graph_.getCityName(id));
            return id;
        }
        std::string msg = "'" + s + "' adında bir şehir yok.";
        auto sug = suggest(s);
        if (!sug.empty()) {
            msg += " Bunu mu demek istediniz: ";
            for (size_t i = 0; i < sug.size(); ++i) msg += (i ? ", " : "") + sug[i];
            msg += "?";
        } else {
            msg += " (Şehir listesi için ana menüde 5'i seçin.)";
        }
        error(msg);
    }
    return -1;
}

int ConsoleUI::askInt(const std::string& prompt, int minVal, int maxVal, int defaultVal) {
    std::string s;
    while (readLine(prompt, s)) {
        if (s.empty()) return defaultVal;
        try {
            size_t pos = 0;
            int v = std::stoi(s, &pos);
            if (pos == s.size() && v >= minVal && v <= maxVal) return v;
        } catch (...) {}
        error("Lütfen " + std::to_string(minVal) + " ile " + std::to_string(maxVal) +
              " arasında bir sayı girin.");
    }
    return defaultVal;
}

bool ConsoleUI::askYesNo(const std::string& prompt, bool defaultVal) {
    std::string s;
    while (readLine(prompt + (defaultVal ? " (E/h): " : " (e/H): "), s)) {
        if (s.empty()) return defaultVal;
        std::string k = text::foldKey(s);
        if (k == "e" || k == "evet" || k == "y") return true;
        if (k == "h" || k == "hayir" || k == "n") return false;
        error("Lütfen 'e' veya 'h' girin.");
    }
    return defaultVal;
}

Algorithm ConsoleUI::askAlgorithm(Algorithm defaultAlgo) {
    out_ << "\n  Algoritma:  1) Dijkstra   2) A* (ALT, landmark tabanlı)\n";
    int def = defaultAlgo == Algorithm::AStar ? 2 : 1;
    int c = askInt("  Seçiminiz [" + std::to_string(def) + "]: ", 1, 2, def);
    return c == 2 ? Algorithm::AStar : Algorithm::Dijkstra;
}

std::vector<int> ConsoleUI::askIntList(const std::string& prompt, const std::vector<int>& defaults,
                                       int minVal, int maxVal) {
    std::string def;
    for (size_t i = 0; i < defaults.size(); ++i) def += (i ? "," : "") + std::to_string(defaults[i]);
    std::string s;
    while (readLine(prompt + " [" + def + "]: ", s)) {
        if (s.empty()) return defaults;
        std::vector<int> values;
        std::string token;
        bool ok = true;
        std::stringstream ss(s);
        while (std::getline(ss, token, ',')) {
            token = text::trim(token);
            if (token.empty()) continue;
            try {
                size_t pos = 0;
                int v = std::stoi(token, &pos);
                if (pos != token.size() || v < minVal || v > maxVal) { ok = false; break; }
                values.push_back(v);
            } catch (...) { ok = false; break; }
        }
        if (ok && !values.empty()) return values;
        error("Virgülle ayrılmış, " + std::to_string(minVal) + "-" + std::to_string(maxVal) +
              " arası sayılar girin (örn. 100,1000,5000).");
    }
    return defaults;
}

// ============================================================================
// Rota sihirbazı -> RouteRequest
// ============================================================================
bool ConsoleUI::askRouteRequest(RouteRequest& req) {
    out_ << "\n  === ROTA PLANLA ===  (her adımda boş Enter ile geçebilir/iptal edebilirsiniz)\n";
    req = RouteRequest{};

    // 1) Algoritma
    req.algorithm = askAlgorithm(Algorithm::Dijkstra);
    if (closed_) return false;

    // 2) Başlangıç ve hedef
    out_ << "\n";
    int start = askCity("Başlangıç şehri");
    if (start < 0) return false;
    int end = askCity("Hedef şehir");
    if (end < 0) return false;

    // 3) Uğranacak ara duraklar (sıralı)
    std::vector<int> via;
    if (askYesNo("\n  Uğramak istediğiniz ara durak var mı?", false)) {
        while (true) {
            int v = askCity("Ara durak " + std::to_string(via.size() + 1), "bitirmek için boş Enter");
            if (v < 0) break;
            if (v == start || v == end) { error("Başlangıç/hedef şehir ara durak olamaz."); continue; }
            if (!via.empty() && via.back() == v) { error("Aynı şehir arka arkaya eklenemez."); continue; }
            via.push_back(v);
        }
    }

    // 4) Atlanacak (engelli) şehirler
    std::vector<int> blocked;
    if (closed_) return false;
    if (askYesNo("  Geçmek istemediğiniz (engelli) şehir var mı?", false)) {
        while (true) {
            int b = askCity("Atlanacak şehir " + std::to_string(blocked.size() + 1),
                            "bitirmek için boş Enter");
            if (b < 0) break;
            if (b == start || b == end) { error("Başlangıç/hedef şehir atlanamaz."); continue; }
            if (contains(via, b)) { error(graph_.getCityName(b) + " ara durak olarak seçili, atlanamaz."); continue; }
            if (contains(blocked, b)) { error("Bu şehir zaten listede."); continue; }
            blocked.push_back(b);
        }
    }

    // 5) Kapalı yollar
    std::vector<std::pair<int, int>> roads;
    if (closed_) return false;
    if (askYesNo("  Kapalı yol var mı?", false)) {
        while (true) {
            out_ << "  Kapalı yol " << roads.size() + 1 << ":\n";
            int a = askCity("  1. şehir", "bitirmek için boş Enter");
            if (a < 0) break;
            int b = askCity("  2. şehir");
            if (b < 0) break;
            if (a == b) { error("İki farklı şehir girin."); continue; }
            if (graph_.getEdgeWeight(a, b) < 0 && graph_.getEdgeWeight(b, a) < 0) {
                error(graph_.getCityName(a) + " ile " + graph_.getCityName(b) +
                      " arasında doğrudan yol yok.");
                continue;
            }
            bool dup = false;
            for (const auto& r : roads)
                if ((r.first == a && r.second == b) || (r.first == b && r.second == a)) dup = true;
            if (dup) { error("Bu yol zaten listede."); continue; }
            roads.emplace_back(a, b);
            info("-> " + graph_.getCityName(a) + " - " + graph_.getCityName(b) + " kapatıldı.");
        }
    }
    if (closed_) return false;

    // 6) Ölçüm tekrar sayısı
    req.benchmarkIterations = askInt("  Performans ölçümü tekrar sayısı [100]: ", 1, 100000, 100);

    // Doğrulanmış ID'leri, 3. Aşamanın beklediği doğru yazımlı isimlere çevir
    req.startCity = graph_.getCityName(start);
    req.endCity = graph_.getCityName(end);
    for (int v : via) req.viaCities.push_back(graph_.getCityName(v));
    for (int b : blocked) req.blockedCities.push_back(graph_.getCityName(b));
    for (const auto& r : roads)
        req.blockedRoads.emplace_back(graph_.getCityName(r.first), graph_.getCityName(r.second));
    return !closed_;
}

// ============================================================================
// Çıktı
// ============================================================================
void ConsoleUI::printBanner(const std::string& dataFile) const {
    out_ << "\n  ==================================================================\n"
         << "       ŞEHİRLER ARASI EN KISA YOL  —  Dijkstra / A* (C++)\n"
         << "  ==================================================================\n"
         << "  Veri: " << dataFile << "  |  " << graph_.getCityCount() << " şehir, "
         << graph_.getEdgeCount() << " yol\n";
    const LoadReport& rep = graph_.getLastLoadReport();
    if (rep.skipped > 0) {
        error(std::to_string(rep.skipped) + " hatalı satır atlandı:");
        for (const auto& w : rep.warnings) out_ << "      " << w << "\n";
    }
}

void ConsoleUI::printMenu() const {
    out_ << "\n  1) Rota planla                    4) Ölçeklenebilirlik analizi\n"
         << "  2) Son rotayı tekrar göster        5) Şehirleri listele\n"
         << "  3) Dijkstra ile A*'ı karşılaştır   6) Graf bilgisi / başka dosya yükle\n"
         << "  0) Çıkış\n";
}

void ConsoleUI::printRequestSummary(const RouteRequest& r, bool showAlgorithm) const {
    out_ << "\n  Gönderilen istek: " << r.startCity << " -> " << r.endCity
         << (showAlgorithm ? "  |  " + algorithmName(r.algorithm) : std::string())
         << "  |  " << r.benchmarkIterations << " tekrar\n";
    auto join = [](const std::vector<std::string>& v) {
        std::string s;
        for (size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i];
        return s;
    };
    if (!r.viaCities.empty())     out_ << "  Ara duraklar     : " << join(r.viaCities) << "\n";
    if (!r.blockedCities.empty()) out_ << "  Atlanan şehirler : " << join(r.blockedCities) << "\n";
    if (!r.blockedRoads.empty()) {
        out_ << "  Kapalı yollar    : ";
        for (size_t i = 0; i < r.blockedRoads.size(); ++i)
            out_ << (i ? ", " : "") << r.blockedRoads[i].first << " - " << r.blockedRoads[i].second;
        out_ << "\n";
    }
}

std::string ConsoleUI::routeLine(const std::vector<int>& p) const {
    if (p.empty()) return "";
    std::string s = graph_.getCityName(p[0]);
    double cum = 0;
    for (size_t i = 1; i < p.size(); ++i) {
        cum += std::max(0.0, graph_.getEdgeWeight(p[i - 1], p[i]));
        s += " -> " + graph_.getCityName(p[i]) + " (" + formatKm(cum) + " km)";
    }
    return s;
}

void ConsoleUI::printResponse(const RouteResponse& r) const {
    out_ << "\n  ROTA SONUCU  —  " << algorithmName(r.usedAlgorithm) << "\n";
    line();
    if (!r.found) {
        error("Rota bulunamadı. " + r.errorMessage);
        out_ << "  (Atlanan şehirleri veya kapalı yolları azaltmayı deneyin.)\n";
        return;
    }
    const auto& p = r.pathIds;
    if (p.size() <= 1) {
        info("Başlangıç ve hedef aynı şehir (0 km).");
    } else {
        size_t w = 7;
        for (int id : p) w = std::max(w, text::displayWidth(graph_.getCityName(id)));
        w = std::min<size_t>(w, 24);
        out_ << "  " << padLeft("Adım", 4) << "  " << padRight("Nereden", w) << "  "
             << padRight("Nereye", w) << "  " << padLeft("Mesafe", 9) << "  "
             << padLeft("Toplam", 10) << "\n";
        line();
        double cum = 0;
        for (size_t i = 1; i < p.size(); ++i) {
            double leg = graph_.getEdgeWeight(p[i - 1], p[i]);
            cum += std::max(0.0, leg);
            out_ << "  " << padLeft(std::to_string(i), 4) << "  "
                 << padRight(graph_.getCityName(p[i - 1]), w) << "  "
                 << padRight(graph_.getCityName(p[i]), w) << "  "
                 << padLeft(formatKm(leg) + " km", 9) << "  "
                 << padLeft(formatKm(cum) + " km", 10) << "\n";
        }
        line();
        out_ << "  Güzergah : " << routeLine(p) << "\n";
    }
    out_ << "  Toplam   : " << formatKm(r.totalDistance) << " km, "
         << (p.empty() ? 0 : p.size() - 1) << " yol, "
         << r.visitedNodesCount << " düğüm ziyaret edildi\n";

    if (r.isMultiStage) {
        out_ << "\n  Ara duraklı rota " << r.legs.size() << " aşamada hesaplandı:\n";
        for (size_t i = 0; i < r.legs.size(); ++i) {
            const RouteLeg& leg = r.legs[i];
            out_ << "    " << (i + 1) << ". " << padRight(leg.fromCity + " -> " + leg.toCity, 30)
                 << padLeft(formatKm(leg.result.totalDistance) + " km", 10) << "   "
                 << leg.result.visitedNodesCount << " düğüm\n";
        }
    }

    const PerformanceMetrics& m = r.metrics;
    out_ << "\n  PERFORMANS (" << m.iterations << " tekrar ortalaması)\n";
    line();
    out_ << "  Çalışma süresi   : " << formatDuration(m.executionTimeMs)
         << "   (toplam " << formatDuration(m.totalBatchTimeMs) << ")\n"
         << "  CPU süresi       : " << formatDuration(m.cpuTimeMs)
         << "   (kullanım %" << fmtFixed(m.cpuUsagePercent, 1) << ")\n"
         << "  Algoritma belleği: " << fmtFixed(m.algorithmMemoryKB, 2) << " KB\n"
         << "  Süreç tepe RAM   : " << fmtFixed(m.processPeakMemoryKB, 0) << " KB\n"
         << "  Graf boyutu      : " << m.graphCityCount << " şehir, " << m.graphEdgeCount << " yol\n"
         << "  Derleme süresi   : "
         << (m.compilationTimeMs >= 0 ? fmtFixed(m.compilationTimeMs, 0) + " ms" : m.compilationTimeNote)
         << "\n";
    if (m.iterations < 20)
        out_ << "  Not: Kısa sürelerde güvenilir ölçüm için tekrar sayısını artırın (>= 100).\n";
}

void ConsoleUI::printComparison(const RouteResponse& d, const RouteResponse& a) const {
    out_ << "\n  KARŞILAŞTIRMA: Dijkstra  vs  A* (ALT)\n";
    line();
    auto row = [&](const std::string& name, const std::string& x, const std::string& y) {
        out_ << "  " << padRight(name, 22) << padLeft(x, 18) << padLeft(y, 18) << "\n";
    };
    row("Metrik", "Dijkstra", "A* (ALT)");
    line();
    row("Rota bulundu", d.found ? "evet" : "hayır", a.found ? "evet" : "hayır");
    row("Toplam mesafe", formatKm(d.totalDistance) + " km", formatKm(a.totalDistance) + " km");
    row("Ziyaret edilen düğüm", std::to_string(d.visitedNodesCount), std::to_string(a.visitedNodesCount));
    row("Çalışma süresi", formatDuration(d.metrics.executionTimeMs), formatDuration(a.metrics.executionTimeMs));
    row("CPU süresi", formatDuration(d.metrics.cpuTimeMs), formatDuration(a.metrics.cpuTimeMs));
    row("Algoritma belleği", fmtFixed(d.metrics.algorithmMemoryKB, 2) + " KB",
        fmtFixed(a.metrics.algorithmMemoryKB, 2) + " KB");
    line();
    if (d.found && a.found) {
        bool sameKm = std::fabs(d.totalDistance - a.totalDistance) < 1e-6;
        out_ << "  Mesafe: " << (sameKm ? "Aynı en kısa mesafe bulundu (A* doğru çalışıyor)."
                                        : "FARKLI! A* sezgiseli kontrol edilmeli.") << "\n";
        if (d.pathIds != a.pathIds && sameKm)
            out_ << "  Not: Aynı uzunlukta farklı bir güzergah seçildi (eşit maliyetli yollar).\n";
        if (a.visitedNodesCount > 0 && d.visitedNodesCount > a.visitedNodesCount)
            out_ << "  A*, Dijkstra'ya göre " << fmtFixed(double(d.visitedNodesCount) / a.visitedNodesCount, 1)
                 << " kat daha az düğüm ziyaret etti.\n";
        if (a.metrics.executionTimeMs > 0 && d.metrics.executionTimeMs > 0) {
            double ratio = d.metrics.executionTimeMs / a.metrics.executionTimeMs;
            out_ << "  Süre: A* " << (ratio >= 1 ? fmtFixed(ratio, 2) + " kat daha hızlı."
                                                 : fmtFixed(1 / ratio, 2) + " kat daha yavaş.") << "\n";
        }
    }
}

void ConsoleUI::printScalability(const std::vector<ScalabilityResult>& rows) const {
    out_ << "\n  ÖLÇEKLENEBİLİRLİK ANALİZİ\n";
    line();
    out_ << "  " << padLeft("Şehir", 8) << padLeft("Yol", 9) << "  " << padRight("Algoritma", 10)
         << padLeft("Süre", 13) << padLeft("Bellek (KB)", 13) << padLeft("CPU %", 8)
         << padLeft("Ziyaret", 9) << "\n";
    line();
    for (const auto& r : rows) {
        out_ << "  " << padLeft(std::to_string(r.cityCount), 8)
             << padLeft(std::to_string(r.edgeCount), 9) << "  "
             << padRight(algorithmName(r.algorithm), 10)
             << padLeft(formatDuration(r.executionTimeMs), 13)
             << padLeft(fmtFixed(r.algorithmMemoryKB, 1), 13)
             << padLeft(fmtFixed(r.cpuUsagePercent, 1), 8)
             << padLeft(std::to_string(r.visitedNodesCount), 9) << "\n";
    }
    if (rows.empty()) error("Sonuç üretilemedi.");
}

void ConsoleUI::printCityList(const std::string& filter, size_t limit) const {
    const std::string key = text::foldKey(filter);
    std::vector<std::string> names;
    for (const auto& n : graph_.getCityNames())
        if (key.empty() || text::foldKey(n).find(key) != std::string::npos) names.push_back(n);
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
        return text::foldKey(a) < text::foldKey(b);
    });
    out_ << "\n  " << names.size() << " şehir" << (key.empty() ? "" : " ('" + filter + "' içeren)") << ":\n";
    const size_t shown = std::min(names.size(), limit);
    for (size_t i = 0; i < shown; ++i)
        out_ << (i % 4 == 0 ? "  " : "") << padRight(names[i], 17) << (i % 4 == 3 ? "\n" : "");
    if (shown % 4 != 0) out_ << "\n";
    if (names.size() > limit) out_ << "  ... ve " << names.size() - limit << " şehir daha (filtre kullanın)\n";
}

void ConsoleUI::printGraphInfo(const std::string& dataFile) const {
    const LoadReport& rep = graph_.getLastLoadReport();
    size_t isolated = 0, maxDeg = 0;
    for (int i = 0; i < graph_.getCityCount(); ++i) {
        size_t d = graph_.getNeighbors(i).size();
        if (d == 0) ++isolated;
        maxDeg = std::max(maxDeg, d);
    }
    out_ << "\n  GRAF BİLGİSİ\n";
    line();
    out_ << "  Dosya              : " << dataFile << "\n"
         << "  Şehir / yol        : " << graph_.getCityCount() << " / " << graph_.getEdgeCount()
         << (graph_.isUndirected() ? " (yönsüz)" : " (yönlü)") << "\n"
         << "  Okunan satır       : " << rep.linesRead << "  (eklenen yol " << rep.edgesAdded
         << ", güncellenen " << rep.edgesUpdated << ", atlanan " << rep.skipped << ")\n"
         << "  En çok komşu       : " << maxDeg << "\n"
         << "  Yolu olmayan şehir : " << isolated << "\n"
         << "  Tahmini graf belleği: " << fmtFixed(graph_.estimateMemoryBytes() / 1024.0, 2) << " KB\n";
    for (const auto& w : rep.warnings) out_ << "    - " << w << "\n";
}
