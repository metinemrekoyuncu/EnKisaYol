"""ConsoleUI ve main.py entegrasyon testleri.  Çalıştırma:  python -m unittest -v"""
import io
import os
import unittest

import main
from console_ui import ConsoleUI, format_km, normalize

VERI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data", "sehirler.csv")


def ui_olustur(girdiler, graph=None):
    it = iter(girdiler)
    out = io.StringIO()
    return ConsoleUI(graph, input_func=lambda _p: next(it), out=out), out


class NormalizeTest(unittest.TestCase):
    def test_turkce_buyuk_kucuk(self):
        for yazim in ["İstanbul", "istanbul", "ISTANBUL", "İSTANBUL", "  istanbul ", "Istanbul"]:
            self.assertEqual(normalize(yazim), "istanbul")

    def test_turkce_karakter_katlama(self):
        self.assertEqual(normalize("Şanlıurfa"), normalize("SANLIURFA"))
        self.assertEqual(normalize("Iğdır"), normalize("igdir"))
        self.assertEqual(normalize("Kahramanmaraş"), "kahramanmaras")

    def test_python_lower_sorunu(self):
        # str.lower() Türkçe 'İ' için birleşik nokta ekler; normalize bunu çözer
        self.assertNotEqual("İstanbul".lower(), "istanbul")
        self.assertEqual(normalize("İstanbul"), "istanbul")

    def test_format_km(self):
        self.assertEqual(format_km(1851), "1.851 km")
        self.assertEqual(format_km(100.0), "100 km")
        self.assertEqual(format_km(12.5), "12,5 km")


class ConsoleUITest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.graph = main.Graph()
        cls.graph.load_from_file(VERI)

    def test_resolve(self):
        ui, _ = ui_olustur([], self.graph)
        cid, _ = ui.resolve_city("eskisehir")
        self.assertEqual(self.graph.get_name(cid), "Eskişehir")
        cid, oneriler = ui.resolve_city("Ankra")
        self.assertIsNone(cid)
        self.assertIn("Ankara", oneriler)
        self.assertEqual(ui.resolve_city("kahraman"), (None, ["Kahramanmaraş"]))
        self.assertEqual(ui.resolve_city("Xyzabc"), (None, []))

    def test_ask_city_hatali_sonra_dogru(self):
        ui, out = ui_olustur(["", "Paris", "ankara"], self.graph)
        cid = ui.ask_city("Şehir")
        self.assertEqual(self.graph.get_name(cid), "Ankara")
        self.assertIn("boş olamaz", out.getvalue())
        self.assertIn("'Paris' adında bir şehir bulunamadı", out.getvalue())

    def test_ask_city_oneri_onay(self):
        ui, _ = ui_olustur(["Ankra", "e"], self.graph)
        self.assertEqual(self.graph.get_name(ui.ask_city("Şehir")), "Ankara")

    def test_ask_city_oneri_ret_ve_iptal(self):
        ui, _ = ui_olustur(["Ankra", "h", "q"], self.graph)
        self.assertIsNone(ui.ask_city("Şehir"))

    def test_ask_city_ayni_sehir_engeli(self):
        a = self.graph.get_id("Ankara")
        ui, out = ui_olustur(["ANKARA", "konya"], self.graph)
        self.assertEqual(self.graph.get_name(ui.ask_city("Varış", exclude=[a])), "Konya")
        self.assertIn("zaten seçildi", out.getvalue())

    def test_eof(self):
        def eof(_p):
            raise EOFError
        ui = ConsoleUI(self.graph, input_func=eof, out=io.StringIO())
        self.assertIsNone(ui.ask_city("Şehir"))

    def test_rota_yazdirma(self):
        ui, out = ui_olustur([], self.graph)
        g = self.graph
        yol = [g.get_id("İstanbul"), g.get_id("Kocaeli"), g.get_id("Sakarya")]
        toplam = sum(ui.edge_distance(a, b) for a, b in zip(yol, yol[1:]))
        ui.print_route(yol, toplam)
        s = out.getvalue()
        self.assertIn("İstanbul -> Kocaeli (108 km) -> Sakarya (", s)
        self.assertIn(f"Toplam mesafe : {format_km(toplam)}", s)

    def test_edge_distance(self):
        ui, _ = ui_olustur([], self.graph)
        g = self.graph
        self.assertEqual(ui.edge_distance(g.get_id("İstanbul"), g.get_id("Kocaeli")), 108)
        self.assertIsNone(ui.edge_distance(g.get_id("İstanbul"), g.get_id("Van")))

    def test_gercek_ekip_modulleri(self):
        # main.py ekibin asıl modüllerini kullanmalı (geçici modüller kaldırıldı)
        import graph, pathfinder, route_manager
        self.assertIs(main.Graph, graph.Graph)
        self.assertIs(main.PathFinder, pathfinder.PathFinder)
        self.assertIs(main.RouteManager, route_manager.RouteManager)
        self.assertEqual((self.graph.city_count, self.graph.edge_count), (81, 192))

    def test_ask_city_list(self):
        g = self.graph
        # ilk şehir zorunlu (boş giriş reddedilir), sonra boş Enter listeyi bitirir
        ui, out = ui_olustur(["", "bursa", "BURSA", "eskisehir", ""], g)
        self.assertEqual(ui.ask_city_list("Ara durak"), [g.get_id("Bursa"), g.get_id("Eskişehir")])
        self.assertIn("boş olamaz", out.getvalue())
        self.assertIn("zaten seçildi", out.getvalue())
        ui, _ = ui_olustur(["bursa", "q"], g)
        self.assertIsNone(ui.ask_city_list("Ara durak"))      # iptal

    def test_rota_yok(self):
        ui, out = ui_olustur([], self.graph)
        ui.print_route([], float("inf"))
        self.assertIn("rota bulunamadı", out.getvalue())


class EntegrasyonTest(unittest.TestCase):
    def calistir(self, girdiler):
        ui, out = ui_olustur(girdiler)
        app = main.Uygulama(ui)
        self.assertTrue(app.veri_yukle(VERI))
        app.calistir()
        return out.getvalue()

    def test_menu_tum_akislar(self):
        # Beklenen mesafeler 3. Görev README'sindeki değerlerle aynıdır.
        s = self.calistir([
            "1", "istanbul", "ANKARA",                          # en kısa rota: 473
            "2", "izmir", "antalya", "konya", "",               # ara duraklı: 894
            "3", "istanbul", "ankara", "bolu", "",              # şehir kapatma: 721
            "4", "istanbul", "ankara", "sakarya", "bolu", "",   # yol kapatma: 475
            "5", "edirne", "van", "abc", "3",                   # performans (hatalı sayı)
            "6", "adana", "mersin",                             # algoritma karşılaştırma
            "9", "2",                                           # A* seç
            "1", "istanbul", "ankara",                          # A* ile: 473
            "7", "x", "0"])
        for parca in ["EN KISA ROTA — Dijkstra", "Toplam mesafe : 473 km",
                      "ARA DURAKLI ROTA (Konya üzerinden)", "Toplam mesafe : 894 km",
                      "ALTERNATİF ROTA (Bolu kapalı)", "Toplam mesafe : 721 km",
                      "ALTERNATİF ROTA (Sakarya - Bolu yolu kapalı)", "Toplam mesafe : 475 km",
                      "PERFORMANS ÖLÇÜMÜ", "Tekrar sayısı", "ALGORİTMA KARŞILAŞTIRMASI",
                      "aynı en kısa mesafeyi", "Algoritma: A*", "EN KISA ROTA — A*",
                      "Kayıtlı şehirler (81)", "Geçersiz seçim", "Güle güle!"]:
            self.assertIn(parca, s)
        # Bolu kapalıyken alternatif rotada Bolu geçmemeli
        alt = s.split("ALTERNATİF ROTA (Bolu kapalı)")[1].split("Toplam mesafe")[0]
        self.assertNotIn("Bolu", alt)
        # A* sonucu Dijkstra ile aynı mesafeyi vermeli
        astar = s.split("EN KISA ROTA — A*")[1]
        self.assertIn("Toplam mesafe : 473 km", astar)

    def test_coklu_ara_durak_ve_kapali_sehir(self):
        s = self.calistir(["2", "istanbul", "ankara", "bursa", "eskisehir", "",
                           "3", "istanbul", "ankara", "bolu", "sakarya", "", "0"])
        self.assertIn("ARA DURAKLI ROTA (Bursa, Eskişehir üzerinden)", s)
        self.assertIn("ALTERNATİF ROTA (Bolu, Sakarya kapalı)", s)
        yol = s.split("ARA DURAKLI ROTA (Bursa, Eskişehir üzerinden)")[1].split("Toplam")[0]
        self.assertLess(yol.index("Bursa"), yol.index("Eskişehir"))   # durak sırası korunur

    def test_dogrudan_olmayan_yol_reddedilir(self):
        s = self.calistir(["4", "istanbul", "ankara", "istanbul", "van",
                           "sakarya", "bolu", "", "0"])
        self.assertIn("İstanbul ile Van arasında doğrudan yol yok", s)
        self.assertIn("ALTERNATİF ROTA (Sakarya - Bolu yolu kapalı)", s)

    def test_valueerror_menude_yakalanir(self):
        ui, out = ui_olustur(["1", "istanbul", "ankara", "0"])
        app = main.Uygulama(ui)
        app.veri_yukle(VERI)
        app.algoritma = "Bellman"          # RouteManager bunu ValueError ile reddeder
        app.calistir()                     # program çökmemeli
        self.assertIn("İşlem yapılamadı", out.getvalue())
        self.assertIn("Güle güle!", out.getvalue())

    def test_olmayan_dosya(self):
        ui, out = ui_olustur([])
        self.assertFalse(main.Uygulama(ui).veri_yukle("yok.csv"))
        self.assertIn("bulunamadı", out.getvalue())

    def test_sorgu_modu(self):
        self.assertEqual(main.main([VERI, "--sorgu", "istanbul", "van"]), 0)
        self.assertEqual(main.main([VERI, "--sorgu", "istanbul", "van", "--algoritma", "astar"]), 0)
        self.assertEqual(main.main([VERI, "--sorgu", "istanbul", "Gotham"]), 2)

    def test_sonucu_ac(self):
        self.assertEqual(main.sonucu_ac((10, [0, 1])), (10, [0, 1], None))
        self.assertEqual(main.sonucu_ac(None)[0], float("inf"))
        from pathfinder import PathResult
        self.assertEqual(main.sonucu_ac(PathResult(True, 12.5, [0, 3], 4)), (12.5, [0, 3], 4))
        self.assertEqual(main.sonucu_ac(PathResult())[:2], (float("inf"), []))


if __name__ == "__main__":
    unittest.main()
