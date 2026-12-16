"""Üç tekrarlı deneylerden siyah-beyaz baskı için grafikler üretir."""
import csv
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter

out = Path(__file__).resolve().parent / "sonuclar"
with (out / "performans_ortalama.csv").open(encoding="utf-8-sig") as file:
    rows = list(csv.DictReader(file))

styles = [
    ("C++", "dijkstra", "-", "o", "black"),
    ("C++", "astar", "--", "s", "black"),
    ("Python", "dijkstra", "-.", "^", "0.32"),
    ("Python", "astar", ":", "D", "0.32"),
]
plt.rcParams.update({"font.size": 13, "axes.spines.top": False,
                     "axes.spines.right": False, "axes.spines.left": False,
                     "axes.spines.bottom": False})
for filename, specs in [
    ("sure_bellek", [("sure_us", "Sorgu süresi (µs, logaritmik)"),
                     ("tepe_MiB", "En yüksek bellek kullanımı (MiB)")]),
    ("islemci", [("cpu_us", "İşlemci süresi (µs, logaritmik)"),
                 ("cpu_yuzde", "İşlemci kullanımı (%)")]),
    ("hazirlik", [("yukleme_ms", "Grafı yükleme süresi (ms)"),
                  ("hazirlik_ms", "ALT hazırlık süresi (ms)")])]:
    fig, axes = plt.subplots(1, 2, figsize=(12, 4.8))
    fig.subplots_adjust(top=.86, bottom=.29, wspace=.24, left=.08, right=.97)
    for ax, (key, label) in zip(axes, specs):
        for lang, algo, style, mark, color in styles:
            if filename == "hazirlik" and (algo == "astar") != (key == "hazirlik_ms"):
                continue
            data = sorted((int(r["sehir"]), float(r[key])) for r in rows
                          if r["dil"] == lang and r["algoritma"] == algo)
            name = lang
            if filename != "hazirlik":
                name += " · A*" if algo == "astar" else " · Dijkstra"
            else:
                style, mark = ("-", "o") if lang == "C++" else ("--", "^")
            ax.plot([f"{n:,}".replace(",", ".") for n, v in data],
                    [v for n, v in data], color=color, ls=style, marker=mark,
                    lw=2.3, ms=7, mfc="white" if algo == "astar" and filename != "hazirlik" else color,
                    mew=1.6, label=name)
        if key in ("sure_us", "cpu_us"):
            ax.set_yscale("log")
            ax.set_yticks([1,10,100,1000,10000])
            ax.yaxis.set_major_formatter(FuncFormatter(lambda y, _: f"{y:,.0f}".replace(",", ".")))
        elif key == "cpu_yuzde":
            ax.set_ylim(90,103)
            ax.set_yticks([90,93,96,99,102])
        else:
            ax.set_ylim(bottom=0)
        ax.grid(axis="y", color=".83", lw=.8)
        ax.tick_params(length=0, pad=6)
        ax.set_title(label, loc="left", fontsize=14, weight="bold", pad=10)
        ax.set_xlabel("Şehir sayısı", labelpad=6)
    fig.legend(*axes[0].get_legend_handles_labels(), loc="lower center",
               ncol=4, frameon=False, handlelength=3)
    fig.savefig(out / (filename+".png"), dpi=200)
    plt.close(fig)

