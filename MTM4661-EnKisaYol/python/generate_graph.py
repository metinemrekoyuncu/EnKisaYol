"""
generate_graph.py - Ölçüm deneyi için rastgele, bağlantılı yol ağı üretir.

Aynı CSV dosyaları hem Python hem C++ programına verilir; böylece iki dil
birebir aynı veri üzerinde karşılaştırılır. Seed sabit olduğu için her
çalıştırmada aynı dosyalar oluşur (tekrarlanabilir deney).

Kullanım:
    python generate_graph.py                  # 100, 1000, 10000, 100000 şehir
    python generate_graph.py 500 5000         # istenen boyutlar
"""

import os
import random
import sys


def generate(n_cities: int, avg_degree: int = 4, seed: int = 42,
             min_km: int = 10, max_km: int = 500) -> list[tuple[str, str, int]]:
    rng = random.Random(seed + n_cities)
    roads: set[tuple[int, int]] = set()

    # 1) Rastgele yayılan ağaç -> graf kesinlikle bağlantılı olur
    for i in range(1, n_cities):
        j = rng.randrange(i)
        roads.add((j, i))

    # 2) Ek yollar: toplam yönsüz yol sayısı ~ n * avg_degree / 2
    target = n_cities * avg_degree // 2
    while len(roads) < target:
        a, b = rng.randrange(n_cities), rng.randrange(n_cities)
        if a != b:
            roads.add((min(a, b), max(a, b)))

    return [(f"Sehir_{a}", f"Sehir_{b}", rng.randint(min_km, max_km))
            for a, b in sorted(roads)]


def write_csv(path: str, roads) -> None:
    with open(path, "w", encoding="utf-8") as f:
        f.write("kaynak,hedef,mesafe_km\n")
        for a, b, d in roads:
            f.write(f"{a},{b},{d}\n")


if __name__ == "__main__":
    sizes = [int(x) for x in sys.argv[1:]] or [100, 1_000, 10_000, 100_000]
    out_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data")
    os.makedirs(out_dir, exist_ok=True)
    for n in sizes:
        roads = generate(n)
        path = os.path.join(out_dir, f"graph_{n}.csv")
        write_csv(path, roads)
        print(f"{path}: {n} şehir, {len(roads)} yol")
