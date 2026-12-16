// ============================================================================
// main.cpp  —  4. Aşama: Entegrasyon ve menü akışı
//
//   Aşama 1  Graph          : veri dosyasını yükler
//   Aşama 2  PathFinder     : (RouteManager içinde) Dijkstra / A*
//   Aşama 3  RouteManager   : RouteRequest -> RouteResponse (+ metrikler)
//   Aşama 4  ConsoleUI      : girdileri toplar, isteği gönderir, sonucu gösterir
//
// Kullanım:
//   program [veri.csv]                  etkileşimli menü (varsayılan data/turkiye.csv)
//   program --bench [N1 N2 ...]         menüsüz ölçeklenebilirlik ölçümü, CSV çıktısı
//                                        (data/graph_N.csv varsa onu, yoksa sentetik graf)
// ============================================================================
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "ConsoleIO.h"
#include "ConsoleUI.h"
#include "Graph.h"
#include "RouteManager.h"

namespace {

// Graph -> RouteManager -> ConsoleUI birbirine referansla bağlıdır;
// yeni dosya yüklenince üçü birlikte, doğru sırayla yeniden kurulur.
struct App {
    std::string dataFile;
    std::unique_ptr<Graph> graph;
    std::unique_ptr<RouteManager> routes;
    std::unique_ptr<ConsoleUI> ui;

    bool hasLast = false;
    RouteRequest lastRequest;
    RouteResponse lastResponse;

    bool load(const std::string& file) {
        auto g = std::make_unique<Graph>(true);
        if (!g->loadFromFile(file) || g->getCityCount() == 0) return false;
        ui.reset();        // eski referansları önce bırak
        routes.reset();
        graph = std::move(g);
        routes = std::make_unique<RouteManager>(*graph);
        ui = std::make_unique<ConsoleUI>(*graph);
        dataFile = file;
        hasLast = false;
        return true;
    }
};

bool fileExists(const std::string& f) { return std::ifstream(f).good(); }

std::string defaultDataFile() {
    for (const char* f : {"data/turkiye.csv", "../data/turkiye.csv",
                          "data/sehirler.csv", "../data/sehirler.csv"})
        if (fileExists(f)) return f;
    return "data/turkiye.csv";
}

// ---- Menü işlemleri ---------------------------------------------------------
void menuPlanRoute(App& a) {
    RouteRequest req;
    if (!a.ui->askRouteRequest(req)) {
        if (!a.ui->inputClosed()) a.ui->info("İşlem iptal edildi.");
        return;
    }
    a.ui->printRequestSummary(req);
    RouteResponse res = a.routes->planRoute(req);          // -> 3. Aşama
    a.ui->printResponse(res);
    a.lastRequest = req;
    a.lastResponse = res;
    a.hasLast = true;
}

void menuShowLast(App& a) {
    if (!a.hasLast) { a.ui->error("Henüz bir rota planlanmadı (menüde 1'i seçin)."); return; }
    a.ui->printRequestSummary(a.lastRequest);
    a.ui->printResponse(a.lastResponse);
}

void menuCompare(App& a) {
    RouteRequest req;
    if (a.hasLast && a.ui->askYesNo("\n  Son planlanan rota (" + a.lastRequest.startCity + " -> " +
                                    a.lastRequest.endCity + ") karşılaştırılsın mı?", true)) {
        req = a.lastRequest;
    } else if (!a.ui->askRouteRequest(req)) {
        return;
    }
    a.ui->printRequestSummary(req, false);
    RouteRequest rd = req, ra = req;
    rd.algorithm = Algorithm::Dijkstra;
    ra.algorithm = Algorithm::AStar;
    RouteResponse d = a.routes->planRoute(rd);
    RouteResponse s = a.routes->planRoute(ra);
    a.ui->printComparison(d, s);
}

void writeScalabilityCsv(std::ostream& out, const std::vector<ScalabilityResult>& rows) {
    out << "sehir,yol,algoritma,sure_ms,algoritma_bellek_kb,tepe_ram_kb,cpu_yuzde,ziyaret\n";
    out << std::fixed;
    for (const auto& r : rows)
        out << r.cityCount << ',' << r.edgeCount << ','
            << (r.algorithm == Algorithm::AStar ? "AStar" : "Dijkstra") << ','
            << std::setprecision(6) << r.executionTimeMs << ','
            << std::setprecision(2) << r.algorithmMemoryKB << ',' << r.processPeakMemoryKB << ','
            << std::setprecision(1) << r.cpuUsagePercent << ',' << r.visitedNodesCount << "\n";
}

void menuScalability(App& a) {
    a.ui->info("\n  Her boyut için data/graph_N.csv varsa o kullanılır, yoksa sentetik graf üretilir.");
    std::vector<int> sizes = a.ui->askIntList("  Şehir sayıları", {100, 1000, 5000, 10000}, 2, 1000000);
    if (a.ui->inputClosed()) return;
    int iters = a.ui->askInt("  Tekrar sayısı [20]: ", 1, 10000, 20);
    if (a.ui->inputClosed()) return;
    a.ui->info("Ölçülüyor, büyük boyutlarda biraz sürebilir...");
    auto rows = a.routes->runScalabilityAnalysis(sizes, "data", iters);   // -> 3. Aşama
    a.ui->printScalability(rows);
    if (!rows.empty() && a.ui->askYesNo("  Sonuçlar 'olcekleme_sonuclari.csv' dosyasına kaydedilsin mi?", false)) {
        std::ofstream f("olcekleme_sonuclari.csv");
        if (f) { writeScalabilityCsv(f, rows); a.ui->info("Kaydedildi: olcekleme_sonuclari.csv"); }
        else a.ui->error("Dosya yazılamadı.");
    }
}

void menuCities(App& a) {
    std::string filter;
    a.ui->readLine("  Filtre (hepsi için boş Enter): ", filter);
    a.ui->printCityList(filter);
}

void menuGraph(App& a) {
    a.ui->printGraphInfo(a.dataFile);
    std::string f;
    if (!a.ui->readLine("\n  Başka veri dosyası yüklemek için yolunu yazın (geçmek için boş Enter): ", f) || f.empty())
        return;
    std::string old = a.dataFile;
    if (a.load(f)) a.ui->printBanner(a.dataFile);
    else a.ui->error("'" + f + "' okunamadı veya boş. Mevcut veri (" + old + ") kullanılmaya devam ediliyor.");
}

// ---- Menüsüz ölçüm modu (rapor tabloları/grafikleri için) -------------------
int runBench(const std::vector<std::string>& args) {
    std::vector<int> sizes;
    for (const auto& s : args) {
        try { sizes.push_back(std::stoi(s)); } catch (...) {}
    }
    if (sizes.empty()) sizes = {100, 1000, 5000, 10000};
    Graph dummy(true);            // runScalabilityAnalysis kendi graflarını kurar
    dummy.addEdge("A", "B", 1);
    RouteManager rm(dummy);
    writeScalabilityCsv(std::cout, rm.runScalabilityAnalysis(sizes, "data", 20));
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    io::setupConsole();
    std::vector<std::string> args(argv + 1, argv + argc);
    if (!args.empty() && args[0] == "--bench")
        return runBench(std::vector<std::string>(args.begin() + 1, args.end()));

    App app;
    const std::string file = args.empty() ? defaultDataFile() : args[0];
    if (!app.load(file)) {
        std::cerr << "Veri dosyası okunamadı: " << file << "\n"
                  << "Kullanım: program [veri.csv]   (çalışma klasöründe data/ olmalı)\n";
        return 1;
    }
    app.ui->printBanner(app.dataFile);

    while (!app.ui->inputClosed()) {
        app.ui->printMenu();
        int choice = app.ui->askInt("\n  Seçiminiz: ", 0, 6, -1);
        if (app.ui->inputClosed() || choice == 0) break;
        switch (choice) {
            case 1: menuPlanRoute(app);   break;
            case 2: menuShowLast(app);    break;
            case 3: menuCompare(app);     break;
            case 4: menuScalability(app); break;
            case 5: menuCities(app);      break;
            case 6: menuGraph(app);       break;
            default: app.ui->error("Lütfen 0-6 arasında bir seçim yapın.");
        }
    }
    std::cout << "\n  Güle güle!\n";
    return 0;
}
