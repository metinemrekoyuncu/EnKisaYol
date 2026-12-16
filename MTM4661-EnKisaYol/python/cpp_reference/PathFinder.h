#pragma once
#include "Graph.h"
#include <limits>
#include <set>
#include <unordered_set>
#include <utility>
#include <vector>

struct PathResult {
    bool found = false;
    double totalDistance = std::numeric_limits<double>::infinity();
    std::vector<int> pathIds;
    int visitedNodesCount = 0;
};

struct RouteRestrictions {
    std::unordered_set<int> blockedCities;
    std::set<std::pair<int, int>> blockedRoads;
};

enum class Algorithm { Dijkstra, AStar };

class PathFinder {
public:
    explicit PathFinder(const Graph& graph) : PathFinder(graph, 4) {}
    PathFinder(const Graph& graph, int numLandmarks);
    PathFinder(Graph&&, int) = delete;
    PathFinder(Graph&&) = delete;

    PathResult findShortestPath(int startId, int endId) const;
    PathResult findShortestPath(int startId, int endId,
        const RouteRestrictions& restrictions) const;

    PathResult aStar(int startId, int endId,
        const RouteRestrictions& restrictions = {}) const;
    PathResult findShortestPath(int startId, int endId,
        const RouteRestrictions& restrictions, Algorithm algorithm) const;

private:
    const Graph& graph;
    struct Landmark {
        std::vector<double> from, to;
    };
    std::vector<Landmark> landmarks;
    double heuristic(int u, int target) const;
    static std::vector<int> reconstructPath(int endId, const std::vector<int>& parent);
};
