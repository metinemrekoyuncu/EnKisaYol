#include "RouteManager.h"
#include <iostream>
int main(){
 Graph g; if(!g.loadFromFile("data/turkiye.csv"))return 1;
 RouteManager m(g); RouteRequest r; r.startCity="İstanbul";r.endCity="Ankara";r.viaCities={"Kütahya"};r.benchmarkIterations=1;
 for(auto a:{Algorithm::Dijkstra,Algorithm::AStar}){
 r.algorithm=a;auto t=m.planRoute(r);std::cout<<t.totalDistance<<" ";for(auto& s:t.pathCityNames)std::cout<<s<<" ";std::cout<<"\n";}
}
