"""Üç aşamayı birlikte çalıştıran örnekler."""
from pathlib import Path
from graph import Graph
from route_manager import RouteManager


def main():
    graph = Graph.from_file(Path(__file__).parent / "data/sehirler.csv")
    manager = RouteManager(graph)
    print(f"{graph.city_count} şehir, {graph.edge_count} yol")
    i, a, b, s, z, k, t = map(graph.get_id, [
        "İstanbul", "Ankara", "Bolu", "Sakarya", "İzmir", "Konya", "Antalya"])
    for title, start, end, options in [
        ("Normal", i, a, {}),
        ("Bolu kapalı", i, a, dict(blocked_cities=[b])),
        ("Sakarya–Bolu kapalı", i, a, dict(blocked_roads=[(s,b)])),
        ("Konya üzerinden", z, t, dict(waypoints=[k])),
    ]:
        print(f"\n{title}")
        for algorithm in ("Dijkstra", "A*"):
            r, us = manager.measure(start, end, algorithm=algorithm, **options)
            path = " → ".join(map(graph.get_name, r.path_ids))
            print(f"{algorithm:9} {path or 'Rota yok'} | {r.total_distance:g} km | "
                  f"{r.visited_nodes_count} ziyaret | {us:.1f} µs")


if __name__ == "__main__":
    main()
