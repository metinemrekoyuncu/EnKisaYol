"""3. aşama: sıralı duraklar, kısıtlar ve sorgu süresi."""
from time import perf_counter_ns
from graph import Graph
from pathfinder import PathFinder, PathResult, RouteRestrictions


class RouteManager:
    def __init__(self, graph: Graph, finder: PathFinder | None = None):
        self.graph = graph
        self.finder = finder if finder is not None else PathFinder(graph)
        if self.finder.graph is not graph:
            raise ValueError("Graph ve PathFinder aynı grafı kullanmalı.")

    def route(self, start: int, end: int, *, algorithm="dijkstra", waypoints=(),
              blocked_cities=(), blocked_roads=()) -> PathResult:
        name = algorithm.lower().replace("*", "star").replace("_", "")
        if name not in ("astar", "dijkstra"):
            raise ValueError("Algoritma Dijkstra veya A* olmalı.")
        search = self.finder.astar if name == "astar" else self.finder.dijkstra
        stops = [start, *waypoints, end]
        limits = RouteRestrictions(set(blocked_cities), set(blocked_roads))
        for city in limits.blocked_cities:
            if not 0 <= city < self.graph.city_count:
                raise ValueError("Geçersiz kapalı şehir.")
        for u, v in limits.blocked_roads:
            if not 0 <= u < self.graph.city_count or not any(
                    edge.to == v for edge in self.graph.neighbors(u)):
                raise ValueError("Kapatılmak istenen yol bulunamadı.")
        if any(not 0 <= s < self.graph.city_count or s in limits.blocked_cities
               for s in stops):
            return PathResult()

        result = PathResult(True, 0.0, [start], 0)
        for a, b in zip(stops, stops[1:]):
            part = search(a, b, limits)
            result.visited_nodes_count += part.visited_nodes_count
            if not part.found:
                return PathResult(visited_nodes_count=result.visited_nodes_count)
            result.total_distance += part.total_distance
            # Ortak durağı bir defa yaz. Gerekirse eski bir şehirden tekrar geçilebilir.
            result.path_ids.extend(part.path_ids[1:])
        return result

    def route_via(self, start, via, end, algorithm="dijkstra"):
        return self.route(start, end, waypoints=[via], algorithm=algorithm)

    def route_avoiding_city(self, start, end, city, algorithm="dijkstra"):
        return self.route(start, end, blocked_cities=[city], algorithm=algorithm)

    def route_avoiding_road(self, start, end, a, b, algorithm="dijkstra"):
        return self.route(start, end, blocked_roads=[(a, b)], algorithm=algorithm)

    def measure(self, start, end, **options):
        before = perf_counter_ns()
        result = self.route(start, end, **options)
        return result, (perf_counter_ns() - before) / 1000
