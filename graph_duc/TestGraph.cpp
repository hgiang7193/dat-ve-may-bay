#include <iostream>
#include <iomanip>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <chrono>
#include "Graph.h"
#include "MinHeap.h"
#include "Dijkstra.h"

// ============================================================================
// TestGraph.cpp - Kiem thu doc lap & Benchmark module Graph, MinHeap, Dijkstra (F6)
// Bien dich (tu thu muc goc hoac trong graph_duc/):
//   g++ -std=c++11 -O2 -Wall -Wextra graph_duc/TestGraph.cpp graph_duc/Graph.cpp graph_duc/Dijkstra.cpp -o test_graph
// ============================================================================

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool ok, const char* name) {
    ok ? passed++ : failed++;
    cout << (ok ? "[OK]   " : "[FAIL] ") << name << "\n";
}

static Airport makeAirport(const char* id, const char* name, const char* city) {
    Airport a;
    strncpy(a.airport_id, id, sizeof(a.airport_id) - 1);
    a.airport_id[sizeof(a.airport_id) - 1] = '\0';
    strncpy(a.name, name, sizeof(a.name) - 1);
    a.name[sizeof(a.name) - 1] = '\0';
    strncpy(a.city, city, sizeof(a.city) - 1);
    a.city[sizeof(a.city) - 1] = '\0';
    return a;
}

static Route makeRoute(const char* routeId, const char* origin, const char* dest,
                       double price, int distKm) {
    Route r;
    strncpy(r.route_id, routeId, sizeof(r.route_id) - 1);
    r.route_id[sizeof(r.route_id) - 1] = '\0';
    strncpy(r.origin, origin, sizeof(r.origin) - 1);
    r.origin[sizeof(r.origin) - 1] = '\0';
    strncpy(r.destination, dest, sizeof(r.destination) - 1);
    r.destination[sizeof(r.destination) - 1] = '\0';
    r.base_price = price;
    r.distance_km = distKm;
    return r;
}

static bool pathMatches(const Graph& g, const PathResult& res, const char** expected, int expectedLen) {
    if (!res.found || res.pathLength != expectedLen) return false;
    for (int i = 0; i < expectedLen; i++) {
        Airport ap = g.getAirportByIndex(res.pathIndices[i]);
        if (strcmp(ap.airport_id, expected[i]) != 0) return false;
    }
    return true;
}

// Bo sinh so gia ngau nhien LCG (co dinh seed de tai lap ket qua)
static unsigned long rngSeed = 20261209UL;
static unsigned long nextRand() {
    rngSeed = rngSeed * 1103515245UL + 12345UL;
    return (rngSeed >> 16) & 0x7fffUL;
}

static void runMinHeapTests() {
    cout << "--- 1. Kiem thu MinHeap tu cai dat ---\n";
    MinHeap pq;
    check(pq.isEmpty() && pq.size() == 0, "MinHeap ban dau rong");
    check(pq.peek().vertexIndex == -1 && pq.pop().vertexIndex == -1,
          "peek/pop tren MinHeap rong tra ve node rong an toan");

    pq.push(3, 900000.0);
    pq.push(1, 500000.0);
    pq.push(4, 1500000.0);
    pq.push(2, 700000.0);
    pq.push(0, 500000.0);

    check(pq.size() == 5 && fabs(pq.peek().distance - 500000.0) < 1e-6,
          "MinHeap giu gia tri nho nhat o dinh goc");

    double prev = -1.0;
    bool sorted = true;
    while (!pq.isEmpty()) {
        HeapNode node = pq.pop();
        if (node.distance < prev) sorted = false;
        prev = node.distance;
    }
    check(sorted && pq.isEmpty(), "pop lan luot tra ve thu tu distance khong giam");
}

static void runGraphAndDijkstraTests() {
    cout << "\n--- 2. Kiem thu Graph & Dijkstra (Bo du lieu mau 8 san bay, 15 tuyen) ---\n";
    Graph g;

    // 8 san bay giong data/airports.csv
    Airport airports[8] = {
        makeAirport("HAN", "San bay Quoc te Noi Bai", "Ha Noi"),
        makeAirport("SGN", "San bay Quoc te Tan Son Nhat", "TP Ho Chi Minh"),
        makeAirport("DAD", "San bay Quoc te Da Nang", "Da Nang"),
        makeAirport("CXR", "San bay Quoc te Cam Ranh", "Nha Trang"),
        makeAirport("PQC", "San bay Quoc te Phu Quoc", "Phu Quoc"),
        makeAirport("HPH", "San bay Quoc te Cat Bi", "Hai Phong"),
        makeAirport("HUI", "San bay Quoc te Phu Bai", "Hue"),
        makeAirport("DLI", "San bay Lien Khuong", "Da Lat")
    };
    bool okAirports = true;
    for (int i = 0; i < 8; i++) {
        okAirports = g.addAirport(airports[i]) && okAirports;
    }
    check(okAirports && g.getNumVertices() == 8, "Them du 8 san bay mau");
    check(!g.addAirport(airports[0]), "Tu choi them trung ma san bay HAN");
    check(!g.addAirport(Airport()), "Tu choi them san bay rong");

    // 15 tuyen bay giong data/routes.csv
    Route routes[15] = {
        makeRoute("RT001", "HAN", "SGN", 1500000, 1160),
        makeRoute("RT002", "SGN", "HAN", 1500000, 1160),
        makeRoute("RT003", "HAN", "DAD", 850000, 610),
        makeRoute("RT004", "DAD", "HAN", 850000, 610),
        makeRoute("RT005", "DAD", "SGN", 900000, 615),
        makeRoute("RT006", "SGN", "DAD", 900000, 615),
        makeRoute("RT007", "HAN", "CXR", 1350000, 1050),
        makeRoute("RT008", "CXR", "SGN", 700000, 320),
        makeRoute("RT009", "SGN", "PQC", 800000, 300),
        makeRoute("RT010", "HAN", "PQC", 2100000, 1240),
        makeRoute("RT011", "HPH", "DAD", 800000, 590),
        makeRoute("RT012", "DAD", "DLI", 750000, 460),
        makeRoute("RT013", "DLI", "SGN", 650000, 235),
        makeRoute("RT014", "HAN", "HUI", 750000, 540),
        makeRoute("RT015", "HUI", "SGN", 950000, 630)
    };
    bool okRoutes = true;
    for (int i = 0; i < 15; i++) {
        okRoutes = g.addRouteFromModel(routes[i]) && okRoutes;
    }
    check(okRoutes && g.getNumEdges() == 15, "Them du 15 tuyen bay mau");

    // Edge cases tren Graph
    check(!g.addRoute("HAN", "SGN", -500000.0, "RT_BAD"),
          "Tu choi canh trong so am (bao ve dieu kien Dijkstra)");
    check(!g.addRoute("HAN", "HAN", 100000.0, "RT_SELF"),
          "Tu choi canh khuyen origin == destination");
    check(!g.addRoute("HAN", "XYZ", 500000.0, "RT_MISS"),
          "Tu choi tuyen co san bay khong ton tai");

    // TC-D1: Bay thang re hon noi chuyen (HAN -> SGN = 1.500.000)
    PathResult r1 = Dijkstra::findCheapestPath(g, "HAN", "SGN");
    const char* exp1[2] = {"HAN", "SGN"};
    check(pathMatches(g, r1, exp1, 2) && fabs(r1.totalCost - 1500000.0) < 1e-6,
          "TC-D1: HAN -> SGN chon bay thang 1.500.000 VND");

    // TC-D2: Khong co bay thang -> noi 2 chang re nhat (HPH -> DAD -> SGN = 1.700.000)
    PathResult r2 = Dijkstra::findCheapestPath(g, "HPH", "SGN");
    const char* exp2[3] = {"HPH", "DAD", "SGN"};
    check(pathMatches(g, r2, exp2, 3) && fabs(r2.totalCost - 1700000.0) < 1e-6,
          "TC-D2: HPH -> SGN chon HPH -> DAD -> SGN (1.700.000 VND)");

    // TC-D3: Hanh trinh 3 chang toi uu (HPH -> DAD -> SGN -> PQC = 2.500.000)
    PathResult r3 = Dijkstra::findCheapestPath(g, "HPH", "PQC");
    const char* exp3[4] = {"HPH", "DAD", "SGN", "PQC"};
    check(pathMatches(g, r3, exp3, 4) && fabs(r3.totalCost - 2500000.0) < 1e-6,
          "TC-D3: HPH -> PQC chon HPH -> DAD -> SGN -> PQC (2.500.000 VND)");

    // TC-D4: Khong co duong di (PQC khong co canh di ra)
    PathResult r4 = Dijkstra::findCheapestPath(g, "PQC", "HAN");
    check(!r4.found, "TC-D4: PQC -> HAN khong co duong di (found == false)");

    // TC-D5: San bay di trung san bay den
    PathResult r5 = Dijkstra::findCheapestPath(g, "HAN", "HAN");
    const char* exp5[1] = {"HAN"};
    check(pathMatches(g, r5, exp5, 1) && fabs(r5.totalCost) < 1e-6,
          "TC-D5: HAN -> HAN tra ve chi phi 0 VND");

    // TC-D6: Ma san bay khong ton tai
    PathResult r6 = Dijkstra::findCheapestPath(g, "HAN", "XYZ");
    check(!r6.found, "TC-D6: HAN -> XYZ khong ton tai (found == false)");

    // TC-D7: Truong hop noi chuyen re hon bay thang (them tuyen gia re qua HUI)
    check(g.addRoute("HAN", "HUI", 400000.0, "RT014") && g.getNumEdges() == 15,
          "TC-D7a: Cap nhat gia re hon tren tuyen trung khong tang numEdges");
    PathResult r7 = Dijkstra::findCheapestPath(g, "HAN", "SGN");
    const char* exp7[3] = {"HAN", "HUI", "SGN"};
    check(pathMatches(g, r7, exp7, 3) && fabs(r7.totalCost - 1350000.0) < 1e-6,
          "TC-D7b: Noi chuyen HAN -> HUI -> SGN (1.350.000) re hon bay thang (1.500.000)");

    // TC-D8: Export ho tro File I/O
    Airport expA[16];
    Route expR[32];
    check(g.exportAirports(expA, 16) == 8 && g.exportRoutes(expR, 32) == 15,
          "TC-D8: exportAirports & exportRoutes xuat dung 8 san bay, 15 tuyen");

    cout << "\nMinh hoa in ket qua tim duong:\n";
    Dijkstra::printPathResult(g, r3, "HPH", "PQC");
}

static void benchmarkDijkstra(int V, int E) {
    Graph g;
    for (int i = 0; i < V; i++) {
        Airport a;
        sprintf(a.airport_id, "A%03d", i);
        sprintf(a.name, "Airport %d", i);
        sprintf(a.city, "City %d", i);
        g.addAirport(a);
    }
    // Khung lien thong tren 0..V-2, giu dinh V-1 co lap de do truong hop xau nhat
    for (int i = 0; i < V - 2; i++) {
        char u[8], v[8];
        sprintf(u, "A%03d", i);
        sprintf(v, "A%03d", i + 1);
        g.addRoute(u, v, 500000.0 + (double)(nextRand() % 150) * 10000.0);
    }
    while (g.getNumEdges() < E) {
        int a = (int)(nextRand() % (V - 1));
        int b = (int)(nextRand() % (V - 1));
        if (a == b) continue;
        char u[8], v[8];
        sprintf(u, "A%03d", a);
        sprintf(v, "A%03d", b);
        g.addRoute(u, v, 500000.0 + (double)(nextRand() % 200) * 10000.0);
    }

    const int Q = 200;
    volatile double checksum = 0.0;

    auto t0 = chrono::high_resolution_clock::now();
    for (int q = 0; q < Q; q++) {
        char src[8], dst[8];
        sprintf(src, "A%03d", (int)(nextRand() % (V - 1)));
        sprintf(dst, "A%03d", (int)(nextRand() % (V - 1)));
        PathResult res = Dijkstra::findCheapestPath(g, src, dst);
        checksum += res.totalCost;
    }
    auto t1 = chrono::high_resolution_clock::now();
    double avgUs = chrono::duration<double, micro>(t1 - t0).count() / Q;

    char src0[8], iso[8];
    sprintf(src0, "A000");
    sprintf(iso, "A%03d", V - 1);
    auto t2 = chrono::high_resolution_clock::now();
    for (int q = 0; q < Q; q++) {
        PathResult res = Dijkstra::findCheapestPath(g, src0, iso);
        checksum += res.found ? 1.0 : 0.0;
    }
    auto t3 = chrono::high_resolution_clock::now();
    double worstUs = chrono::duration<double, micro>(t3 - t2).count() / Q;
    (void)checksum;

    cout << left << setw(8) << V
         << setw(8) << g.getNumEdges()
         << fixed << setprecision(2)
         << setw(14) << avgUs
         << setw(14) << worstUs
         << setprecision(4) << (avgUs / 1000.0) << "\n";
}

int main() {
    runMinHeapTests();
    runGraphAndDijkstraTests();

    cout << "\n--- 3. Benchmark Dijkstra + Min-Heap (trung binh 200 truy van, std::chrono) ---\n";
    cout << left << setw(8) << "V"
         << setw(8) << "E"
         << setw(14) << "Avg (us)"
         << setw(14) << "FullScan(us)"
         << "Avg (ms)\n";
    benchmarkDijkstra(50, 200);
    benchmarkDijkstra(200, 1000);
    benchmarkDijkstra(500, 2500);
    benchmarkDijkstra(1000, 5000);

    cout << "\nKet qua: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
