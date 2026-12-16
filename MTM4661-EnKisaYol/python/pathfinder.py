"""
pathfinder.py - En Kısa Yol Arama Motoru (2. Aşama, Koordinatsız ALT Tabanlı A*)

Yalnızca 1. kişinin Graph nesnesindeki kenar mesafelerini kullanır:
- dijkstra(): Tüm yönlere genişleyerek kesin en kısa yolu bulur.
- astar()   : ALT (Landmarks + Üçgen Eşitsizliği) yöntemiyle grafın kendi
              mesafelerinden sezgisel tahmin h(n) üreterek hedefe yönelir.
"""

from __future__ import annotations

from dataclasses import dataclass, field
import heapq
import math

from graph import Edge, Graph


@dataclass
class PathResult:
    """En kısa yol sorgusunun sonucu."""
    found: bool = False
    total_distance: float = math.inf
    path_ids: list[int] = field(default_factory=list)
    visited_nodes_count: int = 0


    # Önceki ConsoleUI sözleşmesindeki kısa alan adları.
    distance = property(lambda self: self.total_distance)
    path = property(lambda self: self.path_ids)
    visited = property(lambda self: self.visited_nodes_count)


@dataclass
class RouteRestrictions:
    """Rota aramasında devre dışı bırakılacak şehir ve yol kısıtları."""
    blocked_cities: set[int] = field(default_factory=set)
    blocked_roads: set[tuple[int, int]] = field(default_factory=set)


class PathFinder:
    """Graph üzerinde Dijkstra ve ALT tabanlı A* algoritmalarını çalıştırır."""

    def __init__(self, graph: Graph, num_landmarks: int = 4) -> None:
        self.graph = graph
        # Her eleman: (landmark_dan_mesafeler, landmark_a_mesafeler)
        self._landmarks: list[tuple[list[float], list[float]]] = []
        if num_landmarks > 0 and graph.city_count > 0:
            self._precompute_landmarks(num_landmarks)

    # ------------------------------------------------------------------
    # 1. DIJKSTRA ALGORİTMASI
    # ------------------------------------------------------------------
    def dijkstra(
        self,
        start_id: int,
        end_id: int,
        restrictions: RouteRestrictions | None = None,
    ) -> PathResult:
        res = restrictions or RouteRestrictions()
        if not self._valid_endpoints(start_id, end_id, res):
            return PathResult()

        if start_id == end_id:
            return PathResult(True, 0.0, [start_id], 1)

        n = self.graph.city_count
        dist = [math.inf] * n
        parent = [-1] * n
        dist[start_id] = 0.0

        pq: list[tuple[float, int]] = [(0.0, start_id)]
        visited = 0

        while pq:
            km, u = heapq.heappop(pq)
            if km > dist[u]:
                continue
            visited += 1

            if u == end_id:
                return PathResult(True, km, self._reconstruct(end_id, parent), visited)

            for edge in self.graph.neighbors(u):
                v = edge.to
                if self._is_blocked(u, v, res):
                    continue
                new_km = km + edge.distance
                if new_km < dist[v]:
                    dist[v] = new_km
                    parent[v] = u
                    heapq.heappush(pq, (new_km, v))

        return PathResult(visited_nodes_count=visited)

    # ------------------------------------------------------------------
    # 2. A* ALGORİTMASI (Grafın Kendi Mesafeleriyle ALT Sezgisel Fonksiyonu)
    # ------------------------------------------------------------------
    def astar(
        self,
        start_id: int,
        end_id: int,
        restrictions: RouteRestrictions | None = None,
    ) -> PathResult:
        res = restrictions or RouteRestrictions()
        if not self._valid_endpoints(start_id, end_id, res):
            return PathResult()

        if start_id == end_id:
            return PathResult(True, 0.0, [start_id], 1)

        n = self.graph.city_count
        g_score = [math.inf] * n
        parent = [-1] * n
        g_score[start_id] = 0.0

        pq: list[tuple[float, float, int]] = [
            (self._heuristic(start_id, end_id), 0.0, start_id)
        ]
        visited = 0

        while pq:
            _, g_u, u = heapq.heappop(pq)
            if g_u > g_score[u]:
                continue
            visited += 1

            if u == end_id:
                return PathResult(True, g_u, self._reconstruct(end_id, parent), visited)

            for edge in self.graph.neighbors(u):
                v = edge.to
                if self._is_blocked(u, v, res):
                    continue
                tentative_g = g_u + edge.distance
                if tentative_g < g_score[v]:
                    g_score[v] = tentative_g
                    parent[v] = u
                    f_score = tentative_g + self._heuristic(v, end_id)
                    heapq.heappush(pq, (f_score, tentative_g, v))

        return PathResult(visited_nodes_count=visited)

    # ------------------------------------------------------------------
    # ALT Ön Hesaplama ve Üçgen Eşitsizliği Sezgisel Fonksiyonu
    # ------------------------------------------------------------------
    def _precompute_landmarks(self, num_landmarks: int) -> None:
        """Farthest-point sampling ile k adet referans düğüm seçer."""
        n = self.graph.city_count
        k = min(num_landmarks, n)

        # Yönlü graflarda d(u, L) hesabı için ters komşuluk listesi
        rev_adj: list[list[Edge]] | None = None
        if not self.graph.bidirectional:
            rev_adj = [[] for _ in range(n)]
            for u, v, d in self.graph.edges():
                rev_adj[v].append(Edge(u, d))

        # 0. düğümden en uzak ulaşılabilir düğümü ilk referans (landmark) yap
        seed_dists = self._single_source_distances(0)
        current = max(
            range(n),
            key=lambda i: seed_dists[i] if math.isfinite(seed_dists[i]) else -1.0,
        )

        selected: set[int] = set()
        min_dist_to_set = [math.inf] * n

        for _ in range(k):
            selected.add(current)
            d_from = self._single_source_distances(current)
            d_to = (
                d_from
                if self.graph.bidirectional
                else self._single_source_distances(current, rev_adj)
            )
            self._landmarks.append((d_from, d_to))

            # Seçilmiş referans kümesine en uzak bir sonraki düğümü belirle
            next_node = -1
            farthest = -1.0
            for v in range(n):
                if d_from[v] < min_dist_to_set[v]:
                    min_dist_to_set[v] = d_from[v]
                if v not in selected and math.isfinite(min_dist_to_set[v]):
                    if min_dist_to_set[v] > farthest:
                        farthest = min_dist_to_set[v]
                        next_node = v

            if next_node == -1:
                break
            current = next_node

    def _single_source_distances(
        self, source: int, custom_adj: list[list[Edge]] | None = None
    ) -> list[float]:
        """Tek bir düğümden diğer tüm düğümlere olan en kısa mesafe dizisini döndürür."""
        n = self.graph.city_count
        dist = [math.inf] * n
        dist[source] = 0.0
        pq: list[tuple[float, int]] = [(0.0, source)]

        while pq:
            km, u = heapq.heappop(pq)
            if km > dist[u]:
                continue
            neighbors = custom_adj[u] if custom_adj is not None else self.graph.neighbors(u)
            for edge in neighbors:
                new_km = km + edge.distance
                if new_km < dist[edge.to]:
                    dist[edge.to] = new_km
                    heapq.heappush(pq, (new_km, edge.to))
        return dist

    def _heuristic(self, u: int, goal: int) -> float:
        """Üçgen eşitsizliği ile u -> goal kalan mesafe alt sınırını döndürür."""
        best = 0.0
        for d_from, d_to in self._landmarks:
            if math.isfinite(d_from[goal]) and math.isfinite(d_from[u]):
                diff = d_from[goal] - d_from[u]
                if diff > best:
                    best = diff
            if math.isfinite(d_to[u]) and math.isfinite(d_to[goal]):
                diff = d_to[u] - d_to[goal]
                if diff > best:
                    best = diff
        return best

    # ------------------------------------------------------------------
    # Yardımcılar
    # ------------------------------------------------------------------
    def _valid_endpoints(self, start_id: int, end_id: int, res: RouteRestrictions) -> bool:
        n = self.graph.city_count
        if not (0 <= start_id < n and 0 <= end_id < n):
            return False
        return start_id not in res.blocked_cities and end_id not in res.blocked_cities

    def _is_blocked(self, u: int, v: int, res: RouteRestrictions) -> bool:
        if v in res.blocked_cities:
            return True
        if (u, v) in res.blocked_roads:
            return True
        if self.graph.bidirectional and (v, u) in res.blocked_roads:
            return True
        return False

    @staticmethod
    def _reconstruct(end_id: int, parent: list[int]) -> list[int]:
        path: list[int] = []
        curr = end_id
        while curr != -1:
            path.append(curr)
            curr = parent[curr]
        path.reverse()
        return path
    # Önceki ConsoleUI sürümü için takma adlar.
    find_shortest_path = dijkstra
    a_star = astar
