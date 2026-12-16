#include "RouteManager.h"
#include <iostream>
#include <iomanip>
int main() {
    Graph g;
    if (!g.loadFromFile("data/turkiye.csv")) return 1;
    RouteManager manager(g);
    int a,s,t,n,u,v;
    while(std::cin >> a >> s >> t) {
        RouteRequest req;
        req.startCity=g.getName(s);
        req.endCity=g.getName(t);
        req.algorithm=a ? Algorithm::AStar : Algorithm::Dijkstra;
        req.benchmarkIterations=1;
        for(std::cin>>n;n>0;--n){std::cin>>u;req.viaCities.push_back(g.getName(u));}
        for(std::cin>>n;n>0;--n){std::cin>>u;req.blockedCities.push_back(g.getName(u));}
        for(std::cin>>n;n>0;--n){
            std::cin>>u>>v;
            req.blockedRoads.emplace_back(g.getName(u),g.getName(v));
        }
        auto r=manager.planRoute(req);
        std::cout<<r.found<<" "<<std::setprecision(17)<<r.totalDistance<<" "<<r.visitedNodesCount;
        for(int id:r.pathIds)std::cout<<" "<<id;
        std::cout<<"\n";
    }
}
