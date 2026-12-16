"""
main.py — 4. Kişi: Entegrasyon ve Menü Akışı (Python)
Hazırlayan: Metin Emre Koyuncu (23052614)
MTM4661 Nesneye Yönelik İleri Programlama — Şehirler Arası En Kısa Yol

Graph (1. Görev), PathFinder (2. Görev: Dijkstra + ALT tabanlı A*) ve
RouteManager (3. Görev: ara duraklar, kapalı şehir/yol, süre ölçümü)
sınıflarını ConsoleUI ile birbirine bağlar ve menü akışını yönetir.

Kullanım
    python main.py                                   # varsayılan veri: data/sehirler.csv
    python main.py veri.csv                          # başka bir veri dosyası
    python main.py --sorgu İstanbul Van              # menüsüz tek sorgu (Dijkstra)
    python main.py --sorgu İstanbul Van --algoritma astar
"""
from __future__ import annotations

import argparse
import os
import sys
import time
from typing import Optional

from console_ui import ConsoleUI, format_km
from graph import Graph                    # 1. Görev
from pathfinder import PathFinder          # 2. Görev
from route_manager import RouteManager     # 3. Görev

BURASI = os.path.dirname(os.path.abspath(__file__))
VARSAYILAN_VERI = os.path.join(BURASI, "data", "sehirler.csv")
INF = float("inf")
ALGORITMALAR = ("Dijkstra", "A*")


# -------------------------------------------------------- sonuç uyumlandırma
def sonucu_ac(sonuc) -> tuple[float, list[int], Optional[int]]:
    """PathResult'ı (mesafe, rota, ziyaret) üçlüsüne çevirir.

    PathResult'ın asıl alanları total_distance / path_ids / visited_nodes_count'tur;
    distance / path / visited kısa adları da tanımlıdır. Demet de kabul edilir.
    """
    if sonuc is None:
        return INF, [], None
    if isinstance(sonuc, tuple):
        mesafe, yol = sonuc[0], sonuc[1]
        ziyaret = sonuc[2] if len(sonuc) > 2 else None
    else:
        mesafe = getattr(sonuc, "total_distance", getattr(sonuc, "distance", INF))
        yol = getattr(sonuc, "path_ids", getattr(sonuc, "path", []))
        ziyaret = getattr(sonuc, "visited_nodes_count", getattr(sonuc, "visited", None))
        if getattr(sonuc, "found", True) is False:
            mesafe, yol = INF, []
    if mesafe is None or mesafe < 0:
        mesafe = INF
    return mesafe, list(yol or []), ziyaret


class Uygulama:
    """Menü akışını yöneten kontrol sınıfı."""

    def __init__(self, ui: Optional[ConsoleUI] = None):
        self.ui = ui or ConsoleUI(None)
        self.graph: Optional[Graph] = None
        self.finder: Optional[PathFinder] = None
        self.manager: Optional[RouteManager] = None
        self.algoritma = "Dijkstra"
        self.hazirlik_ms = 0.0     # PathFinder'ın A* (ALT) ön hesaplama süresi

    # ------------------------------------------------------------- yükleme
    def veri_yukle(self, dosya: str) -> bool:
        if not os.path.isfile(dosya):
            self.ui.error(f"Veri dosyası bulunamadı: {dosya}")
            return False
        graph = Graph()
        t0 = time.perf_counter()
        try:
            graph.load_from_file(dosya)
        except (OSError, UnicodeDecodeError, ValueError) as e:
            self.ui.error(f"Veri dosyası okunamadı: {e}")
            return False
        yukleme_ms = (time.perf_counter() - t0) * 1000
        if graph.city_count == 0:
            self.ui.error("Dosyada geçerli şehir/yol verisi yok.")
            return False

        # Graf her yüklendiğinde PathFinder yeniden kurulur: A*'ın ALT tabloları
        # grafın mesafelerinden önceden hesaplanır (3. kişinin devir notu).
        t0 = time.perf_counter()
        finder = PathFinder(graph)
        self.hazirlik_ms = (time.perf_counter() - t0) * 1000
        self.graph, self.finder = graph, finder
        self.manager = RouteManager(graph, finder)
        self.ui.set_graph(graph)

        self.ui.info(f"{os.path.basename(dosya)} yüklendi: {graph.city_count} şehir, "
                     f"{graph.edge_count} yol (yükleme {yukleme_ms:.2f} ms, "
                     f"A* ön hesaplama {self.hazirlik_ms:.2f} ms)")
        if graph.skipped_lines:
            satir, sebep = graph.skipped_lines[0]
            self.ui.error(f"{len(graph.skipped_lines)} hatalı satır atlandı "
                          f"(ilk: satır {satir}, {sebep})")
        return True

    # --------------------------------------------------------- menü akışı
    def menu(self) -> list[tuple[str, str]]:
        return [
            ("1", "En kısa rota (A -> B)"),
            ("2", "Ara duraklı rota (A -> ara durak(lar) -> B)"),
            ("3", "Şehir kapatarak alternatif rota"),
            ("4", "Yol kapatarak alternatif rota"),
            ("5", "Performans ölçümü (süre + ziyaret edilen düğüm)"),
            ("6", "Algoritma karşılaştırması (Dijkstra / A*)"),
            ("7", "Şehirleri listele"),
            ("8", "Farklı veri dosyası yükle"),
            ("9", f"Algoritma seç (şu an: {self.algoritma})"),
            ("0", "Çıkış"),
        ]

    def calistir(self) -> None:
        islemler = {
            "1": self.en_kisa_rota, "2": self.ara_duragli_rota,
            "3": self.sehir_kapatarak, "4": self.yol_kapatarak,
            "5": self.performans, "6": self.algoritma_karsilastir,
            "7": self.ui.print_city_list, "8": self.dosya_degistir,
            "9": self.algoritma_sec,
        }
        while True:
            self.ui.print_menu("ŞEHİRLER ARASI EN KISA YOL — ANA MENÜ", self.menu())
            secim = self.ui.ask("Seçiminiz: ")
            if secim is None or secim.strip() == "0":
                self.ui.print("Güle güle!")
                return
            islem = islemler.get(secim.strip())
            if islem is None:
                self.ui.error("Geçersiz seçim, lütfen 0-9 arası bir değer giriniz.")
                continue
            try:
                islem()
            except ValueError as e:
                # RouteManager geçersiz algoritma / kapalı yol için ValueError fırlatır
                self.ui.error(f"İşlem yapılamadı: {e}")

    # ------------------------------------------------------------ işlemler
    def _hesapla(self, s: int, e: int, algoritma: Optional[str] = None, **kisitlar):
        """Tek rota sorgusu: RouteManager.measure -> (PathResult, mikrosaniye)."""
        return self.manager.measure(s, e, algorithm=algoritma or self.algoritma, **kisitlar)

    def _rota_goster(self, sonuc, baslik: str, sure_us: Optional[float] = None) -> None:
        mesafe, yol, ziyaret = sonucu_ac(sonuc)
        self.ui.print_route(yol, mesafe, f"{baslik} — {self.algoritma}")
        if sure_us is not None or ziyaret is not None:
            self.ui.print_performance(sure_us, ziyaret)

    def _iki_sehir(self) -> Optional[tuple[int, int]]:
        s = self.ui.ask_city("Başlangıç şehri")
        if s is None:
            return None
        e = self.ui.ask_city("Varış şehri", exclude=[s])
        if e is None:
            return None
        return s, e

    def _adlar(self, ids) -> str:
        return ", ".join(self.graph.get_name(i) for i in ids)

    def en_kisa_rota(self) -> None:
        secim = self._iki_sehir()
        if secim:
            sonuc, us = self._hesapla(*secim)
            self._rota_goster(sonuc, "EN KISA ROTA", us)

    def ara_duragli_rota(self) -> None:
        secim = self._iki_sehir()
        if not secim:
            return
        duraklar = self.ui.ask_city_list("Ara durak", exclude=secim)
        if duraklar:
            s, e = secim
            sonuc, us = self._hesapla(s, e, waypoints=duraklar)
            self._rota_goster(sonuc, f"ARA DURAKLI ROTA ({self._adlar(duraklar)} üzerinden)", us)

    def sehir_kapatarak(self) -> None:
        secim = self._iki_sehir()
        if not secim:
            return
        kapali = self.ui.ask_city_list("Kapatılacak şehir", exclude=secim)
        if kapali:
            s, e = secim
            normal, _ = self._hesapla(s, e)
            self._rota_goster(normal, "NORMAL ROTA")
            sonuc, us = self._hesapla(s, e, blocked_cities=set(kapali))
            self._rota_goster(sonuc, f"ALTERNATİF ROTA ({self._adlar(kapali)} kapalı)", us)

    def yol_kapatarak(self) -> None:
        secim = self._iki_sehir()
        if not secim:
            return
        yollar: list[tuple[int, int]] = []
        self.ui.print("  Kapatılacak yolların iki ucunu giriniz (bitirmek için boş Enter).")
        while True:
            a = self.ui.ask_city(f"  {len(yollar) + 1}. yolun 1. ucu", allow_empty=bool(yollar))
            if a is None:
                return                                   # iptal
            if a == ConsoleUI.BOS:
                break                                    # liste bitti
            b = self.ui.ask_city(f"  {len(yollar) + 1}. yolun 2. ucu", exclude=[a])
            if b is None:
                return
            if self.ui.edge_distance(a, b) is None:
                self.ui.error(f"{self.graph.get_name(a)} ile {self.graph.get_name(b)} arasında "
                              "doğrudan yol yok; başka bir yol giriniz.")
                continue
            yollar.append((a, b))
        s, e = secim
        normal, _ = self._hesapla(s, e)
        self._rota_goster(normal, "NORMAL ROTA")
        sonuc, us = self._hesapla(s, e, blocked_roads=set(yollar))
        adlar = ", ".join(f"{self.graph.get_name(a)} - {self.graph.get_name(b)}" for a, b in yollar)
        self._rota_goster(sonuc, f"ALTERNATİF ROTA ({adlar} yolu kapalı)", us)

    def performans(self) -> None:
        secim = self._iki_sehir()
        if not secim:
            return
        tekrar = self.ui.ask_int("Kaç kez çalıştırılsın? (1-1000): ", 1, 1000)
        if tekrar is None:
            return
        sureler, sonuc = [], None
        for _ in range(tekrar):
            sonuc, sure = self._hesapla(*secim)
            sureler.append(sure)
        _, _, ziyaret = sonucu_ac(sonuc)
        self._rota_goster(sonuc, "PERFORMANS ÖLÇÜMÜ", None)
        self.ui.print_performance(sum(sureler) / len(sureler), ziyaret, {
            "Algoritma": self.algoritma,
            "Tekrar sayısı": tekrar,
            "En kısa süre": f"{min(sureler):.1f} µs",
            "En uzun süre": f"{max(sureler):.1f} µs",
            "A* ön hesaplama": f"{self.hazirlik_ms:.2f} ms (bir kez, yüklemede)",
            "Graf boyutu": f"{self.graph.city_count} şehir",
        })

    def algoritma_karsilastir(self) -> None:
        secim = self._iki_sehir()
        if not secim:
            return
        self.ui.print_header("ALGORİTMA KARŞILAŞTIRMASI")
        self.ui.print(f"  {'Algoritma':<12}{'Mesafe':>12}{'Süre (µs)':>14}{'Ziyaret':>10}")
        mesafeler = []
        for ad in ALGORITMALAR:            # iki algoritmaya aynı sorgu verilir
            sonuc, sure = self._hesapla(*secim, algoritma=ad)
            mesafe, _, ziyaret = sonucu_ac(sonuc)
            mesafeler.append(mesafe)
            m = "-" if mesafe == INF else format_km(mesafe)
            self.ui.print(f"  {ad:<12}{m:>12}{sure:>14.1f}"
                          f"{ziyaret if ziyaret is not None else '-':>10}")
        self.ui.print()
        if len(set(mesafeler)) == 1:
            self.ui.info("İki algoritma da aynı en kısa mesafeyi buldu.")
        else:
            self.ui.error("Algoritmaların bulduğu mesafeler farklı!")
        self.ui.print(f"  Not: A* için ön hesaplama yüklemede bir kez yapıldı "
                      f"({self.hazirlik_ms:.2f} ms); süreye dâhil değildir.")

    def algoritma_sec(self) -> None:
        self.ui.print("  [1] Dijkstra   [2] A* (ALT sezgisel fonksiyonu)")
        secim = self.ui.ask_int("Algoritma (1-2): ", 1, 2)
        if secim is not None:
            self.algoritma = ALGORITMALAR[secim - 1]
            self.ui.info(f"Algoritma: {self.algoritma}")

    def dosya_degistir(self) -> None:
        yol = self.ui.ask("Veri dosyasının yolu: ")
        if yol and yol.strip():
            self.veri_yukle(yol.strip().strip('"'))


# ------------------------------------------------------------------------- giriş
def main(argv: Optional[list[str]] = None) -> int:
    for akis in (sys.stdout, sys.stderr):      # Windows konsolunda Türkçe karakterler
        try:
            akis.reconfigure(encoding="utf-8")
        except (AttributeError, ValueError):
            pass

    p = argparse.ArgumentParser(description="Şehirler arası en kısa yol bulma")
    p.add_argument("veri", nargs="?", default=VARSAYILAN_VERI, help="CSV/TXT veri dosyası")
    p.add_argument("--sorgu", nargs=2, metavar=("BASLANGIC", "VARIS"),
                   help="menü açmadan tek bir rota hesapla")
    p.add_argument("--algoritma", choices=["dijkstra", "astar"], default="dijkstra",
                   help="--sorgu için algoritma (varsayılan: dijkstra)")
    args = p.parse_args(argv)

    app = Uygulama()
    if not app.veri_yukle(args.veri):
        return 1
    app.algoritma = "A*" if args.algoritma == "astar" else "Dijkstra"

    if args.sorgu:
        ids = []
        for ad in args.sorgu:
            cid, oneri = app.ui.resolve_city(ad)
            if cid is None:
                app.ui.error(f"'{ad}' bulunamadı." + (f" Öneri: {', '.join(oneri)}" if oneri else ""))
                return 2
            ids.append(cid)
        sonuc, us = app._hesapla(*ids)
        app._rota_goster(sonuc, "EN KISA ROTA", us)
        return 0 if sonucu_ac(sonuc)[0] != INF else 3

    app.calistir()
    return 0


if __name__ == "__main__":
    sys.exit(main())
