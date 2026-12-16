#include "RouteManager.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <random>
#include <tuple>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

namespace {

    struct SystemCounters {
        double cpuTimeMs = 0.0;
        double peakMemoryKB = 0.0;
    };

    SystemCounters readSystemCounters() {
        SystemCounters counters;
#ifdef _WIN32
        HANDLE process = GetCurrentProcess();
        FILETIME createTime{}, exitTime{}, kernelTime{}, userTime{};
        if (GetProcessTimes(process, &createTime, &exitTime, &kernelTime, &userTime)) {
            auto to100Ns = [](const FILETIME& ft) -> std::uint64_t {
                return (static_cast<std::uint64_t>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
                };
            std::uint64_t total100Ns = to100Ns(kernelTime) + to100Ns(userTime);
            counters.cpuTimeMs = static_cast<double>(total100Ns) / 10000.0;
        }

        PROCESS_MEMORY_COUNTERS pmc{};
        if (GetProcessMemoryInfo(process, &pmc, sizeof(pmc))) {
            counters.peakMemoryKB = static_cast<double>(pmc.PeakWorkingSetSize) / 1024.0;
        }
#else
        struct rusage usage {};
        if (getrusage(RUSAGE_SELF, &usage) == 0) {
            double userMs = usage.ru_utime.tv_sec * 1000.0 + usage.ru_utime.tv_usec / 1000.0;
            double sysMs = usage.ru_stime.tv_sec * 1000.0 + usage.ru_stime.tv_usec / 1000.0;
            counters.cpuTimeMs = userMs + sysMs;
#ifdef __APPLE__
            counters.peakMemoryKB = static_cast<double>(usage.ru_maxrss) / 1024.0;
#else
            counters.peakMemoryKB = static_cast<double>(usage.ru_maxrss);
#endif
        }
#endif
        return counters;
    }

} // namespace

RouteManager::RouteManager(const Graph& graph, int numLandmarks)
    : graph(graph), landmarkCount(numLandmarks), finder(graph, numLandmarks) {
}

// -----------------------------------------------------------------------------
RouteResponse RouteManager::planRoute(const RouteRequest& request) const {
    RouteResponse response;
    response.usedAlgorithm = request.algorithm;

    // 1. Başlangıç ve hedef şehir doğrulaması
    const int startId = graph.getCityId(request.startCity);
    if (startId == Graph::INVALID_ID) {
        response.errorMessage = "Baslangic sehri bulunamadi: " + request.startCity;
        return response;
    }

    const int endId = graph.getCityId(request.endCity);
    if (endId == Graph::INVALID_ID) {
        response.errorMessage = "Hedef sehir bulunamadi: " + request.endCity;
        return response;
    }

    // 2. Kısıtların (atlanacak şehirler ve kapalı yollar) hazırlanması
    RouteRestrictions restrictions;
    for (const std::string& blockedName : request.blockedCities) {
        int id = graph.getCityId(blockedName);
        if (id != Graph::INVALID_ID) {
            restrictions.blockedCities.insert(id);
        }
    }
    for (const auto& road : request.blockedRoads) {
        int u = graph.getCityId(road.first);
        int v = graph.getCityId(road.second);
        if (u != Graph::INVALID_ID && v != Graph::INVALID_ID) {
            restrictions.blockedRoads.insert({ u, v });
        }
    }

    if (restrictions.blockedCities.count(startId) || restrictions.blockedCities.count(endId)) {
        response.errorMessage = "Baslangic veya hedef sehir atlanacak sehirler listesinde.";
        return response;
    }

    // 3. Uğranılacak şehirlerin (ara durakların) doğrulanması
    std::vector<int> viaIds;
    viaIds.reserve(request.viaCities.size());
    for (const std::string& viaName : request.viaCities) {
        int id = graph.getCityId(viaName);
        if (id == Graph::INVALID_ID) {
            response.errorMessage = "Ugranilacak sehir bulunamadi: " + viaName;
            return response;
        }
        if (restrictions.blockedCities.count(id)) {
            response.errorMessage = "Ugranilacak sehir ayni zamanda atlanacaklar listesinde: " + viaName;
            return response;
        }
        viaIds.push_back(id);
    }

    // 4. Performans sayaçlarını başlat ve rotayı hesapla
    const int iterations = std::max(1, request.benchmarkIterations);
    const SystemCounters before = readSystemCounters();
    const auto t0 = std::chrono::steady_clock::now();

    response = executeRouting(startId, endId, viaIds, restrictions, request.algorithm);
    for (int i = 1; i < iterations; ++i) {
        volatile bool sink = executeRouting(
            startId, endId, viaIds, restrictions, request.algorithm).found;
        (void)sink;
    }

    const auto t1 = std::chrono::steady_clock::now();
    const SystemCounters after = readSystemCounters();

    // 5. Performans metriklerini doldur
    const double totalWallMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    const double totalCpuMs = std::max(0.0, after.cpuTimeMs - before.cpuTimeMs);

    PerformanceMetrics& m = response.metrics;
    m.iterations = iterations;
    m.totalBatchTimeMs = totalWallMs;
    m.executionTimeMs = totalWallMs / iterations;
    m.cpuTimeMs = totalCpuMs / iterations;
    m.cpuUsagePercent = (totalWallMs > 0.0)
        ? std::min(100.0, (totalCpuMs / totalWallMs) * 100.0)
        : 0.0;

    m.algorithmMemoryBytes = computeAlgorithmMemoryBytes(
        graph, landmarkCount, response.visitedNodesCount);
    m.algorithmMemoryKB = static_cast<double>(m.algorithmMemoryBytes) / 1024.0;
    m.processPeakMemoryKB = after.peakMemoryKB;
    m.graphCityCount = graph.getCityCount();
    m.graphEdgeCount = graph.getEdgeCount();

#ifdef COMPILE_TIME_MS
    m.compilationTimeMs = static_cast<double>(COMPILE_TIME_MS);
#endif

    return response;
}

// -----------------------------------------------------------------------------
RouteResponse RouteManager::executeRouting(
    int startId,
    int endId,
    const std::vector<int>& viaIds,
    const RouteRestrictions& baseRestrictions,
    Algorithm algorithm) const {

    RouteResponse response;
    response.usedAlgorithm = algorithm;

    // Etap noktalarını oluştur: [startId, via1, via2, ..., endId]
    std::vector<int> stops;
    stops.reserve(viaIds.size() + 2);
    stops.push_back(startId);
    // Python ile aynı sırayı ve sıfır uzunluklu etapların ziyaret sayısını koru.
    stops.insert(stops.end(), viaIds.begin(), viaIds.end());
    stops.push_back(endId);

    response.isMultiStage = !viaIds.empty();
    response.totalDistance = 0.0;

    for (std::size_t i = 0; i + 1 < stops.size(); ++i) {
        const int legStart = stops[i];
        const int legEnd = stops[i + 1];

        // Duraklar arasında yalnızca kullanıcının belirttiği kısıtlar geçerli.
        PathResult legResult = finder.findShortestPath(
            legStart, legEnd, baseRestrictions, algorithm);

        if (!legResult.found) {
            RouteResponse failed;
            failed.found = false;
            failed.usedAlgorithm = algorithm;
            failed.isMultiStage = response.isMultiStage;
            failed.visitedNodesCount = response.visitedNodesCount + legResult.visitedNodesCount;
            failed.errorMessage = "Rota bulunamadi: " + graph.getCityName(legStart) +
                " -> " + graph.getCityName(legEnd);
            return failed;
        }

        response.totalDistance += legResult.totalDistance;
        response.visitedNodesCount += legResult.visitedNodesCount;

        for (std::size_t idx = 0; idx < legResult.pathIds.size(); ++idx) {
            int cid = legResult.pathIds[idx];
            // Etap birleşim noktalarındaki şehir ID'sini iki kez ekleme
            if (i > 0 && idx == 0) continue;
            response.pathIds.push_back(cid);
            response.pathCityNames.push_back(graph.getCityName(cid));
        }

        response.legs.push_back(RouteLeg{
            graph.getCityName(legStart),
            graph.getCityName(legEnd),
            std::move(legResult)
            });
    }

    response.found = true;
    return response;
}

// -----------------------------------------------------------------------------
std::size_t RouteManager::computeAlgorithmMemoryBytes(
    const Graph& targetGraph,
    int numLandmarks,
    int visitedNodesCount) const {

    const std::size_t n = static_cast<std::size_t>(targetGraph.getCityCount());
    std::size_t bytes = targetGraph.estimateMemoryBytes();

    // PathFinder ALT referans tabloları
    const std::size_t tablesPerLandmark = targetGraph.isUndirected() ? 1 : 2;
    const std::size_t activeLandmarks = static_cast<std::size_t>(
        std::min<int>(numLandmarks, targetGraph.getCityCount()));
    bytes += sizeof(PathFinder) + activeLandmarks * tablesPerLandmark * n * sizeof(double);

    // Dijkstra / A* çalışma dizileri (distance, parent ve öncelik kuyruğu)
    bytes += n * sizeof(double); // distance
    bytes += n * sizeof(int);    // parent
    bytes += static_cast<std::size_t>(visitedNodesCount) * sizeof(std::tuple<double, double, int>);

    return bytes;
}

// -----------------------------------------------------------------------------
Graph RouteManager::generateSyntheticGraph(int cityCount) {
    Graph g(true);
    if (cityCount <= 0) return g;

    for (int i = 0; i < cityCount; ++i) {
        g.addCity("Sehir_" + std::to_string(i));
    }

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> distGen(20.0, 450.0);
    std::uniform_int_distribution<int> nodeGen(0, cityCount - 1);

    // Bağlılığı garanti altına alan omurga yollar
    for (int i = 0; i + 1 < cityCount; ++i) {
        g.addEdge(i, i + 1, distGen(rng));
    }

    // Şehir başına ortalama 3 yol olacak şekilde ek bağlantılar
    const int targetEdges = cityCount * 3;
    int attempts = 0;
    while (static_cast<int>(g.getEdgeCount()) < targetEdges && attempts < targetEdges * 5) {
        ++attempts;
        int u = nodeGen(rng);
        int v = nodeGen(rng);
        if (u != v) {
            g.addEdge(u, v, distGen(rng));
        }
    }

    return g;
}

// -----------------------------------------------------------------------------
std::vector<ScalabilityResult> RouteManager::runScalabilityAnalysis(
    const std::vector<int>& cityCounts,
    const std::string& dataDir,
    int iterations) const {

    std::vector<ScalabilityResult> results;
    const int safeIterations = std::max(1, iterations);

    for (int n : cityCounts) {
        if (n <= 1) continue;

        Graph testGraph(true);
        const std::string filePath = dataDir + "/graph_" + std::to_string(n) + ".csv";
        std::ifstream checkFile(filePath);
        if (checkFile.is_open()) {
            checkFile.close();
            testGraph.loadFromFile(filePath);
        }
        else {
            testGraph = generateSyntheticGraph(n);
        }

        const int actualN = testGraph.getCityCount();
        if (actualN <= 1) continue;

        RouteManager tempManager(testGraph, landmarkCount);

        for (Algorithm algo : { Algorithm::Dijkstra, Algorithm::AStar }) {
            RouteRequest req;
            req.startCity = testGraph.getCityName(0);
            req.endCity = testGraph.getCityName(actualN - 1);
            req.algorithm = algo;
            req.benchmarkIterations = safeIterations;

            RouteResponse res = tempManager.planRoute(req);

            ScalabilityResult row;
            row.cityCount = actualN;
            row.edgeCount = testGraph.getEdgeCount();
            row.algorithm = algo;
            row.executionTimeMs = res.metrics.executionTimeMs;
            row.algorithmMemoryKB = res.metrics.algorithmMemoryKB;
            row.processPeakMemoryKB = res.metrics.processPeakMemoryKB;
            row.cpuUsagePercent = res.metrics.cpuUsagePercent;
            row.visitedNodesCount = res.visitedNodesCount;
            results.push_back(row);
        }
    }

    return results;
}