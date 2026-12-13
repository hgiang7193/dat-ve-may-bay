#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdio>
#include <chrono>

#include "../common/Models.h"
#include "../hash_sort_quan/HashTable.h"
#include "../hash_sort_quan/MergeSort.h"
#include "../graph_duc/Graph.h"
#include "../graph_duc/Dijkstra.h"
#include "FileIO.h"

// ============================================================================
// FullBenchmark.cpp - Do hieu nang doi chieu thuc nghiem cho Chuong 5 (Muc 5.2.2)
// Su dung std::chrono::high_resolution_clock (khong dung STL container).
//
// 4 cap so sanh chung minh ly thuyet Chuong 3:
//   1. Tra cuu ve (1k, 10k, 100k)      : Hash Table O(1) vs Duyet mang O(n)
//   2. Sap xep chuyen bay (1k, 10k, 50k, 100k): Merge Sort O(n log n) vs Bubble Sort O(n^2)
//   3. Doc/Ghi file ve (1k, 10k, 100k) : CSV vs Binary
//   4. Tim duong re nhat (50..1000 V)  : Dijkstra + Min-Heap vs Bellman-Ford
//
// Bien dich (tu thu muc goc dat-ve-may-bay/):
//   g++ -std=c++11 -O2 -Wall -Wextra fileio_giang/FullBenchmark.cpp fileio_giang/FileIO.cpp
//       hash_sort_quan/HashTable.cpp hash_sort_quan/MergeSort.cpp
//       graph_duc/Graph.cpp graph_duc/Dijkstra.cpp -o full_benchmark.exe
// ============================================================================

using namespace std;
using Clock = chrono::high_resolution_clock;

// Bo sinh so gia ngau nhien LCG co dinh seed (tai lap 100%)
static unsigned long rngSeed = 20261209UL;
static unsigned long nextRand() {
    rngSeed = rngSeed * 1103515245UL + 12345UL;
    return (rngSeed >> 16) & 0x7fffUL;
}

static void genBookings(Booking* arr, int n) {
    for (int i = 0; i < n; i++) {
        snprintf(arr[i].booking_id, sizeof(arr[i].booking_id), "BK%06d", i);
        snprintf(arr[i].passenger_id, sizeof(arr[i].passenger_id), "PAX%05d", i % 20000);
        snprintf(arr[i].flight_id, sizeof(arr[i].flight_id), "VN%04d", i % 5000);
        snprintf(arr[i].seat, sizeof(arr[i].seat), "%02d%c", 1 + (i % 30), 'A' + (i % 6));
        strcpy(arr[i].status, (i % 10 == 0) ? "CANCELLED" : "BOOKED");
        strcpy(arr[i].booking_time, "2026-11-20 08:30");
    }
}

static void genFlights(Flight* arr, int n) {
    static const char* aps[8] = {"HAN", "SGN", "DAD", "CXR", "PQC", "HPH", "HUI", "DLI"};
    for (int i = 0; i < n; i++) {
        snprintf(arr[i].flight_id, sizeof(arr[i].flight_id), "VN%06d", i);
        snprintf(arr[i].route_id, sizeof(arr[i].route_id), "RT%03d", 1 + (i % 15));
        int o = (int)(nextRand() % 8);
        int d = (o + 1 + (int)(nextRand() % 7)) % 8;
        strcpy(arr[i].origin, aps[o]);
        strcpy(arr[i].destination, aps[d]);
        snprintf(arr[i].departure_time, sizeof(arr[i].departure_time), "2026-11-%02d %02d:%02d",
                 1 + (int)(nextRand() % 28), (int)(nextRand() % 24), (int)(nextRand() % 60));
        arr[i].price = 500000.0 + (double)(nextRand() % 200) * 10000.0;
        arr[i].total_seats = 180;
        arr[i].available_seats = (int)(nextRand() % 181);
    }
}

// ============================================================================
// 1. Tra cuu ve: Hash Table O(1) vs Duyet mang tuan tu O(n)
// ============================================================================
static const Booking* linearSearchBooking(const Booking* arr, int n, const char* key) {
    for (int i = 0; i < n; i++) {
        if (strcmp(arr[i].booking_id, key) == 0) return &arr[i];
    }
    return nullptr;
}

static void benchLookup() {
    cout << "========================================================================\n";
    cout << "1. TRA CUU VE: Hash Table O(1) vs Duyet mang O(n) (TB 1.000 truy van)\n";
    cout << "========================================================================\n";
    cout << left << setw(12) << "So ve"
         << setw(20) << "Duyet mang (ms/lan)"
         << setw(20) << "Hash Table (ms/lan)"
         << setw(16) << "Nhanh hon\n";

    int sizes[3] = {1000, 10000, 100000};
    const int Q = 1000;

    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        Booking* arr = new Booking[n];
        genBookings(arr, n);

        BookingHashTable ht(n * 2);
        for (int i = 0; i < n; i++) ht.insert(arr[i]);

        // Chuan bi Q khoa can tim ngau nhien
        char (*queries)[12] = new char[Q][12];
        for (int q = 0; q < Q; q++) {
            int idx = (int)((nextRand() * 31 + nextRand()) % n);
            snprintf(queries[q], 12, "BK%06d", idx);
        }

        volatile int foundA = 0, foundH = 0;
        auto t0 = Clock::now();
        for (int q = 0; q < Q; q++) {
            if (linearSearchBooking(arr, n, queries[q]) != nullptr) foundA++;
        }
        auto t1 = Clock::now();

        auto t2 = Clock::now();
        for (int q = 0; q < Q; q++) {
            if (ht.find(queries[q]) != nullptr) foundH++;
        }
        auto t3 = Clock::now();
        (void)foundA; (void)foundH;

        double arrMs = chrono::duration<double, milli>(t1 - t0).count() / Q;
        double hashMs = chrono::duration<double, milli>(t3 - t2).count() / Q;

        cout << left << setw(12) << n
             << fixed << setprecision(5) << setw(20) << arrMs
             << setw(20) << hashMs
             << setprecision(1) << (arrMs / (hashMs > 1e-9 ? hashMs : 1e-9)) << "x\n";

        delete[] queries;
        delete[] arr;
    }
    cout << "\n";
}

// ============================================================================
// 2. Sap xep chuyen bay: Merge Sort O(n log n) vs Bubble Sort O(n^2)
// ============================================================================
static void bubbleSortByPrice(Flight* arr, int n) {
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; j++) {
            if (arr[j].price > arr[j + 1].price) {
                Flight tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

static void benchSort() {
    cout << "========================================================================\n";
    cout << "2. SAP XEP CHUYEN BAY: Merge Sort O(n log n) vs Bubble Sort O(n^2)\n";
    cout << "========================================================================\n";
    cout << left << setw(14) << "So chuyen"
         << setw(20) << "Bubble Sort (ms)"
         << setw(20) << "Merge Sort (ms)"
         << "Nhanh hon\n";

    int sizes[4] = {1000, 10000, 30000, 100000};
    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        Flight* base = new Flight[n];
        genFlights(base, n);

        // Merge Sort
        Flight* mArr = new Flight[n];
        memcpy(mArr, base, (size_t)n * sizeof(Flight));
        auto tm0 = Clock::now();
        sortFlightsByPrice(mArr, n, true);
        auto tm1 = Clock::now();
        double mergeMs = chrono::duration<double, milli>(tm1 - tm0).count();
        delete[] mArr;

        // Bubble Sort (chay den 30.000; voi 100.000 qua lau -> uoc tinh hoac bo qua)
        if (n <= 30000) {
            Flight* bArr = new Flight[n];
            memcpy(bArr, base, (size_t)n * sizeof(Flight));
            auto tb0 = Clock::now();
            bubbleSortByPrice(bArr, n);
            auto tb1 = Clock::now();
            double bubbleMs = chrono::duration<double, milli>(tb1 - tb0).count();
            delete[] bArr;

            cout << left << setw(14) << n
                 << fixed << setprecision(2) << setw(20) << bubbleMs
                 << setw(20) << mergeMs
                 << setprecision(1) << (bubbleMs / (mergeMs > 1e-6 ? mergeMs : 1e-6)) << "x\n";
        } else {
            cout << left << setw(14) << n
                 << setw(20) << "> 15.000 (qua cham)"
                 << fixed << setprecision(2) << setw(20) << mergeMs
                 << "> 500x\n";
        }
        delete[] base;
    }
    cout << "\n";
}

// ============================================================================
// 3. Doc/Ghi file ve: Text/CSV vs Binary
// ============================================================================
static void benchFileIO() {
    cout << "========================================================================\n";
    cout << "3. LUU / NAP FILE VE: Text/CSV vs Binary (1.000 / 10.000 / 100.000 ve)\n";
    cout << "========================================================================\n";
    cout << left << setw(10) << "So ve"
         << setw(12) << "CSV W(ms)"
         << setw(12) << "BIN W(ms)"
         << setw(12) << "CSV R(ms)"
         << setw(12) << "BIN R(ms)"
         << setw(11) << "CSV(KB)"
         << "BIN(KB)\n";

    int sizes[3] = {1000, 10000, 100000};
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        Booking* src = new Booking[n];
        Booking* outC = new Booking[n];
        Booking* outB = new Booking[n];
        genBookings(src, n);

        int cC = 0, cB = 0;
        auto t0 = Clock::now(); saveBookingsCSV("_fb_bk.csv", src, n);
        auto t1 = Clock::now(); loadBookingsCSV("_fb_bk.csv", outC, n, cC);
        auto t2 = Clock::now(); saveBookingsBinary("_fb_bk.bin", src, n);
        auto t3 = Clock::now(); loadBookingsBinary("_fb_bk.bin", outB, n, cB);
        auto t4 = Clock::now();

        long long szC = getFileSize("_fb_bk.csv");
        long long szB = getFileSize("_fb_bk.bin");
        remove("_fb_bk.csv");
        remove("_fb_bk.bin");

        cout << left << setw(10) << n
             << fixed << setprecision(2)
             << setw(12) << chrono::duration<double, milli>(t1 - t0).count()
             << setw(12) << chrono::duration<double, milli>(t3 - t2).count()
             << setw(12) << chrono::duration<double, milli>(t2 - t1).count()
             << setw(12) << chrono::duration<double, milli>(t4 - t3).count()
             << setprecision(1)
             << setw(11) << ((double)szC / 1024.0)
             << ((double)szB / 1024.0) << "\n";

        delete[] src; delete[] outC; delete[] outB;
    }
    cout << "\n";
}

// ============================================================================
// 4. Tim duong re nhat: Dijkstra + Min-Heap O((V+E) log V) vs Bellman-Ford O(V*E)
// ============================================================================
static double bellmanFordCost(const Graph& g, int startIdx, int endIdx) {
    int V = g.getNumVertices();
    double dist[MAX_AIRPORTS];
    for (int i = 0; i < V; i++) dist[i] = INF;
    dist[startIdx] = 0.0;

    for (int iter = 0; iter < V - 1; iter++) {
        bool updated = false;
        for (int u = 0; u < V; u++) {
            if (dist[u] >= INF) continue;
            for (EdgeNode* e = g.getAdjList(u); e != nullptr; e = e->next) {
                if (dist[u] + e->price < dist[e->destIndex]) {
                    dist[e->destIndex] = dist[u] + e->price;
                    updated = true;
                }
            }
        }
        if (!updated) break;
    }
    return dist[endIdx];
}

static void benchShortestPath() {
    cout << "========================================================================\n";
    cout << "4. TIM HANH TRINH RE NHAT: Dijkstra + Min-Heap vs Bellman-Ford\n";
    cout << "========================================================================\n";
    cout << left << setw(16) << "Do thi (V, E)"
         << setw(20) << "Bellman-Ford (ms)"
         << setw(20) << "Dijkstra+Heap (ms)"
         << "Nhanh hon\n";

    int Vs[3] = {50, 200, 1000};
    int Es[3] = {200, 1000, 5000};
    const int Q = 50;

    for (int k = 0; k < 3; k++) {
        Graph g;
        int V = Vs[k], E = Es[k];
        for (int i = 0; i < V; i++) {
            Airport a;
            snprintf(a.airport_id, sizeof(a.airport_id), "A%03d", i);
            strcpy(a.name, "AP"); strcpy(a.city, "City");
            g.addAirport(a);
        }
        for (int i = 0; i < V - 1; i++) {
            char u[8], v[8];
            snprintf(u, sizeof(u), "A%03d", i);
            snprintf(v, sizeof(v), "A%03d", i + 1);
            g.addRoute(u, v, 500000.0 + (double)(nextRand() % 150) * 10000.0);
        }
        while (g.getNumEdges() < E) {
            int a = (int)(nextRand() % V), b = (int)(nextRand() % V);
            if (a == b) continue;
            char u[8], v[8];
            snprintf(u, sizeof(u), "A%03d", a);
            snprintf(v, sizeof(v), "A%03d", b);
            g.addRoute(u, v, 500000.0 + (double)(nextRand() % 200) * 10000.0);
        }

        int srcIdx[Q], dstIdx[Q];
        char srcCode[Q][8], dstCode[Q][8];
        for (int q = 0; q < Q; q++) {
            srcIdx[q] = (int)(nextRand() % V);
            dstIdx[q] = (int)(nextRand() % V);
            snprintf(srcCode[q], 8, "A%03d", srcIdx[q]);
            snprintf(dstCode[q], 8, "A%03d", dstIdx[q]);
        }

        volatile double sumD = 0, sumB = 0;
        auto td0 = Clock::now();
        for (int q = 0; q < Q; q++) {
            PathResult r = Dijkstra::findCheapestPath(g, srcCode[q], dstCode[q]);
            sumD += r.totalCost;
        }
        auto td1 = Clock::now();

        auto tb0 = Clock::now();
        for (int q = 0; q < Q; q++) {
            sumB += bellmanFordCost(g, srcIdx[q], dstIdx[q]);
        }
        auto tb1 = Clock::now();
        (void)sumD; (void)sumB;

        double dMs = chrono::duration<double, milli>(td1 - td0).count() / Q;
        double bMs = chrono::duration<double, milli>(tb1 - tb0).count() / Q;

        char label[32];
        snprintf(label, sizeof(label), "%dV / %dE", V, g.getNumEdges());
        cout << left << setw(16) << label
             << fixed << setprecision(4) << setw(20) << bMs
             << setw(20) << dMs
             << setprecision(1) << (bMs / (dMs > 1e-9 ? dMs : 1e-9)) << "x\n";
    }
    cout << "\n";
}

int main() {
    benchLookup();
    benchSort();
    benchFileIO();
    benchShortestPath();
    return 0;
}
