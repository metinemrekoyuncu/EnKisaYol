import unittest
from graph import Graph, Edge
class DuplicateRoadTest(unittest.TestCase):
    def test_shortest_duplicate(self):
        g = Graph()
        g.add_road("A", "B", 10)
        g.add_road("B", "A", 4)
        g.add_road("A", "B", 9)
        self.assertEqual(g.edge_count, 1)
        self.assertEqual(g.neighbors(0), [Edge(1,4)])
        self.assertEqual(g.neighbors(1), [Edge(0,4)])

