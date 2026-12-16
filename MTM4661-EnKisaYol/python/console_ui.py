"""
console_ui.py — 4. Kişi: Arayüz ve Girdi Doğrulama (Python)
Hazırlayan: Metin Emre Koyuncu (23052614)
MTM4661 Nesneye Yönelik İleri Programlama — Şehirler Arası En Kısa Yol

Sorumluluklar
  * Kullanıcıdan şehir adı almak; büyük/küçük harf ve Türkçe karakter
    duyarsız eşleştirme ("istanbul", "ISTANBUL", "İstanbul" -> İstanbul)
  * Olmayan/hatalı şehir girişinde öneri sunmak ("Ankra" -> Ankara?)
  * Rotayı adım adım ve tablo halinde okunaklı biçimde yazdırmak:
        İstanbul -> Kocaeli (100 km) -> Ankara (450 km)

Sınıf, graf nesnesinden (graph.py, 1. Görev) yalnızca şunları bekler:
    graph.city_names() -> list[str]          (ID sırasına göre)
    graph.neighbors(id) -> list[Edge]        (Edge.to, Edge.distance)
"""
from __future__ import annotations

import difflib
import sys
import unicodedata
from typing import Callable, Iterable, Optional, Sequence, TextIO

# Türkçe karakterleri ASCII karşılığına indirger. Böylece Türkçe klavyesi olmayan
# kullanıcı da "Sanliurfa" yazarak "Şanlıurfa"yı bulabilir.
_TR_CEVIRI = str.maketrans({
    "ç": "c", "Ç": "c", "ğ": "g", "Ğ": "g", "ı": "i", "I": "i", "İ": "i",
    "ö": "o", "Ö": "o", "ş": "s", "Ş": "s", "ü": "u", "Ü": "u",
    "â": "a", "Â": "a", "î": "i", "Î": "i", "û": "u", "Û": "u",
})

IPTAL_KOMUTLARI = {"q", "iptal", "geri", "cikis", "exit"}


def normalize(text: str) -> str:
    """Şehir adını karşılaştırma anahtarına çevirir.

    Python'un str.lower() metodu Türkçe'ye uygun değildir:
        "İ".lower() == "i̇" (i + birleşik nokta U+0307),  "I".lower() == "i" (ı değil)
    Bu yüzden önce Türkçe harfler elle dönüştürülür, sonra casefold uygulanır.
    """
    text = unicodedata.normalize("NFC", text.strip()).translate(_TR_CEVIRI)
    text = text.casefold().replace("̇", "")            # kalan birleşik noktalar
    text = text.replace("-", " ").replace("_", " ")
    return " ".join(text.split())                             # fazla boşlukları sil


def format_km(value: float) -> str:
    """1234.0 -> '1.234 km' (Türkçe binlik ayırıcı)."""
    if value == int(value):
        s = f"{int(value):,}".replace(",", ".")
    else:
        s = f"{value:,.1f}".replace(",", "X").replace(".", ",").replace("X", ".")
    return f"{s} km"


class ConsoleUI:
    """Konsol tabanlı kullanıcı arayüzü (girdi doğrulama + çıktı biçimlendirme)."""

    BOS = -1   # ask_city(allow_empty=True) boş girişte bunu döndürür (geçerli ID'ler >= 0)

    def __init__(self, graph, input_func: Callable[[str], str] = input,
                 out: TextIO | None = None):
        self._input = input_func
        self._out = out or sys.stdout
        self.set_graph(graph)

    # ------------------------------------------------------------------ graf
    def set_graph(self, graph) -> None:
        """Yeni graf yüklendiğinde arama indeksini yeniden kurar."""
        self.graph = graph
        self._names: list[str] = list(graph.city_names()) if graph is not None else []
        self._index: dict[str, list[int]] = {}
        for cid, name in enumerate(self._names):
            self._index.setdefault(normalize(name), []).append(cid)

    # ----------------------------------------------------------- yardımcılar
    def print(self, *args, **kwargs) -> None:
        print(*args, file=self._out, **kwargs)

    def ask(self, prompt: str) -> Optional[str]:
        """Girdi okur. EOF / Ctrl+C durumunda None döner."""
        try:
            return self._input(prompt)
        except (EOFError, KeyboardInterrupt):
            self.print()
            return None

    def confirm(self, prompt: str, default: bool = True) -> bool:
        ans = self.ask(prompt + (" [E/h]: " if default else " [e/H]: "))
        if ans is None:
            return False
        ans = normalize(ans)
        if not ans:
            return default
        return ans in {"e", "evet", "y", "yes"}

    # ---------------------------------------------------- şehir çözümleme
    def resolve_city(self, text: str) -> tuple[Optional[int], list[str]]:
        """Metni şehir ID'sine çevirir.

        Dönüş: (id, oneriler)
          * tam (harf/Türkçe karakter duyarsız) eşleşme -> (id, [])
          * bulunamadı -> (None, benzer şehir adları)
        """
        key = normalize(text)
        if not key:
            return None, []
        ids = self._index.get(key)
        if ids:
            if len(ids) == 1:
                return ids[0], []
            # Normalleştirme sonrası çakışma (ör. "Sırt" / "Sirt"): birebir yazım gerekir
            exact = [i for i in ids if self._names[i] == text.strip()]
            if exact:
                return exact[0], []
            return None, [self._names[i] for i in ids]

        # Ön ek ile benzersiz eşleşme ("kahraman" -> Kahramanmaraş)
        prefix = [k for k in self._index if k.startswith(key)]
        suggestions: list[str] = []
        if len(prefix) == 1:
            # Benzersiz ön ek güçlü bir ipucudur: tek öneri olarak sunulur
            return None, [self._names[i] for i in self._index[prefix[0]]]
        # Yazım hatası toleransı (difflib — Ratcliff/Obershelp benzerliği)
        for k in difflib.get_close_matches(key, list(self._index), n=3, cutoff=0.7):
            for i in self._index[k]:
                if self._names[i] not in suggestions:
                    suggestions.append(self._names[i])
        return None, suggestions[:3]

    def ask_city(self, prompt: str, exclude: Iterable[int] = (),
                 allow_empty: bool = False) -> Optional[int]:
        """Geçerli bir şehir girilene kadar sorar ve ID'sini döndürür.

        * İptal ('q', 'iptal', Ctrl+C, EOF) -> None
        * allow_empty=True iken boş Enter -> ConsoleUI.BOS (liste girişini bitirmek için)
        * '?' ile şehir listesi gösterilir.
        """
        exclude = set(exclude)
        ipucu = "boş Enter: bitir, " if allow_empty else ""
        while True:
            raw = self.ask(f"{prompt} ({ipucu}'?' liste, 'q' iptal): ")
            if raw is None:
                return None
            key = normalize(raw)
            if key in IPTAL_KOMUTLARI:
                return None
            if key == "?":
                self.print_city_list()
                continue
            if not key:
                if allow_empty:
                    return self.BOS
                self.print("  ! Şehir adı boş olamaz.")
                continue

            cid, suggestions = self.resolve_city(raw)
            if cid is None and len(suggestions) == 1:
                if self.confirm(f"  '{raw.strip()}' bulunamadı. '{suggestions[0]}' mi demek istediniz?"):
                    cid, _ = self.resolve_city(suggestions[0])
                    if cid is None:  # çakışan isim; birebir yazım ile tekrar dene
                        cid = self._names.index(suggestions[0])
                else:
                    continue
            if cid is None:
                msg = f"  ! '{raw.strip()}' adında bir şehir bulunamadı."
                if suggestions:
                    msg += " Bunlardan biri olabilir mi: " + ", ".join(suggestions)
                self.print(msg)
                continue
            if cid in exclude:
                self.print(f"  ! {self._names[cid]} zaten seçildi, farklı bir şehir giriniz.")
                continue
            return cid

    def ask_city_list(self, prompt: str, exclude: Iterable[int] = (),
                      min_count: int = 1) -> Optional[list[int]]:
        """Birden çok şehir sorar (ara duraklar, kapalı şehirler).

        İlk min_count şehir zorunludur; sonrasında boş Enter listeyi bitirir.
        Aynı şehir iki kez seçilemez. İptal edilirse None döner.
        """
        secilen: list[int] = []
        exclude = list(exclude)
        while True:
            cid = self.ask_city(f"{len(secilen) + 1}. {prompt.lower()}",
                                exclude=[*exclude, *secilen],
                                allow_empty=len(secilen) >= min_count)
            if cid is None:
                return None
            if cid == self.BOS:
                return secilen
            secilen.append(cid)

    def ask_int(self, prompt: str, lo: int, hi: int) -> Optional[int]:
        while True:
            raw = self.ask(prompt)
            if raw is None:
                return None
            raw = raw.strip()
            if raw.lstrip("-").isdigit() and lo <= int(raw) <= hi:
                return int(raw)
            self.print(f"  ! Lütfen {lo}-{hi} arasında bir sayı giriniz.")

    # ------------------------------------------------------------- çıktılar
    def print_header(self, title: str) -> None:
        self.print()
        self.print("=" * 64)
        self.print(f" {title}")
        self.print("=" * 64)

    def print_menu(self, title: str, options: Sequence[tuple[str, str]]) -> None:
        self.print_header(title)
        for key, label in options:
            self.print(f"  [{key}] {label}")
        self.print("-" * 64)

    def print_city_list(self, columns: int = 4) -> None:
        names = sorted(self._names, key=normalize)
        width = max((len(n) for n in names), default=10) + 2
        self.print(f"  Kayıtlı şehirler ({len(names)}):")
        for i in range(0, len(names), columns):
            self.print("  " + "".join(n.ljust(width) for n in names[i:i + columns]))

    def edge_distance(self, a: int, b: int) -> Optional[float]:
        """a ile b arasındaki doğrudan yolun uzunluğu; yol yoksa None.

        1. kişinin Graph sınıfı komşuları Edge(to, distance) nesneleri olarak verir.
        (to, distance) demetleri de desteklenir. Aynı iki şehir arasında birden
        fazla yol varsa en kısası alınır (Dijkstra da en kısayı kullanır).
        """
        best: Optional[float] = None
        for e in self.graph.neighbors(a):
            to, dist = (e.to, e.distance) if hasattr(e, "to") else (e[0], e[1])
            if to == b and (best is None or dist < best):
                best = dist
        return best

    def leg_distances(self, path: Sequence[int]) -> list[Optional[float]]:
        """Rotadaki her ardışık şehir çifti için yol uzunluğunu grafdan okur."""
        return [self.edge_distance(a, b) for a, b in zip(path, path[1:])]

    def format_route_line(self, path: Sequence[int]) -> str:
        """'İstanbul -> Kocaeli (100 km) -> Ankara (450 km)' biçimi."""
        if not path:
            return ""
        parts = [self._names[path[0]]]
        for cid, w in zip(path[1:], self.leg_distances(path)):
            parts.append(f"{self._names[cid]} ({format_km(w)})" if w is not None
                         else self._names[cid])
        return " -> ".join(parts)

    def print_route(self, path: Sequence[int], total: Optional[float], title: str = "ROTA",
                    show_table: bool = True) -> None:
        """Rotayı adım adım ve tablo olarak yazdırır. Rota yoksa uyarı verir."""
        self.print_header(title)
        if not path or total is None or total == float("inf"):
            self.print("  ✗ Bu iki şehir arasında ulaşılabilir bir rota bulunamadı.")
            return
        if len(path) == 1:
            self.print(f"  Başlangıç ve varış aynı şehir: {self._names[path[0]]} (0 km)")
            return

        self.print("  Güzergâh:")
        self.print("  " + self.format_route_line(path))
        self.print()
        if show_table:
            legs = self.leg_distances(path)
            w_name = max(max(len(self._names[c]) for c in path), len("Nereden")) + 2
            self.print(f"  {'Adım':>4}  {'Nereden':<{w_name}}{'Nereye':<{w_name}}"
                       f"{'Mesafe':>11}{'Toplam':>12}")
            self.print("  " + "-" * (4 + 2 + 2 * w_name + 23))
            cum = 0.0
            for i, (a, b, w) in enumerate(zip(path, path[1:], legs), start=1):
                cum += w or 0
                self.print(f"  {i:>4}  {self._names[a]:<{w_name}}{self._names[b]:<{w_name}}"
                           f"{format_km(w) if w is not None else '?':>11}"
                           f"{format_km(cum):>12}")
            self.print()
        self.print(f"  Toplam mesafe : {format_km(total)}")
        self.print(f"  Geçilen şehir : {len(path)} (aktarma: {len(path) - 2})")

    def print_performance(self, elapsed_us: Optional[float], visited: Optional[int],
                          extra: Optional[dict] = None) -> None:
        self.print("  Performans:")
        if elapsed_us is not None:
            self.print(f"    Çalışma süresi        : {elapsed_us:,.1f} µs".replace(",", "."))
        if visited is not None:
            self.print(f"    Ziyaret edilen düğüm  : {visited}")
        for k, v in (extra or {}).items():
            self.print(f"    {k:<22}: {v}")

    def info(self, msg: str) -> None:
        self.print(f"  ✓ {msg}")

    def error(self, msg: str) -> None:
        self.print(f"  ! {msg}")

    def pause(self) -> None:
        self.ask("\n  Devam etmek için Enter'a basın...")
