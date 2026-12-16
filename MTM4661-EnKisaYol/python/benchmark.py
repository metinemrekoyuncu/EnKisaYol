"""Windows için tekrarlanabilir çalışma ve derleme deneyleri."""
import argparse
import csv
import os
from pathlib import Path
import platform
import subprocess
import sys
from tempfile import TemporaryDirectory
from time import perf_counter
from generate_graph import generate, write_csv

ROOT = Path(__file__).resolve().parent
FIELDS = "dil algoritma tekrar sehir yol yukleme_ms hazirlik_ms sorgu_adedi sure_us cpu_us cpu_yuzde tepe_MiB ziyaret".split()
FIELDS += [f"km{i}" for i in range(1, 9)]


def run(cmd, cwd):
    return subprocess.check_output(cmd, cwd=cwd, text=True).strip()


def compile_python(work, trial):
    # Standart kütüphanenin önbelleğini değiştirmeden yalnızca proje dosyalarını derle.
    import py_compile
    start = perf_counter()
    for name in ("graph", "pathfinder", "worker"):
        py_compile.compile(str(ROOT/f"{name}.py"), str(work/f"{name}{trial}.pyc"),
                           doraise=True)
    return (perf_counter()-start)*1000


def benchmark(python_only):
    out = ROOT / "sonuclar"
    out.mkdir(exist_ok=True)
    python = sys.executable
    builds = []
    rows = []
    tag = "_python" if python_only else ""
    with TemporaryDirectory(dir=ROOT) as temp:
        work = Path(temp)
        cpp = ROOT / "cpp_reference"
        exe = work / "reference.exe"
        import winreg
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DESCRIPTION\System\CentralProcessor\0") as key:
            model = winreg.QueryValueEx(key, "ProcessorNameString")[0]
        version = [model, platform.platform(), platform.processor(), str(os.cpu_count())+" mantıksal CPU",
                   f"CPython {platform.python_version()}"]
        if not python_only:
            version.append(run(["g++", "--version"], cpp).splitlines()[0])
        for trial in range(1, 4):
            builds.append(["CPython", trial, compile_python(work, trial)])
            if not python_only:
                start = perf_counter()
                run(["g++", "-std=c++17", "-O2", "Graph.cpp", "PathFinder.cpp",
                     "worker.cpp", "-lpsapi", "-o", exe], cpp)
                builds.append(["C++", trial, (perf_counter()-start)*1000])
        for n in (81, 1000, 5000, 10000):
            file = work / "input.csv"
            if n == 81:
                file.write_bytes((ROOT / "data/sehirler.csv").read_bytes())
            else:
                write_csv(file, generate(n))
            cases = [("Python", a, [python, "-B", ROOT/"worker.py", file.name, a])
                     for a in ("dijkstra", "astar")]
            if not python_only:
                cases.extend(("C++", a, [exe, file.name, a]) for a in ("dijkstra", "astar"))
            expected = None
            for trial in range(1, 4):
                for lang, algo, cmd in cases:
                    values = run(cmd, work).split()
                    if len(values)!=18 or int(values[0]) != n:
                        raise ValueError(values)
                    signature = values[:2] + values[-8:]
                    if expected is not None and expected != signature:
                        raise ValueError((expected,signature))
                    expected = signature
                    rows.append([lang, algo, trial, *values])
                cases = cases[1:] + cases[:1]
            print(n, "tamam", flush=True)
    for name, header, data in [("performans", FIELDS, rows),
                                ("derleme", ["dil","tekrar","sure_ms"], builds)]:
        with (out/f"{name}{tag}.csv").open("w", encoding="utf-8-sig", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(header)
            writer.writerows(data)
    (out/f"ortam{tag}.txt").write_text("\n".join(version), encoding="utf8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--python-only", action="store_true")
    only = parser.parse_args().python_only
    benchmark(only)
    from ozet import summarize
    summarize("_python" if only else "")
