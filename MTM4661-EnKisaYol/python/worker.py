"""Windows ölçüm işçisi. Her senaryo ayrı bir süreçte çalıştırılır."""
import ctypes as ct
import sys
from time import perf_counter, process_time
from graph import Graph
from pathfinder import PathFinder



def peak_mib():
    class Counters(ct.Structure):
        _fields_ = [("cb", ct.c_uint32), ("faults", ct.c_uint32),
                    ("peak", ct.c_size_t), ("working", ct.c_size_t),
                    ("rest", ct.c_size_t * 6)]
    counters = Counters()
    counters.cb = ct.sizeof(counters)
    if not ct.windll.psapi.GetProcessMemoryInfo(ct.c_void_p(-1), ct.byref(counters), counters.cb):
        raise ct.WinError()
    return counters.peak / 1048576


def run(filename, algorithm):
    t = perf_counter()
    g = Graph.from_file(filename)
    t1 = perf_counter()
    finder = PathFinder(g, 4 if algorithm == "astar" else 0)
    search = finder.astar if algorithm == "astar" else finder.dijkstra
    t2 = perf_counter()
    n = g.city_count
    pairs = [(i*n//16, n-1-i*n//16) for i in range(8)]

    def batch():
        return [search(a, b) for a,b in pairs]

    warm = batch()
    assert all(r.found for r in warm)
    count = 0
    cpu = process_time()
    start = perf_counter()
    while True:
        batch()
        count += len(pairs)
        elapsed = perf_counter()-start
        if elapsed >= 0.35:
            break
    cpu = process_time()-cpu
    print(n, g.edge_count, (t1-t)*1000, (t2-t1)*1000, count,
          elapsed*1e6/count, cpu*1e6/count, 100*cpu/elapsed, peak_mib(),
          sum(r.visited_nodes_count for r in warm)/8,
          *(int(r.total_distance) for r in warm))


if __name__ == "__main__":
    run(*sys.argv[1:])
