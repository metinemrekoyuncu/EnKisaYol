// =============================================================================
//  Graph.cpp  —  1. Kişi: Graf Veri Yapısı ve Veri Yükleme (C++)
//  Hazırlayan: Metin Emre Koyuncu (23052614)
// =============================================================================
#include "Graph.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

    // Baştaki/sondaki boşluk, \r ve tırnak karakterlerini temizler
    std::string trim(const std::string& s) {
        std::size_t b = 0, e = s.size();
        auto isSpace = [](unsigned char c) { return std::isspace(c) || c == '"'; };
        while (b < e && isSpace(static_cast<unsigned char>(s[b]))) ++b;
        while (e > b && isSpace(static_cast<unsigned char>(s[e - 1]))) --e;
        return s.substr(b, e - b);
    }

    // Satırı ';', TAB veya ',' ayracına göre böler
    std::vector<std::string> splitLine(const std::string& line) {
        // ';' ve TAB önce denenir: Türkçe Excel "Konya;Karaman;112,5" biçiminde
        // ondalık ayırıcı olarak virgül kullanır, bu durumda ',' ayraç olamaz.
        char sep = ',';
        if (line.find(';') != std::string::npos) sep = ';';
        else if (line.find('\t') != std::string::npos) sep = '\t';
        std::vector<std::string> parts;
        std::size_t start = 0;
        while (true) {
            std::size_t pos = line.find(sep, start);
            parts.push_back(trim(line.substr(start, pos - start)));
            if (pos == std::string::npos) break;
            start = pos + 1;
        }
        return parts;
    }

    // Mesafe ayrıştırma. "123", "123.5" ve Türkçe Excel biçimi "123,5" kabul edilir.
    bool parseDistance(std::string s, double& out) {
        if (s.empty()) return false;
        for (char& ch : s) if (ch == ',') ch = '.';
        try {
            std::size_t idx = 0;
            double v = std::stod(s, &idx);
            if (idx != s.size() || !(v >= 0) || v > 1e12) return false;   // NaN de reddedilir
            out = v;
            return true;
        }
        catch (...) {
            return false;
        }
    }

    constexpr std::size_t MAX_WARNINGS = 10;

} // namespace

Graph::Graph(bool undirected) : undirected(undirected) {}

// -----------------------------------------------------------------------------
bool Graph::loadFromFile(const std::string& filename) {
    lastReport = LoadReport{};
    LoadReport& rep = lastReport;
    std::ifstream in(filename);
    if (!in.is_open()) {
        rep.warnings.push_back("Dosya acilamadi: " + filename);
        return false;
    }
    rep.ok = true;

    auto warn = [&rep](std::size_t lineNo, const std::string& msg) {
        ++rep.skipped;
        if (rep.warnings.size() < MAX_WARNINGS)
            rep.warnings.push_back("Satir " + std::to_string(lineNo) + ": " + msg);
        };

    std::string line;
    std::size_t lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        ++rep.linesRead;
        if (lineNo == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3); // UTF-8 BOM
        }
        std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;

        std::vector<std::string> p = splitLine(t);
        if (p.size() < 3) { warn(lineNo, "3 sutun bekleniyordu"); continue; }

        double w = 0;
        if (!parseDistance(p[2], w)) {
            if (lineNo == 1) continue; // başlık satırı
            warn(lineNo, "gecersiz mesafe '" + p[2] + "'");
            continue;
        }
        if (p[0].empty() || p[1].empty()) { warn(lineNo, "bos sehir adi"); continue; }
        if (p[0] == p[1]) { warn(lineNo, "sehir kendisine baglanamaz"); continue; }

        int a = addCity(p[0]);
        int b = addCity(p[1]);
        switch (insertEdge(a, b, w)) {
        case EdgeResult::Added:     ++rep.edgesAdded; break;
        case EdgeResult::Updated:   ++rep.edgesUpdated; break;
        case EdgeResult::Unchanged: break;
        case EdgeResult::Invalid:   warn(lineNo, "gecersiz kenar"); break;
        }
    }
    return true;
}

// -----------------------------------------------------------------------------
int Graph::addCity(const std::string& name) {
    auto it = nameToId.find(name);
    if (it != nameToId.end()) return it->second;
    int id = static_cast<int>(idToName.size());
    nameToId.emplace(name, id);
    idToName.push_back(name);
    adjList.emplace_back();
    return id;
}

bool Graph::addEdge(const std::string& from, const std::string& to, double weight) {
    if (from.empty() || to.empty() || from == to) return false;
    // Not: addEdge(addCity(from), addCity(to), w) yazılmamalı; C++'ta argümanların
    // değerlendirme sırası belirsizdir ve ID'ler ters atanabilir (GCC sağdan sola).
    int a = addCity(from);
    int b = addCity(to);
    return addEdge(a, b, weight);
}

bool Graph::addEdge(int from, int to, double weight) {
    return insertEdge(from, to, weight) == EdgeResult::Added;
}

// Aynı yönlü kenar varsa daha kısa mesafeyi saklar (paralel kenar oluşturmaz)
bool Graph::upsertDirected(int from, int to, double weight, bool& updated) {
    for (Edge& e : adjList[from]) {
        if (e.to == to) {
            if (weight < e.distance) { e.distance = weight; updated = true; }
            return false;
        }
    }
    adjList[from].push_back({ to, weight });
    ++directedEdgeCount;
    return true;
}

Graph::EdgeResult Graph::insertEdge(int from, int to, double weight) {
    if (!isValidId(from) || !isValidId(to) || from == to || !(weight >= 0))
        return EdgeResult::Invalid;
    bool updated = false;
    bool added = upsertDirected(from, to, weight, updated);
    if (undirected) upsertDirected(to, from, weight, updated);
    if (added) return EdgeResult::Added;
    return updated ? EdgeResult::Updated : EdgeResult::Unchanged;
}

void Graph::clear() {
    nameToId.clear();
    idToName.clear();
    adjList.clear();
    directedEdgeCount = 0;
    lastReport = LoadReport{};
}

// -----------------------------------------------------------------------------
int Graph::getCityId(const std::string& name) const {
    auto it = nameToId.find(name);
    return it == nameToId.end() ? INVALID_ID : it->second;
}

const std::string& Graph::getCityName(int id) const {
    if (!isValidId(id)) throw std::out_of_range("Gecersiz sehir ID: " + std::to_string(id));
    return idToName[id];
}

bool Graph::hasCity(const std::string& name) const { return nameToId.count(name) > 0; }

bool Graph::isValidId(int id) const {
    return id >= 0 && static_cast<std::size_t>(id) < idToName.size();
}

const std::vector<Edge>& Graph::getNeighbors(int id) const {
    if (!isValidId(id)) throw std::out_of_range("Gecersiz sehir ID: " + std::to_string(id));
    return adjList[id];
}

double Graph::getEdgeWeight(int from, int to) const {
    if (!isValidId(from) || !isValidId(to)) return -1;
    for (const Edge& e : adjList[from])
        if (e.to == to) return e.distance;
    return -1;
}

std::size_t Graph::getEdgeCount() const {
    return undirected ? directedEdgeCount / 2 : directedEdgeCount;
}

// -----------------------------------------------------------------------------
std::size_t Graph::estimateMemoryBytes() const {
    std::size_t bytes = sizeof(*this);
    // idToName: vector tamponu + her string'in heap tamponu (SSO'yu aşıyorsa)
    bytes += idToName.capacity() * sizeof(std::string);
    for (const auto& s : idToName)
        if (s.capacity() > 15) bytes += s.capacity() + 1;
    // nameToId: bucket dizisi + her düğüm (sonraki işaretçi + pair + hash)
    bytes += nameToId.bucket_count() * sizeof(void*);
    for (const auto& kv : nameToId) {
        bytes += sizeof(void*) + sizeof(kv) + sizeof(std::size_t);
        if (kv.first.capacity() > 15) bytes += kv.first.capacity() + 1;
    }
    // adjList: dış vector + iç vector tamponları
    bytes += adjList.capacity() * sizeof(std::vector<Edge>);
    for (const auto& v : adjList) bytes += v.capacity() * sizeof(Edge);
    return bytes;
}

void Graph::print(std::size_t maxCities) const {
    std::cout << "Graf: " << getCityCount() << " sehir, " << getEdgeCount() << " yol ("
        << (undirected ? "yonsuz" : "yonlu") << ")\n";
    std::size_t n = std::min(maxCities, idToName.size());
    for (std::size_t i = 0; i < n; ++i) {
        std::cout << "  [" << i << "] " << idToName[i] << " -> ";
        for (const Edge& e : adjList[i])
            std::cout << idToName[e.to] << "(" << e.distance << ") ";
        std::cout << "\n";
    }
    if (n < idToName.size()) std::cout << "  ...\n";
}
