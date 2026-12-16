from graph import Graph
from route_manager import RouteManager

g = Graph.from_file("data/sehirler.csv")
manager = RouteManager(g)
s, m, t = map(g.get_id, ("İstanbul", "Kütahya", "Ankara"))
for algorithm in ("dijkstra", "astar"):
    r = manager.route_via(s, m, t, algorithm)
    print(algorithm, r.total_distance, list(map(g.get_name, r.path_ids)))
