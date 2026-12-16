# Şehirler Arasında En Kısa Yolun Bulunması — C++ ve Python Karşılaştırması

MTM4661 Nesneye Yönelik İleri Programlama dersi araştırma ödevi
(Yıldız Teknik Üniversitesi, Matematik Mühendisliği, 2026).

Türkiye'deki 81 il ve aralarındaki 192 karayolu bir graf olarak modellenir. Uygulama iki şehir
arasındaki en kısa rotayı **Dijkstra** ve **A\*** (ALT tahmini, 4 referans şehir) algoritmalarıyla bulur.
Ara durak eklenebilir, şehir veya yol kapatılabilir. Aynı uygulama **C++17** ve **Python** ile yazılmış,
iki dil süre, bellek, işlemci kullanımı, derleme süresi ve ölçeklenebilirlik açısından karşılaştırılmıştır.

## Mimari

Her iki dilde de aynı dört sınıf (aşama) bulunur:

| Aşama | Sınıf | Görev |
|---|---|---|
| 1 | `Graph` | Veri dosyasını okur; şehir adı ↔ kimlik eşlemesi ve komşuluk listesi |
| 2 | `PathFinder` | Dijkstra ve A\* (ALT) ile en kısa yol |
| 3 | `RouteManager` | Ara duraklar, kapatılan şehir/yollar, etapların birleştirilmesi, ölçüm |
| 4 | `ConsoleUI` + `main` | Menü, Türkçe şehir adı eşleştirme, sonuçların gösterimi |

## Klasör yapısı

```
cpp/                C++17 uygulaması
  data/turkiye.csv  ana veri (81 il, 192 yol); data/sehirler.csv küçük örnek
  main.cpp          etkileşimli program
  test_stage4.cpp   otomatik testler
  ui_exp.cpp, via.cpp, compare_routes.cpp   deney ve doğrulama programları
python/             Python uygulaması
  data/sehirler.csv ana veri (81 il, 192 yol)
  main.py           etkileşimli program
  test_*.py         otomatik testler (34 test)
  benchmark.py, ozet.py, grafik.py          ölçüm deneyi
  cpp_reference/    ölçüm deneyinde derlenen C++ arama motoru
  sonuclar/         raporda kullanılan ölçüm sonuçları ve grafikler
KILAVUZ.txt         deneylerin tekrarlanması için ayrıntılı adımlar
```

## Gereksinimler

- C++: C++17 destekli bir derleyici (Windows'ta MinGW-w64 g++; Linux'ta g++)
- Python: 3.10 veya üzeri (uygulama yalnızca standart kütüphaneyi kullanır)
- Yalnızca grafik çizmek için: `pip install -r requirements.txt` (matplotlib)

## C++ sürümünü derleme ve çalıştırma

Windows (PowerShell, MinGW-w64):

```powershell
cd cpp
chcp 65001
g++ -std=c++17 -O2 -c Graph.cpp PathFinder.cpp RouteManager.cpp TextUtils.cpp ConsoleIO.cpp ConsoleUI.cpp
g++ -std=c++17 -O2 *.o main.cpp -lpsapi -o rota.exe
.\rota.exe
g++ -std=c++17 -O2 *.o test_stage4.cpp -lpsapi -o test.exe
.\test.exe
```

Linux'ta aynı komutlar `-lpsapi` olmadan kullanılır ve programlar `./rota` biçiminde çalıştırılır.

## Python sürümünü çalıştırma

```bash
cd python
python -X utf8 main.py          # etkileşimli menü
python -X utf8 -m unittest      # 34 otomatik test
python -X utf8 demo.py          # örnek rotalar
```

## İki dilin rota sonuçlarını karşılaştırma

```powershell
cd cpp
g++ -std=c++17 -O2 Graph.cpp PathFinder.cpp RouteManager.cpp compare_routes.cpp -lpsapi -o compare_routes.exe
python -B -X utf8 ../python/compare_routes.py
```

Dijkstra ve A\* için algoritma başına 6.571 sonuç iki dilde aynı çıkmalıdır
(81 × 81 sıralı şehir çifti ve 10 ek senaryo). Ölçüm deneyinin adımları `KILAVUZ.txt` dosyasındadır.

## Örnek sonuçlar (81 illik ağ)

| İstek | Mesafe | Ziyaret (Dijkstra / A\*) |
|---|---|---|
| İstanbul → Ankara | 473 km | 23 / 4 |
| İstanbul → Ankara, Sakarya–Bolu yolu kapalı | 475 km | 23 / 6 |
| İstanbul → Ankara, Bolu kapalı | 721 km | 31 / 13 |
| İzmir → Konya → Antalya | 894 km | 30 / 8 |
| İstanbul → Kütahya → Ankara | 793 km | 40 / 11 |

## Ekip

| Üye | C++ | Python |
|---|---|---|
| Erdem Yıldırım | PathFinder | RouteManager |
| Ege Serbes | ConsoleUI ve main | Graph |
| Metin Emre Koyuncu | Graph | ConsoleUI ve main |
| Sümeyra Nur Koçoğlu | RouteManager | PathFinder |
