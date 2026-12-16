#pragma once

#include "Graph.h"
#include "PathFinder.h"

#include <cstddef>
#include <limits>
#include <string>
#include <utility>
#include <vector>

// 4. aşamadan (Kullanıcı Arayüzü) 3. aşamaya gönderilecek kullanıcı seçimleri
struct RouteRequest {
    std::string startCity;
    std::string endCity;
    std::vector<std::string> viaCities;       // Uğranılacak şehirler (boş olabilir)
    std::vector<std::string> blockedCities;   // Atlanacak şehirler (boş olabilir)
    std::vector<std::pair<std::string, std::string>> blockedRoads; // Kapalı yollar
    Algorithm algorithm = Algorithm::Dijkstra; // 4. aşamada seçilen algoritma
    int benchmarkIterations = 100;            // Süre/CPU ölçümü için tekrar sayısı
};

// Çok aşamalı rotalarda her bir etabın sonucu
struct RouteLeg {
    std::string fromCity;
    std::string toCity;
    PathResult result;
};

// 3. aşamanın hesaplayıp 4. aşamaya döndüreceği performans metrikleri
struct PerformanceMetrics {
    // 1. Çalışma süresi (execution time)
    double executionTimeMs = 0.0;        // Tek sorgu ortalama çalışma süresi (ms)
    double totalBatchTimeMs = 0.0;       // Tüm tekrarların toplam süresi (ms)
    int iterations = 1;

    // 2. Bellek kullanımı
    std::size_t algorithmMemoryBytes = 0; // Graf + ALT tabloları + arama dizileri (byte)
    double algorithmMemoryKB = 0.0;
    double processPeakMemoryKB = 0.0;     // İşletim sistemi tepe RAM kullanımı (KB)

    // 3. İşlemci kullanımı
    double cpuTimeMs = 0.0;              // Tek sorgu ortalama CPU süresi (ms)
    double cpuUsagePercent = 0.0;        // İşlemci kullanım oranı (%)

    // 4. Ölçeklenebilirlik durumu (detaylı tablo runScalabilityAnalysis ile üretilir)
    int graphCityCount = 0;
    std::size_t graphEdgeCount = 0;

    // 5. Derleme süresi (çalışma anında değil, derleyici tarafından ölçülür)
    double compilationTimeMs = -1.0;     // Build betiği ile -DCOMPILE_TIME_MS verilirse dolar
    std::string compilationTimeNote =
        "Derleme suresi calisma aninda olculemez; Visual Studio Build Timing "
        "veya derleyici ciktisindan alinmalidir.";
};

// 3. aşamadan 4. aşamaya dönen birleştirilmiş sonuç paketi
struct RouteResponse {
    bool found = false;
    std::string errorMessage;
    Algorithm usedAlgorithm = Algorithm::Dijkstra;

    double totalDistance = std::numeric_limits<double>::infinity();
    std::vector<int> pathIds;
    std::vector<std::string> pathCityNames;
    int visitedNodesCount = 0;

    bool isMultiStage = false;           // Ara durak nedeniyle etaplara bölündü mü?
    std::vector<RouteLeg> legs;          // Etap detayları
    PerformanceMetrics metrics;          // Ölçülen performans verileri
};

// Ölçeklenebilirlik testi için tek satırlık karşılaştırma çıktısı
struct ScalabilityResult {
    int cityCount = 0;
    std::size_t edgeCount = 0;
    Algorithm algorithm = Algorithm::Dijkstra;
    double executionTimeMs = 0.0;
    double algorithmMemoryKB = 0.0;
    double processPeakMemoryKB = 0.0;
    double cpuUsagePercent = 0.0;
    int visitedNodesCount = 0;
};

class RouteManager {
public:
    explicit RouteManager(const Graph& graph, int numLandmarks = 4);
    RouteManager(Graph&&, int = 4) = delete;

    // 4. aşamadan gelen isteğe göre rotayı hesaplar ve tüm metriklerle döndürür
    RouteResponse planRoute(const RouteRequest& request) const;

    // Veri miktarı arttıkça süre, bellek ve CPU değişimini ölçer (Ölçeklenebilirlik)
    std::vector<ScalabilityResult> runScalabilityAnalysis(
        const std::vector<int>& cityCounts = { 100, 1000, 5000, 10000 },
        const std::string& dataDir = "data",
        int iterations = 20) const;

private:
    const Graph& graph;
    int landmarkCount;
    PathFinder finder;

    // Kısıtları ve etapları çözerek tekil veya çok aşamalı rota hesaplar
    RouteResponse executeRouting(
        int startId,
        int endId,
        const std::vector<int>& viaIds,
        const RouteRestrictions& baseRestrictions,
        Algorithm algorithm) const;

    // Grafik ve algoritma veri yapılarının bellek tüketimini hesaplar
    std::size_t computeAlgorithmMemoryBytes(
        const Graph& targetGraph,
        int numLandmarks,
        int visitedNodesCount) const;

    // Ölçeklenebilirlik testi için bağlantılı sentetik graf üretir
    static Graph generateSyntheticGraph(int cityCount);
};