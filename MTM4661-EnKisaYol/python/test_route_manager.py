import unittest
from pathlib import Path
from graph import Graph
from path_finder import PathFinder
from route_manager import RouteManager


class RouteTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.g = Graph.from_file(Path(__file__).parent / "data/sehirler.csv")
        cls.m = RouteManager(cls.g, PathFinder(cls.g))

    def test_real_routes(self):
        i,a,b,s,z,k,t = map(self.g.get_id, [
            "İstanbul","Ankara","Bolu","Sakarya","İzmir","Konya","Antalya"])
        for alg in ["Dijkstra", "A*"]:
            self.assertEqual(self.m.route_avoiding_city(i,a,b,alg).distance,721)
            self.assertEqual(self.m.route_avoiding_road(i,a,b,s,alg).distance,475)
            via = self.m.route_via(z,k,t,alg)
            self.assertEqual(via.distance,894)
            self.assertEqual(via.path.count(k),1)
            r,us = self.m.measure(i,a,algorithm=alg)
            self.assertEqual(r.distance,473)
            self.assertGreaterEqual(us,0)

    def test_all_pairs(self):
        for i in range(self.g.city_count):
            for j in range(self.g.city_count):
                d = self.m.route(i,j)
                a = self.m.route(i,j,algorithm="astar")
                self.assertTrue(a.found and d.found)
                self.assertEqual(d.distance,a.distance)
                self.assertEqual((a.path[0],a.path[-1]),(i,j))

    def test_chain(self):
        g = Graph()
        g.add_road("A","B",1)
        g.add_road("B","C",2)
        g.add_road("B","D",3)
        m = RouteManager(g)
        for alg in ["dijkstra","a_star"]:
            r = m.route(0,3,waypoints=[1,2],algorithm=alg)
            self.assertEqual(r.path,[0,1,2,1,3])
            self.assertEqual(r.distance,8)
            self.assertEqual(r.visited,sum(m.route(a,b,algorithm=alg).visited
                                            for a,b in [(0,1),(1,2),(2,3)]))
            fail = m.route(0,3,waypoints=[2],blocked_roads=[(3,1)],algorithm=alg)
            self.assertFalse(fail.found)
            self.assertEqual(fail.path,[])
            self.assertGreater(fail.visited,0)
            self.assertFalse(m.route(0,3,waypoints=[2],blocked_cities=[2],algorithm=alg).found)

    def test_invalid(self):
        self.assertFalse(self.m.route(-1,2).found)
        self.assertEqual(self.m.route(1,1).path,[1])
        with self.assertRaises(ValueError):
            self.m.route(1,2,algorithm="unknown")
        with self.assertRaises(ValueError):
            self.m.route(1,2,blocked_roads=[(2,2)])

    def test_directed(self):
        g = Graph(bidirectional=False)
        g.add_road("A","B",1)
        g.add_road("B","A",2)
        m = RouteManager(g)
        self.assertEqual(m.route_avoiding_road(1,0,0,1,"A*").distance,2)
        self.assertFalse(m.route_avoiding_road(0,1,0,1,"A*").found)
