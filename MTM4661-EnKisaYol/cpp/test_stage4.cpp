// test_stage4.cpp — 4. Aşama otomatik testleri (Visual Studio projesine EKLENMEZ)
// Derleme: g++ -std=c++17 Graph.cpp PathFinder.cpp RouteManager.cpp TextUtils.cpp
//          ConsoleIO.cpp ConsoleUI.cpp test_stage4.cpp -o test_stage4
#include <iostream>
#include <sstream>

#include "ConsoleUI.h"
#include "TextUtils.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::cerr << "HATA satır " << __LINE__ << ": " #c "\n"; ++fails; } } while (0)

int main(int argc, char** argv) {
    Graph g(true);
    CHECK(g.loadFromFile(argc > 1 ? argv[1] : "data/turkiye.csv"));
    RouteManager rm(g);
    std::istringstream none;
    std::ostringstream sink;
    ConsoleUI ui(g, none, sink);

    // --- Harf ve Türkçe karakter duyarsız şehir eşleme ------------------------
    const int ist = g.getCityId("İstanbul");
    for (const char* s : {"İstanbul", "istanbul", "ISTANBUL", "İSTANBUL", "  istanbul "})
        CHECK(ui.findCity(s) == ist);
    CHECK(ui.findCity("ısparta") == g.getCityId("Isparta"));
    CHECK(ui.findCity("ISPARTA") == g.getCityId("Isparta"));
    CHECK(ui.findCity("kahramanmaras") == g.getCityId("Kahramanmaraş"));
    CHECK(ui.findCity("CANAKKALE") == g.getCityId("Çanakkale"));
    CHECK(ui.findCity("Narnia") == -1);
    CHECK(!ui.suggest("Ankra").empty() && ui.suggest("Ankra")[0] == "Ankara");
    CHECK(!ui.suggest("eskis").empty() && ui.suggest("eskis")[0] == "Eskişehir");

    // --- Sihirbaz -> RouteRequest (3. Aşamaya doğru yazımlı isimler gitmeli) ---
    std::istringstream in(
        "2\n"                 // A*
        "izmr\nizmir\n"       // önce hatalı, sonra doğru başlangıç
        "ANTALYA\n"
        "e\nkonya\nizmir\n\n"  // ara durak: Konya (İzmir reddedilir)
        "e\nantalya\nkonya\nısparta\nısparta\n\n"  // atlanacak: hedef/ara durak/tekrar reddedilir
        "e\nburdur\nvan\nburdur\nantalya\n\n"      // kapalı yol: Burdur-Van yok, Burdur-Antalya var
        "50\n");
    std::ostringstream out;
    ConsoleUI wiz(g, in, out);
    RouteRequest req;
    CHECK(wiz.askRouteRequest(req));
    CHECK(req.algorithm == Algorithm::AStar);
    CHECK(req.startCity == "İzmir" && req.endCity == "Antalya");
    CHECK(req.viaCities == std::vector<std::string>{"Konya"});
    CHECK(req.blockedCities == std::vector<std::string>{"Isparta"});
    CHECK(req.blockedRoads.size() == 1 && req.blockedRoads[0].first == "Burdur" &&
          req.blockedRoads[0].second == "Antalya");
    CHECK(req.benchmarkIterations == 50);
    const std::string log = out.str();
    CHECK(log.find("Bunu mu demek istediniz: İzmir") != std::string::npos);
    CHECK(log.find("ara durak olamaz") != std::string::npos);
    CHECK(log.find("ara durak olarak seçili") != std::string::npos);
    CHECK(log.find("zaten listede") != std::string::npos);
    CHECK(log.find("doğrudan yol yok") != std::string::npos);

    // --- 3. Aşama ile uçtan uca --------------------------------------------
    RouteResponse res = rm.planRoute(req);
    CHECK(res.found);
    CHECK(res.isMultiStage && res.legs.size() == 2);
    for (const auto& n : res.pathCityNames) CHECK(n != "Isparta");
    std::ostringstream shown;
    ConsoleUI view(g, none, shown);
    view.printResponse(res);
    CHECK(shown.str().find("2 aşamada hesaplandı") != std::string::npos);
    CHECK(shown.str().find("PERFORMANS (50 tekrar") != std::string::npos);

    // Güzergah satırı kümülatif km
    RouteRequest simple;
    simple.startCity = "İstanbul"; simple.endCity = "Ankara"; simple.benchmarkIterations = 1;
    RouteResponse s = rm.planRoute(simple);
    CHECK(s.found);
    std::string route = view.routeLine(s.pathIds);
    std::cout << route << "\n";
    CHECK(route.rfind("İstanbul -> ", 0) == 0);
    CHECK(route.find("Ankara (" + ConsoleUI::formatKm(s.totalDistance) + " km)") != std::string::npos);

    // Dijkstra ve A* aynı mesafeyi bulmalı
    RouteRequest a = simple; a.algorithm = Algorithm::AStar;
    CHECK(rm.planRoute(a).totalDistance == s.totalDistance);

    // Bulunamayan rota hata mesajıyla gösterilmeli
    RouteRequest blocked = simple;
    for (const Edge& e : g.getNeighbors(g.getCityId("Ankara")))
        blocked.blockedCities.push_back(g.getCityName(e.to));
    RouteResponse nf = rm.planRoute(blocked);
    CHECK(!nf.found);
    std::ostringstream nfOut;
    ConsoleUI(g, none, nfOut).printResponse(nf);
    CHECK(nfOut.str().find("Rota bulunamadı") != std::string::npos);

    // Biçimlendirme
    CHECK(ConsoleUI::formatDuration(0.0015) == "1.50 µs");
    CHECK(ConsoleUI::formatDuration(12.5) == "12.500 ms");
    CHECK(ConsoleUI::formatKm(450) == "450");

    std::cout << (fails ? "BAŞARISIZ: " + std::to_string(fails) : std::string("Tüm testler geçti.")) << "\n";
    return fails ? 1 : 0;
}
