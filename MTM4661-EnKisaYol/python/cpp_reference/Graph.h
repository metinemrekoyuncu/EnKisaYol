// =============================================================================
//  Graph.h  —  1. Kişi: Graf Veri Yapısı ve Veri Yükleme (C++)
//  Hazırlayan: Metin Emre Koyuncu (23052614)
//  MTM4661 Nesneye Yönelik İleri Programlama — Şehirler Arası En Kısa Yol
//
//  * Şehir isimleri <-> tam sayı ID çift yönlü eşlemesi
//      nameToId : unordered_map<string,int>   (isim -> ID, ortalama O(1))
//      idToName : vector<string>              (ID   -> isim, O(1))
//  * Komşuluk listesi (Adjacency List): vector<vector<Edge>>
//  * loadFromFile(): .csv / .txt dosyasından "sehir1,sehir2,mesafe" okur.
//
//  PathFinder (2. kişi) ve RouteManager (3. kişi) bu sınıfı const referans
//  ile kullanır:  getNeighbors(id), getCityCount(), getId(), getName() ...
// =============================================================================
#ifndef GRAPH_H
#define GRAPH_H

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

// Bir yol (kenar): hedef şehrin ID'si ve mesafe (km).
// 'double' kullanılır: Python tarafındaki Edge(to, distance: float) ile aynı.
struct Edge {
    int to;
    double distance;
};

// loadFromFile() sonucunda dönen özet bilgi
struct LoadReport {
    bool ok = false;            // dosya açılabildi mi
    std::size_t linesRead = 0;  // okunan toplam satır
    std::size_t edgesAdded = 0; // grafa eklenen (yeni) yol sayısı
    std::size_t edgesUpdated = 0; // tekrar eden ve daha kısa mesafeyle güncellenen yol
    std::size_t skipped = 0;    // hatalı/eksik/geçersiz satır
    std::vector<std::string> warnings; // ilk birkaç hatalı satırın açıklaması
};

class Graph {
public:
    static constexpr int INVALID_ID = -1;

    explicit Graph(bool undirected = true);

    // ---- Veri yükleme -------------------------------------------------------
    // Dosya açılabildiyse true döner. Ayrıntılı özet: getLastLoadReport()
    // Biçim: "sehir1,sehir2,mesafe" (ayraç olarak ',', ';' veya TAB kabul edilir)
    //   - İlk satır başlık olabilir (mesafe sütunu sayı değilse atlanır)
    //   - '#' ile başlayan satırlar ve boş satırlar yorum kabul edilir
    //   - UTF-8 BOM ve baştaki/sondaki boşluklar temizlenir
    bool loadFromFile(const std::string& filename);
    const LoadReport& getLastLoadReport() const { return lastReport; }

    // ---- Graf oluşturma ----------------------------------------------------
    int  addCity(const std::string& name);  // varsa mevcut ID'yi döndürür
    // Aynı yol tekrar eklenirse daha kısa mesafe saklanır. true: yeni kenar.
    bool addEdge(const std::string& from, const std::string& to, double distance);
    bool addEdge(int from, int to, double distance);
    void clear();

    // ---- Sorgular ----------------------------------------------------------
    // Ekip arayüzü (ConsoleUI / main.cpp / RouteManager bu adları kullanır)
    int  getCityId(const std::string& name) const;   // yoksa INVALID_ID (-1)
    const std::string& getCityName(int id) const;    // geçersiz ID -> std::out_of_range
    // Kısa adlar (getCityId / getCityName ile aynı)
    int  getId(const std::string& name) const { return getCityId(name); }
    const std::string& getName(int id) const { return getCityName(id); }
    bool hasCity(const std::string& name) const;
    bool isValidId(int id) const;
    const std::vector<Edge>& getNeighbors(int id) const;
    double getEdgeWeight(int from, int to) const; // yol yoksa -1

    int getCityCount() const { return static_cast<int>(idToName.size()); }
    std::size_t getEdgeCount() const;            // yönsüz grafta her yol 1 kez sayılır
    bool isUndirected() const { return undirected; }
    const std::vector<std::string>& getCityNames() const { return idToName; }
    const std::vector<std::vector<Edge>>& getAdjacencyList() const { return adjList; }

    // Veri yapılarının yaklaşık bellek kullanımı (byte) — rapor/karşılaştırma için
    std::size_t estimateMemoryBytes() const;

    void print(std::size_t maxCities = 10) const; // hata ayıklama çıktısı

private:
    bool undirected;
    std::unordered_map<std::string, int> nameToId;
    std::vector<std::string> idToName;
    std::vector<std::vector<Edge>> adjList;
    std::size_t directedEdgeCount = 0;
    LoadReport lastReport;

    // insertEdge kenarın yeni mi / güncelleme mi olduğunu ayrıca bildirir
    enum class EdgeResult { Added, Updated, Unchanged, Invalid };
    EdgeResult insertEdge(int from, int to, double distance);
    bool upsertDirected(int from, int to, double distance, bool& updated);
};

#endif // GRAPH_H
