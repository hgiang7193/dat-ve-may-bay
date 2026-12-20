#include "Graph.h"
#include <iostream>
#include <cstring>

using namespace std;

// Time: O(MAX_AIRPORTS), Space: O(1)
Graph::Graph() {
    numVertices = 0;
    numEdges = 0;
    for (int i = 0; i < MAX_AIRPORTS; i++) {
        adjList[i] = nullptr;
    }
}

// Time: O(V + E), Space: O(1)
Graph::~Graph() {
    clear();
}

// Time: O(V + E), Space: O(1)
void Graph::clear() {
    for (int i = 0; i < numVertices; i++) {
        EdgeNode* current = adjList[i];
        while (current != nullptr) {
            EdgeNode* temp = current;
            current = current->next;
            delete temp;
        }
        adjList[i] = nullptr;
    }
    numVertices = 0;
    numEdges = 0;
}

// Time: O(V), Space: O(1)
int Graph::getAirportIndex(const char* airportId) const {
    if (airportId == nullptr || airportId[0] == '\0') return -1;
    for (int i = 0; i < numVertices; i++) {
        if (strcmp(airports[i].airport_id, airportId) == 0) {
            return i;
        }
    }
    return -1;
}

// Time: O(1), Space: O(1)
Airport Graph::getAirportByIndex(int index) const {
    if (index >= 0 && index < numVertices) {
        return airports[index];
    }
    return Airport();
}

// Time: O(1), Space: O(1)
EdgeNode* Graph::getAdjList(int index) const {
    if (index >= 0 && index < numVertices) {
        return adjList[index];
    }
    return nullptr;
}

// Time: O(1), Space: O(1)
int Graph::getNumVertices() const {
    return numVertices;
}

// Time: O(1), Space: O(1)
int Graph::getNumEdges() const {
    return numEdges;
}

// Time: O(V), Space: O(1)
bool Graph::updateAirport(const Airport& airport) {
    int index = getAirportIndex(airport.airport_id);
    if (index < 0 || !airport.isValid()) return false;
    airports[index] = airport;
    return true;
}

// Time: O(V), Space: O(1)
bool Graph::addAirport(const Airport& airport) {
    if (!airport.isValid()) {
        return false;
    }
    if (numVertices >= MAX_AIRPORTS) {
        cout << "[Loi Graph] Da dat gioi han toi da " << MAX_AIRPORTS << " san bay!\n";
        return false;
    }
    if (getAirportIndex(airport.airport_id) != -1) {
        return false;
    }

    airports[numVertices] = airport;
    adjList[numVertices] = nullptr;
    numVertices++;
    return true;
}

// Time: O(V + deg+(u)), Space: O(1)
bool Graph::addRoute(const char* originId, const char* destId, double price,
                     const char* routeId, int distanceKm) {
    // Dieu kien bat buoc cua thuat toan Dijkstra: trong so khong am
    if (price < 0.0) {
        cout << "[Loi Graph] Gia ve chang bay khong duoc am!\n";
        return false;
    }

    int u = getAirportIndex(originId);
    int v = getAirportIndex(destId);

    if (u == -1 || v == -1) {
        cout << "[Loi Graph] Khong tim thay san bay di (" << (originId ? originId : "null")
             << ") hoac den (" << (destId ? destId : "null") << ")!\n";
        return false;
    }

    // Khong cho phep canh khuyen (san bay di trung san bay den)
    if (u == v) {
        cout << "[Loi Graph] San bay di va san bay den khong duoc trung nhau!\n";
        return false;
    }

    // Kiem tra tuyen bay trung (u, v); neu da ton tai thi cap nhat gia re hon
    EdgeNode* curr = adjList[u];
    while (curr != nullptr) {
        if (curr->destIndex == v) {
            if (price < curr->price) {
                curr->price = price;
                if (routeId != nullptr && routeId[0] != '\0') {
                    strncpy(curr->routeId, routeId, sizeof(curr->routeId) - 1);
                    curr->routeId[sizeof(curr->routeId) - 1] = '\0';
                }
                if (distanceKm > 0) {
                    curr->distanceKm = distanceKm;
                }
            }
            return true;
        }
        curr = curr->next;
    }

    // Tao node canh moi va chen vao dau danh sach ke cua dinh u - O(1)
    EdgeNode* newNode = new EdgeNode;
    newNode->destIndex = v;
    newNode->price = price;
    newNode->distanceKm = distanceKm;
    if (routeId != nullptr) {
        strncpy(newNode->routeId, routeId, sizeof(newNode->routeId) - 1);
        newNode->routeId[sizeof(newNode->routeId) - 1] = '\0';
    } else {
        newNode->routeId[0] = '\0';
    }
    newNode->next = adjList[u];
    adjList[u] = newNode;

    numEdges++;
    return true;
}

// Time: O(V + deg+(u)), Space: O(1)
bool Graph::addRouteFromModel(const Route& route) {
    if (!route.isValid()) {
        return false;
    }
    return addRoute(route.origin, route.destination, route.base_price,
                    route.route_id, route.distance_km);
}

// Time: O(V), Space: O(1)
int Graph::exportAirports(Airport* out, int maxCount) const {
    if (out == nullptr || maxCount <= 0) return 0;
    int limit = (numVertices < maxCount) ? numVertices : maxCount;
    for (int i = 0; i < limit; i++) {
        out[i] = airports[i];
    }
    return limit;
}

// Time: O(V + E), Space: O(1)
int Graph::exportRoutes(Route* out, int maxCount) const {
    if (out == nullptr || maxCount <= 0) return 0;
    int count = 0;
    for (int i = 0; i < numVertices && count < maxCount; i++) {
        EdgeNode* curr = adjList[i];
        while (curr != nullptr && count < maxCount) {
            Route r;
            strncpy(r.route_id, curr->routeId, sizeof(r.route_id) - 1);
            r.route_id[sizeof(r.route_id) - 1] = '\0';
            strncpy(r.origin, airports[i].airport_id, sizeof(r.origin) - 1);
            r.origin[sizeof(r.origin) - 1] = '\0';
            strncpy(r.destination, airports[curr->destIndex].airport_id, sizeof(r.destination) - 1);
            r.destination[sizeof(r.destination) - 1] = '\0';
            r.base_price = curr->price;
            r.distance_km = curr->distanceKm;
            out[count++] = r;
            curr = curr->next;
        }
    }
    return count;
}

// Time: O(V + E), Space: O(1)
void Graph::displayGraph() const {
    cout << "=== MANG LUOI TUYEN BAY (" << numVertices << " san bay, " << numEdges << " tuyen) ===\n";
    for (int i = 0; i < numVertices; i++) {
        cout << "[" << airports[i].airport_id << "] " << airports[i].name
             << " (" << airports[i].city << ") -> ";
        EdgeNode* curr = adjList[i];
        if (curr == nullptr) {
            cout << "Khong co chuyen bay thang";
        }
        while (curr != nullptr) {
            cout << airports[curr->destIndex].airport_id << " (" << (long long)curr->price << " VND)";
            if (curr->next != nullptr) cout << ", ";
            curr = curr->next;
        }
        cout << "\n";
    }
}
