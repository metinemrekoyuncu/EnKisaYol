#include "ConsoleUI.h"
#include <chrono>
#include <iomanip>
using Clock=std::chrono::steady_clock;
int main(){
 Graph g; if(!g.loadFromFile("data/turkiye.csv")) return 1;
 ConsoleUI ui(g);
 RouteManager m(g);
 for(int k=0;k<4;k++){
  RouteRequest r; r.startCity="İstanbul"; r.endCity="Ankara";r.benchmarkIterations=1;
  if(k==1)r.blockedCities={"Bolu"};
  if(k==2)r.blockedRoads={{"Sakarya","Bolu"}};
  if(k==3){r.startCity="İzmir";r.endCity="Antalya";r.viaCities={"Konya"};}
  for(auto a:{Algorithm::Dijkstra,Algorithm::AStar}){
   r.algorithm=a; auto t=m.planRoute(r);
   std::cerr<<k<<" "<<t.totalDistance<<" "<<t.visitedNodesCount<<"\n";
  }
 }
 for(int x=0;x<3;x++){
  auto a=Clock::now(); int hits=0;
  for(int i=0;i<10000;i++)hits+=(ui.findCity("ISTANBUL")>=0);
  auto b=Clock::now();
  for(int i=0;i<500;i++)hits+=!ui.suggest("Ankra").empty();
  auto c=Clock::now();
  std::cout<<"C++,"<<x+1<<","<<std::chrono::duration<double,std::micro>(b-a).count()/10000<<","<<std::chrono::duration<double,std::micro>(c-b).count()/500<<","<<hits<<"\n";
 }
}
