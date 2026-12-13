#include "Dijkstra.h"
#include <iostream>
#include <iomanip>

using namespace std;

// Time: O((V + E) log V), Space: O(V + E)
PathResult Dijkstra::findCheapestPath(const Graph& graph, const char* originId, const char* destId) {
    PathResult result;

    int numVertices = graph.getNumVertices();
    int startIdx = graph.getAirportIndex(originId);
    int endIdx = graph.getAirportIndex(destId);

    // Kiem tra tinh hop le cua san bay di va san bay den
    if (startIdx == -1 || endIdx == -1) {
        return result;
    }

    // Truong hop dac biet: san bay di trung san bay den
    if (startIdx == endIdx) {
        result.found = true;
        result.totalCost = 0.0;
        result.pathIndices[0] = startIdx;
        result.pathLength = 1;
        return result;
    }

    double dist[MAX_AIRPORTS];
    int parent[MAX_AIRPORTS];
    bool visited[MAX_AIRPORTS];

    for (int i = 0; i < numVertices; i++) {
        dist[i] = INF;
        parent[i] = -1;
        visited[i] = false;
    }

    dist[startIdx] = 0.0;

    // Khoi tao Min-Heap tu cai dat va day dinh xuat phat vao Heap
    MinHeap minHeap;
    minHeap.push(startIdx, 0.0);

    while (!minHeap.isEmpty()) {
        // Lay dinh u co tong chi phi tam thoi nho nhat - O(log V)
        HeapNode current = minHeap.pop();
        int u = current.vertexIndex;

        // Bo qua neu dinh u da duoc chot truoc do (Lazy Deletion)
        if (visited[u]) {
            continue;
        }
        visited[u] = true;

        // Dung som ngay khi chot duoc dinh dich
        if (u == endIdx) {
            break;
        }

        // Duyet tat ca cac chang bay truc tiep xuat phat tu u - O(deg+(u))
        EdgeNode* edge = graph.getAdjList(u);
        while (edge != nullptr) {
            int v = edge->destIndex;
            double weight = edge->price;

            // Noi long canh (Relaxation)
            if (!visited[v] && dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                parent[v] = u;
                minHeap.push(v, dist[v]); // O(log V)
            }
            edge = edge->next;
        }
    }

    if (dist[endIdx] >= INF) {
        return result;
    }

    // Truy vet nguoc tu dinh dich ve dinh xuat phat qua mang parent - O(V)
    int tempPath[MAX_AIRPORTS];
    int count = 0;
    int curr = endIdx;
    while (curr != -1) {
        tempPath[count++] = curr;
        curr = parent[curr];
    }

    // Dao nguoc mang de co thu tu hanh trinh tu san bay di -> san bay den
    result.found = true;
    result.totalCost = dist[endIdx];
    result.pathLength = count;
    for (int i = 0; i < count; i++) {
        result.pathIndices[i] = tempPath[count - 1 - i];
    }

    return result;
}

// Time: O(V), Space: O(1)
void Dijkstra::printPathResult(const Graph& graph, const PathResult& result,
                               const char* originId, const char* destId) {
    cout << "=== KET QUA TIM HANH TRINH RE NHAT (" << originId << " -> " << destId << ") ===\n";

    if (!result.found) {
        cout << "Khong tim thay hanh trinh bay nao tu " << originId << " den " << destId << "!\n";
        return;
    }

    cout << "Lo trinh de xuat (" << (result.pathLength - 1) << " chang bay): ";
    for (int i = 0; i < result.pathLength; i++) {
        Airport ap = graph.getAirportByIndex(result.pathIndices[i]);
        cout << ap.airport_id << " (" << ap.city << ")";
        if (i < result.pathLength - 1) {
            cout << " ---> ";
        }
    }
    cout << "\n";

    ios::fmtflags oldFlags = cout.flags();
    streamsize oldPrec = cout.precision();
    cout << fixed << setprecision(0);
    cout << "Tong chi phi thap nhat: " << result.totalCost << " VND\n";
    cout.flags(oldFlags);
    cout.precision(oldPrec);
}
