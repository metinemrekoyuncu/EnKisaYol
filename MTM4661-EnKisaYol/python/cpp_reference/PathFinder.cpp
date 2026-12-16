#include "PathFinder.h"
#include <algorithm>
#include <functional>
#include <queue>
#include <cmath>
#include <tuple>

namespace {
    using Adj = std::vector<std::vector<Edge>>;
    constexpr double INF = std::numeric_limits<double>::infinity();

    // Tek kaynaktan tüm erişilebilir düğümlere uzaklık.
    std::vector<double> distances(const Adj& adj, int source) {
        using Item = std::pair<double, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
        std::vector<double> d(adj.size(), INF);
        d[source] = 0;
        pq.emplace(0, source);
        while (!pq.empty()) {
            auto [km, u] = pq.top();
            pq.pop();
            if (km > d[u]) continue;
            for (auto edge : adj[u]) {
                double next = km + edge.distance;
                if (next < d[edge.to]) {
                    d[edge.to] = next;
                    pq.emplace(next, edge.to);
                }
            }
        }
        return d;
    }
}

// Python ile aynı seçim: önce 0'dan en uzak, sonra seçili kümeye en uzak şehir.
PathFinder::PathFinder(const Graph& g, int numLandmarks) : graph(g) {
    int n = g.getCityCount();
    if (!n || numLandmarks <= 0) return;
    const Adj& adj = g.getAdjacencyList();
    Adj reverse;
    if (!g.isUndirected()) {
        reverse.resize(n);
        for (int u = 0; u < n; ++u)
            for (auto e : adj[u]) reverse[e.to].push_back({ u, e.distance });
    }
    auto seed = distances(adj, 0);
    int current = 0;
    for (int i = 1; i < n; ++i)
        if (std::isfinite(seed[i]) && seed[i] > seed[current]) current = i;
    std::vector<double> nearest(n, INF);
    std::vector<bool> selected(n, false);
    for (int k = 0; k < std::min(n, numLandmarks) && current >= 0; ++k) {
        selected[current] = true;
        Landmark table{ distances(adj, current), {} };
        if (!g.isUndirected()) table.to = distances(reverse, current);
        current = -1;
        for (int i = 0; i < n; ++i) {
            nearest[i] = std::min(nearest[i], table.from[i]);
            if (!selected[i] && std::isfinite(nearest[i]) &&
                (current < 0 || nearest[i] > nearest[current])) current = i;
        }
        landmarks.push_back(std::move(table));
    }
}

double PathFinder::heuristic(int u, int target) const {
    double h = 0;
    for (const auto& table : landmarks) {
        const auto& from = table.from;
        if (from.size() != static_cast<std::size_t>(graph.getCityCount())) return 0;
        const auto& to = table.to.empty() ? from : table.to;
        if (std::isfinite(from[target]) && std::isfinite(from[u]))
            h = std::max(h, from[target] - from[u]);
        if (std::isfinite(to[u]) && std::isfinite(to[target]))
            h = std::max(h, to[u] - to[target]);
    }
    return h;
}

std::vector<int> PathFinder::reconstructPath(int endId, const std::vector<int>& parent) {
    std::vector<int> path;
    for (int id = endId; id != Graph::INVALID_ID; id = parent[id])
        path.push_back(id);
    std::reverse(path.begin(), path.end());
    return path;
}

PathResult PathFinder::findShortestPath(int startId, int endId) const {
    return findShortestPath(startId, endId, {});
}

PathResult PathFinder::findShortestPath(int startId, int endId,
    const RouteRestrictions& restrictions) const {
    return findShortestPath(startId, endId, restrictions, Algorithm::Dijkstra);
}

PathResult PathFinder::aStar(int startId, int endId,
    const RouteRestrictions& restrictions) const {
    return findShortestPath(startId, endId, restrictions, Algorithm::AStar);
}

PathResult PathFinder::findShortestPath(int startId, int endId,
    const RouteRestrictions& restrictions,
    Algorithm algorithm) const {
    PathResult result;
    const auto& cities = restrictions.blockedCities;
    const auto& roads = restrictions.blockedRoads;
    if (!graph.isValidId(startId) || !graph.isValidId(endId) ||
        cities.count(startId) || cities.count(endId))
        return result;

    const int n = graph.getCityCount();
    std::vector<double> distance(n, std::numeric_limits<double>::infinity());
    std::vector<int> parent(n, Graph::INVALID_ID);

    // Dijkstra: f = g. A*: f = g + h. Gerçek mesafe g ayrı saklanır.
    auto h = [&](int id) {
        return algorithm == Algorithm::AStar ? heuristic(id, endId) : 0.0;
        };
    using Entry = std::tuple<double, double, int>; // f, g, şehir ID
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
    distance[startId] = 0;
    pending.emplace(h(startId), 0, startId);

    while (!pending.empty()) {
        const auto [priority, km, u] = pending.top();
        pending.pop();
        // Daha kısa yol bulunduysa kuyruktaki eski kayıt ziyaret sayılmaz.
        if (km > distance[u]) continue;
        ++result.visitedNodesCount;

        if (u == endId) {
            result.found = true;
            result.totalDistance = km;
            result.pathIds = reconstructPath(endId, parent);
            return result;
        }

        for (const Edge& edge : graph.getNeighbors(u)) {
            const int v = edge.to;
            if (cities.count(v) || roads.count({ u, v }) ||
                (graph.isUndirected() && roads.count({ v, u })))
                continue;

            const double candidate = km + edge.distance;
            if (candidate < distance[v]) {
                distance[v] = candidate;
                parent[v] = u;
                pending.emplace(candidate + h(v), candidate, v);
            }
        }
    }
    return result;
}
