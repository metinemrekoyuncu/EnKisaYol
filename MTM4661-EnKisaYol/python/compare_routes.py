"""C++ ve Python RouteManager sonuçlarını aynı isteklerle karşılaştırır."""
from pathlib import Path
from subprocess import run
from graph import Graph
from route_manager import RouteManager

root = Path(__file__).resolve().parent
cpp = root.parent / "cpp"
if not cpp.exists():
    cpp = root.parent / "Cpp_dorduncu_asama"
g = Graph.from_file(root / "data/sehirler.csv")
manager = RouteManager(g)
i,k,a,b,s,z,t,m = map(g.get_id, ["İstanbul","Kütahya","Ankara","Bolu","Sakarya","İzmir","Antalya","Konya"])
requests = [(start,end,[k],[],[]) for start in range(g.city_count) for end in range(g.city_count)]
extra = [(i,a,[k],[b],[]),(i,a,[k],[],[(s,b)]),(i,a,[k,b],[],[]),
         (i,a,[k,k],[],[]),(i,i,[k],[],[]),(i,a,[k],[k],[]),(z,t,[m],[],[]),
         (i,a,[k],[],[(e.to,a) for e in g.neighbors(a)]),(i,a,[k,s],[b],[(i,s)]),
         (i,a,[k],[],[(b,s)])]
requests += extra
for alg,name in enumerate(["dijkstra","astar"]):
    lines = []
    for start,end,via,cities,roads in requests:
        args = [alg,start,end,len(via),*via,len(cities),*cities,len(roads)]
        for road in roads:
            args.extend(road)
        lines.append(" ".join(map(str,args)))
    result = run([str(cpp/"compare_routes.exe")], cwd=cpp, input="\n".join(lines)+"\n",
                 text=True,capture_output=True,check=True)
    rows = result.stdout.splitlines()
    if len(rows)!=len(requests):
        raise RuntimeError("Eksik sonuç")
    for req,line in zip(requests,rows):
        start,end,via,cities,roads = req
        p = manager.route(start,end,waypoints=via,blocked_cities=cities,
                          blocked_roads=roads,algorithm=name)
        ok,km,visits,*ids = line.split()
        expected = (p.found,p.total_distance,p.visited_nodes_count,p.path_ids)
        actual = (bool(int(ok)),float(km),int(visits),list(map(int,ids)))
        if expected!=actual:
            raise AssertionError((name,req,expected,actual))
        if (start,end,via,cities,roads)==(i,a,[k],[],[]):
            if p.total_distance!=793: raise AssertionError(expected)
            print(name, p.total_distance,p.visited_nodes_count," -> ".join(map(g.get_name,p.path_ids)))
    print(name,len(rows),"eşleşme")
