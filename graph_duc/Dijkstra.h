#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "Graph.h"
#include "MinHeap.h"

// ============================================================================
// Dijkstra.h - Muc 3.2 & F6: Tim hanh trinh co tong gia ve re nhat giua 2 san bay
// Su dung Danh sach ke + Min-Heap tu cai dat.
// Do phuc tap thoi gian: O((V + E) log V), khong gian: O(V + E).
// ============================================================================

const double INF = 1e18;

// Cau truc luu ket qua hanh trinh re nhat (Dau ra cua chuc nang F6)
struct PathResult {
    bool found;                         // True neu tim thay duong di, False neu khong co duong
    double totalCost;                   // Tong gia ve thap nhat cua hanh trinh
    int pathIndices[MAX_AIRPORTS];      // Chi so cac san bay di qua theo thu tu tu dau den cuoi
    int pathLength;                     // So luong san bay trong hanh trinh (so chang = pathLength - 1)

    PathResult() {
        found = false;
        totalCost = INF;
        pathLength = 0;
    }
};

class Dijkstra {
public:
    // Tim hanh trinh co tong gia ve re nhat giua hai san bay (F6).
    // Time: O((V + E) log V), Space: O(V + E)
    static PathResult findCheapestPath(const Graph& graph, const char* originId, const char* destId);

    // In chi tiet hanh trinh re nhat ra man hinh console.
    // Time: O(V), Space: O(1)
    static void printPathResult(const Graph& graph, const PathResult& result,
                                const char* originId, const char* destId);
};

#endif // DIJKSTRA_H
