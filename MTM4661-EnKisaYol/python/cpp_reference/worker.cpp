#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include "PathFinder.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <array>
using Clock = std::chrono::steady_clock;
double cpuTime() {
    FILETIME c,e,k,u;
    if (!GetProcessTimes(GetCurrentProcess(), &c,&e,&k,&u)) throw 1;
    auto seconds = [](FILETIME f) {
        return ((static_cast<unsigned long long>(f.dwHighDateTime)<<32) + f.dwLowDateTime)*1e-7;
    };
    return seconds(k)+seconds(u);
}
int main(int argc, char** argv) {
    auto t = Clock::now();
    Graph graph;
    if (argc!=3 || !graph.loadFromFile(argv[1])) return 1;
    auto t1 = Clock::now();
    const bool alt = std::string(argv[2]) == "astar";
    PathFinder finder(graph, alt ? 4 : 0);
    auto t2 = Clock::now();
    int n = graph.getCityCount();
    std::array<std::pair<int,int>,8> pairs;
    for (int i=0; i<8; ++i) pairs[i]={i*n/16,n-1-i*n/16};
    auto batch = [&]() {
        std::array<PathResult,8> results;
        for (int i=0; i<8; ++i)
            results[i]=alt ? finder.aStar(pairs[i].first,pairs[i].second)
                           : finder.findShortestPath(pairs[i].first,pairs[i].second);
        return results;
    };
    auto warm = batch();
    int visits=0;
    for (auto& r:warm) {
        if(!r.found) return 2;
        visits+=r.visitedNodesCount;
    }
    double cpu=cpuTime(), elapsed;
    auto start=Clock::now();
    int count=0;
    do {
        batch();
        count+=8;
        elapsed=std::chrono::duration<double>(Clock::now()-start).count();
    } while (elapsed<0.35);
    cpu=cpuTime()-cpu;
    PROCESS_MEMORY_COUNTERS mem{};
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &mem, sizeof(mem))) return 3;
    std::cout<<std::setprecision(12)<<n<<" "<<graph.getEdgeCount()<<" "
             <<std::chrono::duration<double,std::milli>(t1-t).count()<<" "
             <<std::chrono::duration<double,std::milli>(t2-t1).count()<<" "
             <<count<<" "<<elapsed*1e6/count<<" "<<cpu*1e6/count<<" "
             <<100*cpu/elapsed<<" "<<mem.PeakWorkingSetSize/1048576.0<<" "<<visits/8.0;
    for (auto& r:warm) std::cout<<" "<<r.totalDistance;
}
