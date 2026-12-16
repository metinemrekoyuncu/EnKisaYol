"""
graph.py - Graf Veri Yapısı ve Veri Yükleme (1. Kişi, Python)

Şehirler düğüm (node), yollar kenar (edge) olarak modellenir.
  - Şehir adı <-> tam sayı ID eşlemesi: dict[str, int] + list[str]
    (C++ tarafındaki unordered_map<string,int> + vector<string> karşılığı)
  - Komşuluk listesi (adjacency list): list[list[Edge]]
    (C++ tarafındaki vector<vector<Edge>> karşılığı)

Dosya formatı (.csv veya .txt), her satır bir yol:
    kaynak,hedef,mesafe
Ayraç olarak virgül, noktalı virgül (Türkçe Excel) veya tab kabul edilir.
İlk satır başlık olabilir; '#' ile başlayan satırlar yorum sayılır.
"""

from __future__ import annotations

import csv
from dataclasses import dataclass
from typing import Iterator


@dataclass(frozen=True, slots=True)
class Edge:
    """Bir yönlü kenar: hedef şehrin ID'si ve mesafe (km)."""
    to: int
    distance: float


class Graph:
    """Şehirler ve aralarındaki mesafeleri tutan ağırlıklı graf."""

    def __init__(self, bidirectional: bool = True) -> None:
        # bidirectional=True ise her yol iki yönlü eklenir (karayolu varsayımı)
        self.bidirectional = bidirectional
        self._name_to_id: dict[str, int] = {}
        self._id_to_name: list[str] = []
        self._adj: list[list[Edge]] = []
        self._edge_count = 0          # eklenen yol (satır) sayısı
        self.skipped_lines: list[tuple[int, str]] = []  # (satır no, sebep)

    # ------------------------------------------------------------------
    # Şehir (düğüm) işlemleri
    # ------------------------------------------------------------------
    def add_city(self, name: str) -> int:
        """Şehri ekler ve ID'sini döndürür. Zaten varsa mevcut ID'yi döndürür."""
        name = name.strip()
        if not name:
            raise ValueError("Şehir adı boş olamaz")
        city_id = self._name_to_id.get(name)
        if city_id is None:
            city_id = len(self._id_to_name)
            self._name_to_id[name] = city_id
            self._id_to_name.append(name)
            self._adj.append([])
        return city_id

    def get_id(self, name: str) -> int:
        """Şehir adının ID'sini döndürür, şehir yoksa -1 (C++ ile aynı sözleşme)."""
        return self._name_to_id.get(name.strip(), -1)

    def get_name(self, city_id: int) -> str:
        self._check_id(city_id)
        return self._id_to_name[city_id]

    def has_city(self, name: str) -> bool:
        return name.strip() in self._name_to_id

    @property
    def city_count(self) -> int:
        return len(self._id_to_name)

    @property
    def edge_count(self) -> int:
        return self._edge_count

    def city_names(self) -> list[str]:
        return list(self._id_to_name)

    # ------------------------------------------------------------------
    # Kenar (yol) işlemleri
    # ------------------------------------------------------------------
    def add_edge(self, from_id: int, to_id: int, distance: float) -> None:
        """ID'ler üzerinden yol ekler. bidirectional ise ters yönü de ekler."""
        self._check_id(from_id)
        self._check_id(to_id)
        if distance < 0:
            raise ValueError(f"Mesafe negatif olamaz: {distance}")
        if from_id == to_id:
            raise ValueError("Bir şehirden kendisine yol eklenemez")
        # Aynı yol tekrar gelirse C++ gibi yalnızca en kısa kaydı tut.
        for i, old in enumerate(self._adj[from_id]):
            if old.to != to_id:
                continue
            if distance < old.distance:
                self._adj[from_id][i] = Edge(to_id, distance)
                if self.bidirectional:
                    for j, back in enumerate(self._adj[to_id]):
                        if back.to == from_id:
                            self._adj[to_id][j] = Edge(from_id, distance)
                            break
            return
        self._adj[from_id].append(Edge(to_id, distance))
        if self.bidirectional:
            self._adj[to_id].append(Edge(from_id, distance))
        self._edge_count += 1

    def add_road(self, city_a: str, city_b: str, distance: float) -> None:
        """İsimler üzerinden yol ekler; şehirler yoksa otomatik oluşturulur."""
        self.add_edge(self.add_city(city_a), self.add_city(city_b), distance)

    def neighbors(self, city_id: int) -> list[Edge]:
        """Şehrin komşu listesini döndürür (PathFinder bunu kullanır)."""
        self._check_id(city_id)
        return self._adj[city_id]

    def edges(self) -> Iterator[tuple[int, int, float]]:
        """Tüm yönlü kenarları (from, to, distance) olarak gezer."""
        for u, lst in enumerate(self._adj):
            for e in lst:
                yield u, e.to, e.distance

    # ------------------------------------------------------------------
    # Dosyadan yükleme
    # ------------------------------------------------------------------
    def load_from_file(self, filename: str, strict: bool = False) -> int:
        """
        .csv/.txt dosyasından şehir çiftlerini ve mesafeleri okuyup grafa ekler.
        Eklenen yol sayısını döndürür.

        strict=False: hatalı satırlar atlanır ve self.skipped_lines'a yazılır.
        strict=True : ilk hatalı satırda ValueError fırlatılır.
        """
        self.skipped_lines.clear()
        added = 0
        # utf-8-sig: Excel'in eklediği BOM karakterini de temizler
        with open(filename, encoding="utf-8-sig", newline="") as f:
            sample = f.read(4096)
            f.seek(0)
            delimiter = self._detect_delimiter(sample)
            reader = csv.reader(f, delimiter=delimiter)

            for line_no, row in enumerate(reader, start=1):
                row = [c.strip() for c in row]
                if not row or not any(row) or row[0].startswith("#"):
                    continue
                if len(row) < 3:
                    self._bad_line(line_no, "3 sütun bekleniyordu", strict)
                    continue
                a, b, dist_text = row[0], row[1], row[2]
                try:
                    distance = float(dist_text.replace(",", "."))
                except ValueError:
                    if line_no == 1:      # başlık satırı (ör. kaynak,hedef,mesafe)
                        continue
                    self._bad_line(line_no, f"geçersiz mesafe '{dist_text}'", strict)
                    continue
                if not a or not b:
                    self._bad_line(line_no, "boş şehir adı", strict)
                    continue
                if a == b or distance < 0:
                    self._bad_line(line_no, "kendine yol veya negatif mesafe", strict)
                    continue
                before = self.edge_count
                self.add_road(a, b, distance)
                added += self.edge_count - before
        return added

    @classmethod
    def from_file(cls, filename: str, bidirectional: bool = True) -> "Graph":
        g = cls(bidirectional=bidirectional)
        g.load_from_file(filename)
        return g

    # ------------------------------------------------------------------
    # Yardımcılar
    # ------------------------------------------------------------------
    @staticmethod
    def _detect_delimiter(sample: str) -> str:
        first = next((ln for ln in sample.splitlines()
                      if ln.strip() and not ln.lstrip().startswith("#")), "")
        for d in ("\t", ";", ","):
            if d in first:
                return d
        return ","

    def _bad_line(self, line_no: int, reason: str, strict: bool) -> None:
        if strict:
            raise ValueError(f"Satır {line_no}: {reason}")
        self.skipped_lines.append((line_no, reason))

    def _check_id(self, city_id: int) -> None:
        if not 0 <= city_id < len(self._id_to_name):
            raise IndexError(f"Geçersiz şehir ID: {city_id}")

    def __len__(self) -> int:
        return self.city_count

    def __contains__(self, name: str) -> bool:
        return self.has_city(name)

    def __repr__(self) -> str:
        return f"Graph(şehir={self.city_count}, yol={self.edge_count})"

    def print_graph(self) -> None:
        for u, name in enumerate(self._id_to_name):
            komsular = ", ".join(f"{self._id_to_name[e.to]} ({e.distance:g} km)"
                                 for e in self._adj[u])
            print(f"[{u}] {name} -> {komsular}")


if __name__ == "__main__":
    import sys
    path = sys.argv[1] if len(sys.argv) > 1 else "../data/sehirler.csv"
    g = Graph.from_file(path)
    print(g)
    g.print_graph()
    if g.skipped_lines:
        print("Atlanan satırlar:", g.skipped_lines)
