#ifndef GRAPH_H
#define GRAPH_H

#include "../common/Models.h"

// ============================================================================
// Graph.h - Muc 3.2: Bieu dien mang luoi duong bay bang Danh sach ke (Adjacency List)
// Quy mo toi da theo thiet ke he thong (Chuong 2: toi da 1.000 san bay).
// Khong su dung STL container.
// ============================================================================

const int MAX_AIRPORTS = 1005;

// Cau truc mot canh trong danh sach ke (Bieu dien chang bay truc tiep)
struct EdgeNode {
    int destIndex;          // Chi so dinh den trong mang airports
    double price;           // Trong so canh: gia ve chang bay (>= 0)
    char routeId[12];       // Ma tuyen bay (tham chieu toi Route trong Models.h)
    int distanceKm;         // Khoang cach (km)
    EdgeNode* next;         // Con tro tro toi chang bay ke tiep tu cung san bay di
};

class Graph {
private:
    Airport airports[MAX_AIRPORTS];     // Mang luu danh sach cac dinh (san bay)
    EdgeNode* adjList[MAX_AIRPORTS];    // Mang con tro dau danh sach ke cua tung dinh
    int numVertices;                    // So luong san bay hien co (V)
    int numEdges;                       // So luong tuyen bay truc tiep hien co (E)

    // Cam copy nong de tranh loi giai phong bo nho hai lan (double-free)
    Graph(const Graph&);
    Graph& operator=(const Graph&);

public:
    // Ham khoi tao Do thi rong. Time: O(MAX_AIRPORTS), Space: O(1)
    Graph();

    // Ham huy giai phong toan bo bo nho danh sach ke. Time: O(V + E), Space: O(1)
    ~Graph();

    // Xoa toan bo dinh va canh trong do thi. Time: O(V + E), Space: O(1)
    void clear();

    // Tim chi so (index) cua san bay dua vao ma airport_id (VD: "HAN" -> 0). Time: O(V), Space: O(1)
    int getAirportIndex(const char* airportId) const;

    // Lay thong tin chi tiet san bay tai chi so index. Time: O(1), Space: O(1)
    Airport getAirportByIndex(int index) const;

    // Lay con tro dau danh sach cac chang bay xuat phat tu dinh index. Time: O(1), Space: O(1)
    EdgeNode* getAdjList(int index) const;

    // Lay tong so dinh (san bay). Time: O(1), Space: O(1)
    int getNumVertices() const;

    // Lay tong so canh (tuyen bay). Time: O(1), Space: O(1)
    int getNumEdges() const;

    // Them mot san bay (dinh) moi vao do thi. Time: O(V), Space: O(1)
    bool addAirport(const Airport& airport);
    bool updateAirport(const Airport& airport);

    // Them mot tuyen bay co huong (canh) tu san bay di den san bay den.
    // Kiem tra price >= 0 va origin != dest. Time: O(V + deg+(u)), Space: O(1)
    bool addRoute(const char* originId, const char* destId, double price,
                  const char* routeId = "", int distanceKm = 0);

    // Nap tuyen bay truc tiep tu struct Route trong Models.h. Time: O(V + deg+(u)), Space: O(1)
    bool addRouteFromModel(const Route& route);

    // Xuat danh sach san bay / tuyen bay ra mang phang (ho tro File I/O - F8).
    // Time: O(V) / O(V + E), Space: O(1)
    int exportAirports(Airport* out, int maxCount) const;
    int exportRoutes(Route* out, int maxCount) const;

    // Hien thi toan bo mang luoi duong bay ra man hinh. Time: O(V + E), Space: O(1)
    void displayGraph() const;
};

#endif // GRAPH_H
