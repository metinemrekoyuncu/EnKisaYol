"""Her deney için üç bağımsız tekrarın aritmetik ortalaması."""
from pathlib import Path
from statistics import mean
import csv

OUT = Path(__file__).resolve().parent / "sonuclar"


def summarize(tag=""):
    for source, keys, fields in [
        ("performans", ["dil","algoritma","sehir","yol"],
         "yukleme_ms hazirlik_ms sure_us cpu_us cpu_yuzde tepe_MiB ziyaret".split()),
        ("derleme", ["dil"], ["sure_ms"])
    ]:
        groups = {}
        with (OUT/f"{source}{tag}.csv").open(encoding="utf-8-sig") as f:
            for row in csv.DictReader(f):
                groups.setdefault(tuple(row[k] for k in keys), []).append(row)
        with (OUT/f"{source}_ortalama{tag}.csv").open("w", encoding="utf-8-sig", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(keys + fields)
            for key, rows in groups.items():
                if sorted(r["tekrar"] for r in rows) != ["1","2","3"]:
                    raise ValueError(f"Üç tekrar gerekli: {key}")
                writer.writerow([*key, *(round(mean(float(r[k]) for r in rows),6)
                                          for k in fields)])


if __name__ == "__main__":
    summarize()
