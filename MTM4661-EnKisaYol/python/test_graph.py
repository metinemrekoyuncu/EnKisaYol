"""test_graph.py - Graph sınıfı için birim testleri.  Çalıştırma: python -m unittest test_graph"""

import os
import tempfile
import unittest

from graph import Edge, Graph

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data")

def temp_file(content: str, suffix=".csv") -> str:
    f = tempfile.NamedTemporaryFile("w", suffix=suffix, delete=False, encoding="utf-8")
    f.write(content)
    f.close()
    return f.name


class TestGraph(unittest.TestCase):
    def test_id_mapping(self):
        g = Graph()
        self.assertEqual(g.add_city("İstanbul"), 0)
        self.assertEqual(g.add_city("Ankara"), 1)
        self.assertEqual(g.add_city("İstanbul"), 0)          # tekrar eklenmez
        self.assertEqual(g.get_id("Ankara"), 1)
        self.assertEqual(g.get_id("Yok"), -1)
        self.assertEqual(g.get_name(1), "Ankara")
        self.assertEqual(g.city_count, 2)

    def test_bidirectional_edge(self):
        g = Graph()
        g.add_road("A", "B", 10)
        self.assertEqual(g.neighbors(0), [Edge(1, 10)])
        self.assertEqual(g.neighbors(1), [Edge(0, 10)])
        self.assertEqual(g.edge_count, 1)

    def test_directed_edge(self):
        g = Graph(bidirectional=False)
        g.add_road("A", "B", 10)
        self.assertEqual(g.neighbors(1), [])

    def test_invalid_input(self):
        g = Graph()
        g.add_city("A")
        with self.assertRaises(ValueError):
            g.add_road("A", "B", -5)
        with self.assertRaises(ValueError):
            g.add_road("A", "A", 5)
        with self.assertRaises(IndexError):
            g.neighbors(99)

    def test_load_sample(self):
        g = Graph.from_file(os.path.join(DATA, "sehirler.csv"))
        self.assertEqual(g.edge_count, 192)
        self.assertEqual(g.city_count, 81)
        self.assertTrue("Çanakkale" in g)                      # Türkçe karakter
        ist = g.get_id("İstanbul")
        names = {g.get_name(e.to) for e in g.neighbors(ist)}
        self.assertEqual(names, {"Kocaeli", "Tekirdağ", "Yalova", "Sakarya", "Bursa", "Edirne", "Kırklareli"})
        self.assertEqual(g.skipped_lines, [])

    def test_semicolon_and_bad_lines(self):
        path = temp_file("A;B;10\n# yorum\nB;C;abc\nC;D\n\nC;D;7,5\n", ".txt")
        try:
            g = Graph()
            self.assertEqual(g.load_from_file(path), 2)
            self.assertEqual(g.neighbors(g.get_id("D"))[0].distance, 7.5)
            self.assertEqual([n for n, _ in g.skipped_lines], [3, 4])
            with self.assertRaises(ValueError):
                Graph().load_from_file(path, strict=True)
        finally:
            os.remove(path)


if __name__ == "__main__":
    unittest.main()

