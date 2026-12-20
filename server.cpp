#define _WIN32_WINNT 0x0601
#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <chrono>
#include <memory>
#include <windows.h>
#include <climits>

#include "common/Models.h"
#include "hash_sort_quan/HashTable.h"
#include "hash_sort_quan/MergeSort.h"
#include "hash_sort_quan/FlightManager.h"
#include "graph_duc/Graph.h"
#include "graph_duc/Dijkstra.h"
#include "queue_stack_hoan/BookingManager.h"
#include "fileio_giang/FileIO.h"

// ============================================================================
// server.cpp - Giao dien Web App GUI cho He thong Dat ve May bay
// Backend 100% C++ (Winsock2) ket noi truc tiep 4 module CTDL & GT:
//   - hash_sort_quan/   : F1, F3, F5 (HashTable + MergeSort)
//   - queue_stack_hoan/ : F2, F4, F7 (BookingManager: Priority Queue + Stack LIFO)
//   - graph_duc/        : F6 (Graph Danh sach ke + MinHeap + Dijkstra)
//   - fileio_giang/     : F8 (FileIO CSV & Binary)
//
// Bien dich:
//   g++ -std=c++11 -O2 -Wall server.cpp graph_duc/Graph.cpp graph_duc/Dijkstra.cpp
//       hash_sort_quan/FlightManager.cpp hash_sort_quan/HashTable.cpp hash_sort_quan/MergeSort.cpp
//       fileio_giang/FileIO.cpp queue_stack_hoan/BookingManager.cpp -lws2_32 -o app_server.exe
// ============================================================================

using namespace std;

static const char* getPassengerKey(const Passenger& p) {
    return p.passenger_id;
}

class PassengerHashTable : public HashTable<Passenger> {
public:
    explicit PassengerHashTable(int initialCapacity = 32)
        : HashTable<Passenger>(getPassengerKey, initialCapacity) {}
};

struct FlightBookingSystem {
    FlightManager flightMgr;
    BookingHashTable bookings;
    PassengerHashTable passengers;
    Graph routeGraph;
    BookingManager bookingMgr;
    int nextBookingSeq;
    int nextPassengerSeq;

    FlightBookingSystem() : nextBookingSeq(1), nextPassengerSeq(1) {}
};

// ============================================================================
// Helpers: chuoi, thoi gian, JSON escape & form URL-decode
// ============================================================================

static void copySafe(char* dest, const char* src, int maxLen) {
    if (dest == nullptr || maxLen <= 0) return;
    if (src == nullptr) { dest[0] = '\0'; return; }
    int i = 0;
    while (i < maxLen - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

static void getCurrentTimeString(char* out, int maxLen) {
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    if (t != nullptr && maxLen >= 17) {
        snprintf(out, (size_t)maxLen, "%04d-%02d-%02d %02d:%02d",
                 t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                 t->tm_hour, t->tm_min);
    } else {
        copySafe(out, "2026-11-20 08:00", maxLen);
    }
}

static int parseTrailingNumber(const char* id, const char* prefix) {
    size_t pLen = strlen(prefix);
    if (strncmp(id, prefix, pLen) != 0) return 0;
    return atoi(id + pLen);
}

static void generateNextBookingId(FlightBookingSystem& sys, char* out, int maxLen) {
    while (true) {
        snprintf(out, (size_t)maxLen, "BK%03d", sys.nextBookingSeq++);
        if (sys.bookings.find(out) == nullptr) break;
    }
}

static void generateNextPassengerId(FlightBookingSystem& sys, char* out, int maxLen) {
    while (true) {
        snprintf(out, (size_t)maxLen, "PAX%03d", sys.nextPassengerSeq++);
        if (sys.passengers.find(out) == nullptr) break;
    }
}

static string jsonEscape(const char* s) {
    if (s == nullptr) return "";
    string out;
    for (const char* p = s; *p; ++p) {
        unsigned char c = (unsigned char)*p;
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c >= 32) out += (char)c;
    }
    return out;
}

static string urlDecode(const string& s) {
    string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            char hex[3] = {s[i + 1], s[i + 2], '\0'};
            out += (char)strtol(hex, nullptr, 16);
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

static string getParam(const string& queryOrBody, const string& key) {
    size_t pos = 0;
    while (pos < queryOrBody.size()) {
        size_t amp = queryOrBody.find('&', pos);
        string pair = (amp == string::npos) ? queryOrBody.substr(pos) : queryOrBody.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        if (eq != string::npos) {
            string k = urlDecode(pair.substr(0, eq));
            if (k == key) {
                return urlDecode(pair.substr(eq + 1));
            }
        }
        if (amp == string::npos) break;
        pos = amp + 1;
    }
    return "";
}

// ============================================================================
// F8: Nap / Luu toan bo 6 bang du lieu
// ============================================================================

// Validate fixed-size fields before any strlen/strcmp on imported records.
template <size_t N>
static bool fieldOK(const char (&value)[N]) {
    return memchr(value, 0, N) && !strpbrk(value, ",\r\n");
}
static bool fieldsOK(const Airport& a) {
    return fieldOK(a.airport_id) && fieldOK(a.name) && fieldOK(a.city);
}
static bool fieldsOK(const Route& r) {
    return fieldOK(r.route_id) && fieldOK(r.origin) && fieldOK(r.destination) && isfinite(r.base_price);
}
static bool fieldsOK(const Flight& f) {
    return fieldOK(f.flight_id) && fieldOK(f.route_id) && fieldOK(f.origin) &&
           fieldOK(f.destination) && fieldOK(f.departure_time) && isfinite(f.price);
}
static bool fieldsOK(const Passenger& p) {
    return fieldOK(p.passenger_id) && fieldOK(p.full_name) && fieldOK(p.phone) && fieldOK(p.id_card);
}
static bool fieldsOK(const Booking& b) {
    return fieldOK(b.booking_id) && fieldOK(b.passenger_id) && fieldOK(b.flight_id) &&
           fieldOK(b.seat) && fieldOK(b.status) && fieldOK(b.booking_time);
}
static bool fieldsOK(const WaitlistEntry& w) {
    return fieldOK(w.flight_id) && fieldOK(w.passenger_id) && fieldOK(w.request_time) &&
           w.position < INT_MAX;
}

template <typename T, typename Insert>
static bool readTable(const char* dir, const char* name, bool binary, const char* magic,
                      const char* columns, FileIOResult (*csv)(const char*, T*, int, int&),
                      FileIOResult (*bin)(const char*, T*, int, int&), Insert insert, string& error) {
    error = string(name) + (binary ? ".bin" : ".csv");
    string path = string(dir) + "/" + error;
    if (!binary) {
        ifstream file(path);
        string header;
        if (!getline(file, header)) return false;
        if (!header.empty() && header.back() == '\r') header.pop_back();
        if (header != columns && !(string(name) == "waitlist" &&
            header == "flight_id,passenger_id,position,request_time")) return false;
    }
    int count = binary ? getBinaryRecordCount(path.c_str(), magic) : countCSVRows(path.c_str());
    if (count < 0) return false;
    unique_ptr<T[]> rows(new T[count]);
    int n = 0;
    if ((binary ? bin : csv)(path.c_str(), rows.get(), count, n) != FILEIO_OK || n != count)
        return false;
    for (int i = 0; i < n; ++i)
        if (!fieldsOK(rows[i]) || !rows[i].isValid() || !insert(rows[i])) return false;
    return true;
}

struct SeatKey { char key[21]; };
static const char* seatKey(const SeatKey& s) { return s.key; }

// Build an independent system first. A failed import must preserve live data and Undo.
static bool loadAllData(unique_ptr<FlightBookingSystem>& live, const char* dir, bool bin, string& error) {
    unique_ptr<FlightBookingSystem> staged(new FlightBookingSystem);
    FlightBookingSystem& sys = *staged;
    HashTable<SeatKey> seats(seatKey);
    if (!readTable(dir, "airports", bin, "AIRP", "airport_id,name,city",
        loadAirportsCSV, loadAirportsBinary, [&](const Airport& a) {
            return sys.flightMgr.addAirport(a) == RESULT_OK && sys.routeGraph.addAirport(a);
        }, error)) return false;
    if (!readTable(dir, "routes", bin, "ROUT", "route_id,origin,destination,base_price,distance_km",
        loadRoutesCSV, loadRoutesBinary, [&](const Route& r) {
            int before = sys.routeGraph.getNumEdges();
            return sys.routeGraph.addRouteFromModel(r) && sys.routeGraph.getNumEdges() > before;
        }, error)) return false;
    if (!readTable(dir, "flights", bin, "FLGT",
        "flight_id,route_id,origin,destination,departure_time,price,total_seats,available_seats",
        loadFlightsCSV, loadFlightsBinary, [&](const Flight& f) {
            return sys.flightMgr.addFlight(f) == RESULT_OK;
        }, error)) return false;
    if (!readTable(dir, "passengers", bin, "PAXN", "passenger_id,full_name,phone,id_card",
        loadPassengersCSV, loadPassengersBinary, [&](const Passenger& p) {
            int seq = parseTrailingNumber(p.passenger_id, "PAX");
            if (seq >= sys.nextPassengerSeq) sys.nextPassengerSeq = seq + 1;
            return sys.passengers.insert(p);
        }, error)) return false;
    if (!readTable(dir, "bookings", bin, "BOOK", "booking_id,passenger_id,flight_id,seat,status,booking_time",
        loadBookingsCSV, loadBookingsBinary, [&](const Booking& b) {
            if (!sys.passengers.find(b.passenger_id) || !sys.flightMgr.findFlight(b.flight_id)) return false;
            if (!strcmp(b.status, "BOOKED")) {
                SeatKey key;
                snprintf(key.key, sizeof(key.key), "%s:%s", b.flight_id, b.seat);
                if (!seats.insert(key)) return false;
            }
            int seq = parseTrailingNumber(b.booking_id, "BK");
            if (seq >= sys.nextBookingSeq) sys.nextBookingSeq = seq + 1;
            return sys.bookings.insert(b);
        }, error)) return false;
    if (!readTable(dir, "waitlist", bin, "WAIT", "flight_id,passenger_id,position,request_time,is_vip",
        loadWaitlistCSV, loadWaitlistBinary, [&](const WaitlistEntry& w) {
            const Flight* f = sys.flightMgr.findFlight(w.flight_id);
            return f && f->available_seats == 0 && sys.passengers.find(w.passenger_id) &&
                   sys.bookingMgr.loadWaitlistEntry(w) == BOOKING_OK;
        }, error)) return false;
    live.swap(staged);
    error.clear();
    return true;
}

static bool saveAllData(FlightBookingSystem& sys, const char* dir, bool useBinary) {
    char path[256];
    bool allOk = true;

    int nA = sys.flightMgr.getAirportTable().getSize();
    Airport* arrA = (nA > 0) ? new Airport[nA] : nullptr;
    if (nA > 0) sys.flightMgr.getAirportTable().toArray(arrA);
    snprintf(path, sizeof(path), "%s/airports.%s", dir, useBinary ? "bin" : "csv");
    if ((useBinary ? saveAirportsBinary(path, arrA, nA) : saveAirportsCSV(path, arrA, nA)) != FILEIO_OK) allOk = false;
    delete[] arrA;

    int nR = sys.routeGraph.getNumEdges();
    Route* arrR = (nR > 0) ? new Route[nR] : nullptr;
    if (nR > 0) nR = sys.routeGraph.exportRoutes(arrR, nR);
    snprintf(path, sizeof(path), "%s/routes.%s", dir, useBinary ? "bin" : "csv");
    if ((useBinary ? saveRoutesBinary(path, arrR, nR) : saveRoutesCSV(path, arrR, nR)) != FILEIO_OK) allOk = false;
    delete[] arrR;

    int nF = sys.flightMgr.getFlightTable().getSize();
    Flight* arrF = (nF > 0) ? new Flight[nF] : nullptr;
    if (nF > 0) sys.flightMgr.getFlightTable().toArray(arrF);
    snprintf(path, sizeof(path), "%s/flights.%s", dir, useBinary ? "bin" : "csv");
    if ((useBinary ? saveFlightsBinary(path, arrF, nF) : saveFlightsCSV(path, arrF, nF)) != FILEIO_OK) allOk = false;
    delete[] arrF;

    int nP = sys.passengers.getSize();
    Passenger* arrP = (nP > 0) ? new Passenger[nP] : nullptr;
    if (nP > 0) sys.passengers.toArray(arrP);
    snprintf(path, sizeof(path), "%s/passengers.%s", dir, useBinary ? "bin" : "csv");
    if ((useBinary ? savePassengersBinary(path, arrP, nP) : savePassengersCSV(path, arrP, nP)) != FILEIO_OK) allOk = false;
    delete[] arrP;

    int nB = sys.bookings.getSize();
    Booking* arrB = (nB > 0) ? new Booking[nB] : nullptr;
    if (nB > 0) sys.bookings.toArray(arrB);
    snprintf(path, sizeof(path), "%s/bookings.%s", dir, useBinary ? "bin" : "csv");
    if ((useBinary ? saveBookingsBinary(path, arrB, nB) : saveBookingsCSV(path, arrB, nB)) != FILEIO_OK) allOk = false;
    delete[] arrB;

    int nW = sys.bookingMgr.getTotalWaitlistCount();
    WaitlistEntry* arrW = (nW > 0) ? new WaitlistEntry[nW] : nullptr;
    if (nW > 0) nW = sys.bookingMgr.exportWaitlist(arrW);
    snprintf(path, sizeof(path), "%s/waitlist.%s", dir, useBinary ? "bin" : "csv");
    if ((useBinary ? saveWaitlistBinary(path, arrW, nW) : saveWaitlistCSV(path, arrW, nW)) != FILEIO_OK) allOk = false;
    delete[] arrW;

    return allOk;
}

// ============================================================================
// JSON Builders cho Frontend
// ============================================================================

static string buildStateJSON(FlightBookingSystem& sys, const string& sortMode) {
    ostringstream os;
    os << "{";

    // Stats
    os << "\"stats\":{"
       << "\"airports\":" << sys.flightMgr.getAirportTable().getSize() << ","
       << "\"routes\":" << sys.routeGraph.getNumEdges() << ","
       << "\"flights\":" << sys.flightMgr.getFlightTable().getSize() << ","
       << "\"passengers\":" << sys.passengers.getSize() << ","
       << "\"bookings\":" << sys.bookings.getSize() << ","
       << "\"waitlist\":" << sys.bookingMgr.getTotalWaitlistCount() << ","
       << "\"undoCount\":" << sys.bookingMgr.getUndoHistorySize()
       << "},";

    // Airports (sap xep tang dan theo airport_id)
    os << "\"airports\":[";
    int nA = sys.flightMgr.getAirportTable().getSize();
    if (nA > 0) {
        Airport* arrA = new Airport[nA];
        sys.flightMgr.getAirportTable().toArray(arrA);
        for (int i = 0; i < nA - 1; i++) {
            for (int j = i + 1; j < nA; j++) {
                if (strcmp(arrA[i].airport_id, arrA[j].airport_id) > 0) {
                    Airport tmp = arrA[i]; arrA[i] = arrA[j]; arrA[j] = tmp;
                }
            }
        }
        for (int i = 0; i < nA; i++) {
            if (i > 0) os << ",";
            os << "{\"airport_id\":\"" << jsonEscape(arrA[i].airport_id)
               << "\",\"name\":\"" << jsonEscape(arrA[i].name)
               << "\",\"city\":\"" << jsonEscape(arrA[i].city) << "\"}";
        }
        delete[] arrA;
    }
    os << "],";

    // Routes (tu Graph)
    os << "\"routes\":[";
    int nR = sys.routeGraph.getNumEdges();
    if (nR > 0) {
        Route* arrR = new Route[nR];
        int actualR = sys.routeGraph.exportRoutes(arrR, nR);
        for (int i = 0; i < actualR; i++) {
            if (i > 0) os << ",";
            os << "{\"route_id\":\"" << jsonEscape(arrR[i].route_id)
               << "\",\"origin\":\"" << jsonEscape(arrR[i].origin)
               << "\",\"destination\":\"" << jsonEscape(arrR[i].destination)
               << "\",\"base_price\":" << (long long)arrR[i].base_price
               << ",\"distance_km\":" << arrR[i].distance_km << "}";
        }
        delete[] arrR;
    }
    os << "],";

    // Flights (sap xep bang Merge Sort F5)
    os << "\"flights\":[";
    int nF = sys.flightMgr.getFlightTable().getSize();
    if (nF > 0) {
        Flight* arrF = new Flight[nF];
        sys.flightMgr.getFlightTable().toArray(arrF);
        if (sortMode == "price_asc") {
            sortFlightsByPrice(arrF, nF, true);
        } else if (sortMode == "price_desc") {
            sortFlightsByPrice(arrF, nF, false);
        } else if (sortMode == "time_desc") {
            sortFlightsByDepartTime(arrF, nF, false);
        } else if (sortMode == "multi_price_time") {
            SortCriterion c[2] = {{SORT_BY_PRICE, true}, {SORT_BY_DEPARTURE_TIME, true}};
            sortFlightsByCriteria(arrF, nF, c, 2);
        } else {
            sortFlightsByDepartTime(arrF, nF, true);
        }
        for (int i = 0; i < nF; i++) {
            if (i > 0) os << ",";
            os << "{\"flight_id\":\"" << jsonEscape(arrF[i].flight_id)
               << "\",\"route_id\":\"" << jsonEscape(arrF[i].route_id)
               << "\",\"origin\":\"" << jsonEscape(arrF[i].origin)
               << "\",\"destination\":\"" << jsonEscape(arrF[i].destination)
               << "\",\"departure_time\":\"" << jsonEscape(arrF[i].departure_time)
               << "\",\"price\":" << (long long)arrF[i].price
               << ",\"total_seats\":" << arrF[i].total_seats
               << ",\"available_seats\":" << arrF[i].available_seats
               << ",\"waitlist_count\":" << sys.bookingMgr.getWaitlistSize(arrF[i].flight_id) << "}";
        }
        delete[] arrF;
    }
    os << "],";

    // Passengers
    os << "\"passengers\":[";
    int nP = sys.passengers.getSize();
    if (nP > 0) {
        Passenger* arrP = new Passenger[nP];
        sys.passengers.toArray(arrP);
        for (int i = 0; i < nP; i++) {
            if (i > 0) os << ",";
            os << "{\"passenger_id\":\"" << jsonEscape(arrP[i].passenger_id)
               << "\",\"full_name\":\"" << jsonEscape(arrP[i].full_name)
               << "\",\"phone\":\"" << jsonEscape(arrP[i].phone)
               << "\",\"id_card\":\"" << jsonEscape(arrP[i].id_card) << "\"}";
        }
        delete[] arrP;
    }
    os << "],";

    // Bookings
    os << "\"bookings\":[";
    int nB = sys.bookings.getSize();
    if (nB > 0) {
        Booking* arrB = new Booking[nB];
        sys.bookings.toArray(arrB);
        // Sort nhe theo booking_id de bang hien thi on dinh
        for (int i = 0; i < nB - 1; i++) {
            for (int j = i + 1; j < nB; j++) {
                if (strcmp(arrB[i].booking_id, arrB[j].booking_id) > 0) {
                    Booking tmp = arrB[i]; arrB[i] = arrB[j]; arrB[j] = tmp;
                }
            }
        }
        for (int i = 0; i < nB; i++) {
            const Passenger* pax = sys.passengers.find(arrB[i].passenger_id);
            const Flight* fl = sys.flightMgr.findFlight(arrB[i].flight_id);
            if (i > 0) os << ",";
            os << "{\"booking_id\":\"" << jsonEscape(arrB[i].booking_id)
               << "\",\"passenger_id\":\"" << jsonEscape(arrB[i].passenger_id)
               << "\",\"passenger_name\":\"" << jsonEscape(pax ? pax->full_name : "")
               << "\",\"flight_id\":\"" << jsonEscape(arrB[i].flight_id)
               << "\",\"origin\":\"" << jsonEscape(fl ? fl->origin : "")
               << "\",\"destination\":\"" << jsonEscape(fl ? fl->destination : "")
               << "\",\"departure_time\":\"" << jsonEscape(fl ? fl->departure_time : "")
               << "\",\"seat\":\"" << jsonEscape(arrB[i].seat)
               << "\",\"status\":\"" << jsonEscape(arrB[i].status)
               << "\",\"booking_time\":\"" << jsonEscape(arrB[i].booking_time) << "\"}";
        }
        delete[] arrB;
    }
    os << "],";

    // Waitlist
    os << "\"waitlist\":[";
    int nW = sys.bookingMgr.getTotalWaitlistCount();
    if (nW > 0) {
        WaitlistEntry* arrW = new WaitlistEntry[nW];
        int actualW = sys.bookingMgr.exportWaitlist(arrW);
        for (int i = 0; i < actualW; i++) {
            const Passenger* pax = sys.passengers.find(arrW[i].passenger_id);
            if (i > 0) os << ",";
            os << "{\"flight_id\":\"" << jsonEscape(arrW[i].flight_id)
               << "\",\"passenger_id\":\"" << jsonEscape(arrW[i].passenger_id)
               << "\",\"passenger_name\":\"" << jsonEscape(pax ? pax->full_name : "")
               << "\",\"is_vip\":" << (arrW[i].is_vip ? "true" : "false")
               << ",\"position\":" << arrW[i].position
               << ",\"request_time\":\"" << jsonEscape(arrW[i].request_time) << "\"}";
        }
        delete[] arrW;
    }
    os << "],";

    // Top Undo Record
    UndoRecord topUndo;
    if (sys.bookingMgr.peekLastUndo(topUndo)) {
        os << "\"lastUndo\":{"
           << "\"booking_id\":\"" << jsonEscape(topUndo.cancelledBooking.booking_id) << "\","
           << "\"flight_id\":\"" << jsonEscape(topUndo.cancelledBooking.flight_id) << "\","
           << "\"passenger_id\":\"" << jsonEscape(topUndo.cancelledBooking.passenger_id) << "\","
           << "\"seat\":\"" << jsonEscape(topUndo.cancelledBooking.seat) << "\","
           << "\"seatReassigned\":" << (topUndo.seatReassigned ? "true" : "false")
           << "}";
    } else {
        os << "\"lastUndo\":null";
    }

    os << "}";
    return os.str();
}

// Live Benchmark API (Chay truc tiep thuat toan C++ cua Giang, Duc, Quan)
static unsigned long benchSeed = 20261209UL;
static unsigned long benchRand() {
    benchSeed = benchSeed * 1103515245UL + 12345UL;
    return (benchSeed >> 16) & 0x7fffUL;
}

static string runLiveBenchmarkJSON() {
    using Clock = std::chrono::high_resolution_clock;
    ostringstream os;
    os << "{\"ok\":true,";

    // 1. File I/O Benchmark (10k, 50k, 100k Bookings)
    int sizes[3] = {10000, 50000, 100000};
    os << "\"fileIO\":[";
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        Booking* src = new Booking[n];
        Booking* outCsv = new Booking[n];
        Booking* outBin = new Booking[n];
        for (int i = 0; i < n; i++) {
            snprintf(src[i].booking_id, sizeof(src[i].booking_id), "BK%d", i);
            snprintf(src[i].passenger_id, sizeof(src[i].passenger_id), "PAX%d", i % 20000);
            snprintf(src[i].flight_id, sizeof(src[i].flight_id), "VN%d", i % 5000);
            snprintf(src[i].seat, sizeof(src[i].seat), "%02d%c", 1 + (i % 30), 'A' + (i % 6));
            copySafe(src[i].status, (i % 10 == 0) ? "CANCELLED" : "BOOKED", sizeof(src[i].status));
            copySafe(src[i].booking_time, "2026-11-20 08:30", sizeof(src[i].booking_time));
        }
        int cCsv = 0, cBin = 0;
        auto t0 = Clock::now(); saveBookingsCSV("_web_bench.csv", src, n);
        auto t1 = Clock::now(); loadBookingsCSV("_web_bench.csv", outCsv, n, cCsv);
        auto t2 = Clock::now(); saveBookingsBinary("_web_bench.bin", src, n);
        auto t3 = Clock::now(); loadBookingsBinary("_web_bench.bin", outBin, n, cBin);
        auto t4 = Clock::now();
        long long szCsv = getFileSize("_web_bench.csv");
        long long szBin = getFileSize("_web_bench.bin");
        remove("_web_bench.csv");
        remove("_web_bench.bin");

        double wCsv = chrono::duration<double, milli>(t1 - t0).count();
        double rCsv = chrono::duration<double, milli>(t2 - t1).count();
        double wBin = chrono::duration<double, milli>(t3 - t2).count();
        double rBin = chrono::duration<double, milli>(t4 - t3).count();

        if (s > 0) os << ",";
        os << "{\"records\":" << n
           << ",\"csvWriteMs\":" << wCsv
           << ",\"binWriteMs\":" << wBin
           << ",\"csvReadMs\":" << rCsv
           << ",\"binReadMs\":" << rBin
           << ",\"csvKB\":" << ((double)szCsv / 1024.0)
           << ",\"binKB\":" << ((double)szBin / 1024.0) << "}";

        delete[] src; delete[] outCsv; delete[] outBin;
    }
    os << "],";

    // 2. Dijkstra Benchmark (50/200, 200/1000, 500/2500, 1000/5000)
    int Vs[4] = {50, 200, 500, 1000};
    int Es[4] = {200, 1000, 2500, 5000};
    os << "\"dijkstra\":[";
    for (int k = 0; k < 4; k++) {
        Graph g;
        int V = Vs[k], E = Es[k];
        for (int i = 0; i < V; i++) {
            Airport a;
            snprintf(a.airport_id, sizeof(a.airport_id), "A%03d", i);
            copySafe(a.name, "Airport", sizeof(a.name));
            copySafe(a.city, "City", sizeof(a.city));
            g.addAirport(a);
        }
        for (int i = 0; i < V - 1; i++) {
            char u[8], v[8];
            snprintf(u, sizeof(u), "A%03d", i);
            snprintf(v, sizeof(v), "A%03d", i + 1);
            g.addRoute(u, v, 500000.0 + (double)(benchRand() % 150) * 10000.0);
        }
        while (g.getNumEdges() < E) {
            int a = (int)(benchRand() % V), b = (int)(benchRand() % V);
            if (a == b) continue;
            char u[8], v[8];
            snprintf(u, sizeof(u), "A%03d", a);
            snprintf(v, sizeof(v), "A%03d", b);
            g.addRoute(u, v, 500000.0 + (double)(benchRand() % 200) * 10000.0);
        }
        const int Q = 100;
        auto t0 = Clock::now();
        for (int q = 0; q < Q; q++) {
            char u[8], v[8];
            snprintf(u, sizeof(u), "A%03d", (int)(benchRand() % V));
            snprintf(v, sizeof(v), "A%03d", (int)(benchRand() % V));
            Dijkstra::findCheapestPath(g, u, v);
        }
        auto t1 = Clock::now();
        double avgUs = chrono::duration<double, micro>(t1 - t0).count() / Q;
        if (k > 0) os << ",";
        os << "{\"v\":" << V << ",\"e\":" << g.getNumEdges() << ",\"avgUs\":" << avgUs << "}";
    }
    os << "],";

    // 3. Hash Table (100k lookup) & Merge Sort (10k flights)
    const int NF = 10000;
    Flight* fArr = new Flight[NF];
    FlightHashTable fHash(16384);
    for (int i = 0; i < NF; i++) {
        snprintf(fArr[i].flight_id, sizeof(fArr[i].flight_id), "VN%05d", i);
        copySafe(fArr[i].route_id, "RT001", sizeof(fArr[i].route_id));
        copySafe(fArr[i].origin, "HAN", sizeof(fArr[i].origin));
        copySafe(fArr[i].destination, "SGN", sizeof(fArr[i].destination));
        snprintf(fArr[i].departure_time, sizeof(fArr[i].departure_time), "2026-11-%02d %02d:%02d",
                 1 + (int)(benchRand() % 28), (int)(benchRand() % 24), (int)(benchRand() % 60));
        fArr[i].price = 500000.0 + (double)(benchRand() % 200) * 10000.0;
        fArr[i].total_seats = 180;
        fArr[i].available_seats = 100;
        fHash.insert(fArr[i]);
    }
    auto ts0 = Clock::now();
    SortCriterion c[2] = {{SORT_BY_PRICE, true}, {SORT_BY_DEPARTURE_TIME, true}};
    sortFlightsByCriteria(fArr, NF, c, 2);
    auto ts1 = Clock::now();
    double mergeSort10kMs = chrono::duration<double, milli>(ts1 - ts0).count();

    auto th0 = Clock::now();
    volatile int hits = 0;
    for (int i = 0; i < 10000; i++) {
        char key[12];
        snprintf(key, sizeof(key), "VN%05d", (int)(benchRand() % NF));
        if (fHash.find(key) != nullptr) hits++;
    }
    auto th1 = Clock::now();
    double hashLookupUs = chrono::duration<double, micro>(th1 - th0).count() / 10000.0;
    (void)hits;
    delete[] fArr;

    os << "\"mergeSort10kMs\":" << mergeSort10kMs
       << ",\"hashLookupUs\":" << hashLookupUs << "}";
    return os.str();
}

// ============================================================================
// HTTP Response & Routing
// ============================================================================

static void sendResponse(SOCKET client, const string& status, const string& contentType, const string& body) {
    ostringstream hdr;
    hdr << "HTTP/1.1 " << status << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Connection: close\r\n\r\n";
    string headerStr = hdr.str();
    send(client, headerStr.c_str(), (int)headerStr.size(), 0);
    if (!body.empty()) {
        size_t sent = 0;
        while (sent < body.size()) {
            int n = send(client, body.c_str() + sent, (int)(body.size() - sent), 0);
            if (n <= 0) break;
            sent += (size_t)n;
        }
    }
}

// Alternate two binary snapshots, publishing only a fully written set of six.
// Manual CSV and binary exports remain independent restore points.
static const char* latestSession() {
    ifstream pointer("data/session.current");
    char slot;
    if (!(pointer >> slot)) return nullptr;
    return slot == 'A' ? "data/session-A" : slot == 'B' ? "data/session-B" : nullptr;
}

static bool checkpoint(FlightBookingSystem& sys) {
    const char* current = latestSession();
    bool writeA = !current || strcmp(current, "data/session-A");
    const char* dir = writeA ? "data/session-A" : "data/session-B";
    if (!CreateDirectoryA(dir, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    if (!saveAllData(sys, dir, true)) return false;
    ofstream marker("data/session.tmp", ios::trunc);
    marker << (writeA ? 'A' : 'B');
    marker.close();
    return marker.good() && MoveFileExA("data/session.tmp", "data/session.current",
                                        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}

// Graph::addRoute retains the minimum price for parallel flights.
static void buildAvailableGraph(FlightBookingSystem& sys, Graph& available) {
    for (int i = 0; i < sys.routeGraph.getNumVertices(); ++i)
        available.addAirport(sys.routeGraph.getAirportByIndex(i));
    int n = sys.flightMgr.getFlightTable().getSize();
    unique_ptr<Flight[]> rows(new Flight[n]);
    sys.flightMgr.getFlightTable().toArray(rows.get());
    for (int i = 0; i < n; ++i) {
        const Flight& f = rows[i];
        if (f.available_seats > 0)
            available.addRoute(f.origin, f.destination, f.price, f.route_id);
    }
}

static int bookingCount(FlightBookingSystem& sys, const char* fid, bool activeOnly) {
    int n = sys.bookings.getSize(), count = 0;
    unique_ptr<Booking[]> rows(new Booking[n]);
    sys.bookings.toArray(rows.get());
    for (int i = 0; i < n; ++i)
        if (!strcmp(rows[i].flight_id, fid) && (!activeOnly || !strcmp(rows[i].status, "BOOKED")))
            ++count;
    return count;
}

static int inputNumber(const string& value) {
    if (value.empty() || value.find_first_not_of("0123456789") != string::npos) return -1;
    long long n = strtoll(value.c_str(), nullptr, 10);
    return n <= INT_MAX ? (int)n : -1;
}

static string readFileText(const char* filepath) {
    ifstream in(filepath, ios::binary);
    if (!in.is_open()) return "";
    ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static void handleRequest(unique_ptr<FlightBookingSystem>& live, SOCKET client,
                          const string& method, const string& fullPath, const string& body) {
    FlightBookingSystem& sys = *live;
    string path = fullPath;
    string query;
    size_t qpos = fullPath.find('?');
    if (qpos != string::npos) {
        path = fullPath.substr(0, qpos);
        query = fullPath.substr(qpos + 1);
    }

    auto replyChange = [&](bool changed, const ostringstream& response) {
        string json = response.str();
        if (changed && !checkpoint(*live)) {
            json.pop_back();
            json += ",\"saveWarning\":true}";
        }
        sendResponse(client, "200 OK", "application/json; charset=utf-8", json);
    };
    auto reject = [&](const char* message) {
        sendResponse(client, "200 OK", "application/json; charset=utf-8",
                     "{\"ok\":false,\"message\":\"" + jsonEscape(message) + "\"}");
    };

    // Serve UI
    if (method == "GET" && (path == "/" || path == "/index.html")) {
        string html = readFileText("ui/index.html");
        if (html.empty()) {
            sendResponse(client, "404 Not Found", "text/plain", "Khong tim thay file ui/index.html");
        } else {
            sendResponse(client, "200 OK", "text/html; charset=utf-8", html);
        }
        return;
    }

    // GET /api/state?sort=...
    if (method == "GET" && path == "/api/state") {
        string sortMode = getParam(query, "sort");
        sendResponse(client, "200 OK", "application/json; charset=utf-8", buildStateJSON(sys, sortMode));
        return;
    }

    // GET /api/booking/lookup?id=BK001 (F3 - Hash Table O(1))
    if (method == "GET" && path == "/api/booking/lookup") {
        string id = getParam(query, "id");
        auto t0 = chrono::high_resolution_clock::now();
        const Booking* bk = sys.bookings.find(id.c_str());
        auto t1 = chrono::high_resolution_clock::now();
        double elapsedUs = chrono::duration<double, micro>(t1 - t0).count();

        if (bk == nullptr) {
            ostringstream os;
            os << "{\"found\":false,\"elapsedUs\":" << elapsedUs
               << ",\"message\":\"Khong tim thay ma dat cho " << jsonEscape(id.c_str()) << "\"}";
            sendResponse(client, "200 OK", "application/json; charset=utf-8", os.str());
            return;
        }
        const Passenger* pax = sys.passengers.find(bk->passenger_id);
        const Flight* fl = sys.flightMgr.findFlight(bk->flight_id);
        ostringstream os;
        os << "{\"found\":true,\"elapsedUs\":" << elapsedUs << ",\"booking\":{"
           << "\"booking_id\":\"" << jsonEscape(bk->booking_id) << "\","
           << "\"passenger_id\":\"" << jsonEscape(bk->passenger_id) << "\","
           << "\"passenger_name\":\"" << jsonEscape(pax ? pax->full_name : "") << "\","
           << "\"phone\":\"" << jsonEscape(pax ? pax->phone : "") << "\","
           << "\"id_card\":\"" << jsonEscape(pax ? pax->id_card : "") << "\","
           << "\"flight_id\":\"" << jsonEscape(bk->flight_id) << "\","
           << "\"origin\":\"" << jsonEscape(fl ? fl->origin : "") << "\","
           << "\"destination\":\"" << jsonEscape(fl ? fl->destination : "") << "\","
           << "\"departure_time\":\"" << jsonEscape(fl ? fl->departure_time : "") << "\","
           << "\"price\":" << (fl ? (long long)fl->price : 0) << ","
           << "\"seat\":\"" << jsonEscape(bk->seat) << "\","
           << "\"status\":\"" << jsonEscape(bk->status) << "\","
           << "\"booking_time\":\"" << jsonEscape(bk->booking_time) << "\"}}";
        sendResponse(client, "200 OK", "application/json; charset=utf-8", os.str());
        return;
    }

    // GET /api/dijkstra?origin=HPH&dest=PQC (F6)
    if (method == "GET" && path == "/api/dijkstra") {
        string origin = getParam(query, "origin");
        string dest = getParam(query, "dest");
        Graph available;
        buildAvailableGraph(sys, available);
        auto t0 = chrono::high_resolution_clock::now();
        PathResult res = Dijkstra::findCheapestPath(available, origin.c_str(), dest.c_str());
        auto t1 = chrono::high_resolution_clock::now();
        double elapsedUs = chrono::duration<double, micro>(t1 - t0).count();

        ostringstream os;
        os << "{\"found\":" << (res.found ? "true" : "false")
           << ",\"elapsedUs\":" << elapsedUs
           << ",\"totalCost\":" << (res.found ? (long long)res.totalCost : 0)
           << ",\"legs\":" << (res.found && res.pathLength > 0 ? res.pathLength - 1 : 0)
           << ",\"path\":[";
        for (int i = 0; i < res.pathLength; i++) {
            Airport ap = available.getAirportByIndex(res.pathIndices[i]);
            if (i > 0) os << ",";
            os << "{\"airport_id\":\"" << jsonEscape(ap.airport_id)
               << "\",\"name\":\"" << jsonEscape(ap.name)
               << "\",\"city\":\"" << jsonEscape(ap.city) << "\"}";
        }
        os << "],\"segments\":[";
        for (int i = 0; i + 1 < res.pathLength; i++) {
            int u = res.pathIndices[i], v = res.pathIndices[i + 1];
            double segPrice = 0;
            EdgeNode* e = available.getAdjList(u);
            while (e != nullptr) {
                if (e->destIndex == v) { segPrice = e->price; break; }
                e = e->next;
            }
            Airport au = available.getAirportByIndex(u);
            Airport av = available.getAirportByIndex(v);
            if (i > 0) os << ",";
            os << "{\"from\":\"" << jsonEscape(au.airport_id)
               << "\",\"to\":\"" << jsonEscape(av.airport_id)
               << "\",\"price\":" << (long long)segPrice << "}";
        }
        os << "]}";
        sendResponse(client, "200 OK", "application/json; charset=utf-8", os.str());
        return;
    }

    // POST /api/airport/add or /api/airport/update (F1)
    if (method == "POST" && (path == "/api/airport/add" || path == "/api/airport/update")) {
        Airport a;
        copySafe(a.airport_id, getParam(body, "airport_id").c_str(), sizeof(a.airport_id));
        copySafe(a.name, getParam(body, "name").c_str(), sizeof(a.name));
        copySafe(a.city, getParam(body, "city").c_str(), sizeof(a.city));
        bool edit = path == "/api/airport/update";
        if (getParam(body, "airport_id").size() >= sizeof(a.airport_id) ||
            getParam(body, "name").size() >= sizeof(a.name) ||
            getParam(body, "city").size() >= sizeof(a.city) ||
            !fieldsOK(a) || !*a.name || !*a.city ||
            (!edit && sys.routeGraph.getNumVertices() >= MAX_AIRPORTS))
            return reject("Thông tin sân bay không hợp lệ.");
        ResultCode rc = edit ? sys.flightMgr.updateAirport(a) : sys.flightMgr.addAirport(a);
        if (rc == RESULT_OK) {
            if (edit) sys.routeGraph.updateAirport(a);
            else sys.routeGraph.addAirport(a);
        }
        ostringstream os;
        os << "{\"ok\":" << (rc == RESULT_OK ? "true" : "false")
           << ",\"message\":\"" << jsonEscape(getResultMessage(rc)) << "\"}";
        replyChange(rc == RESULT_OK, os);
        return;
    }

    // POST /api/airport/delete (F1 - Chan xoa neu san bay dang duoc chuyen bay hoac tuyen bay su dung)
    if (method == "POST" && path == "/api/airport/delete") {
        string aid = getParam(body, "airport_id");
        // Kiem tra co tuyen bay nao trong do thi dung san bay nay khong
        bool usedInRoute = false;
        int nR = sys.routeGraph.getNumEdges();
        Route* arrR = (nR > 0) ? new Route[nR] : nullptr;
        int actualR = (nR > 0) ? sys.routeGraph.exportRoutes(arrR, nR) : 0;
        for (int i = 0; i < actualR; i++) {
            if (strcmp(arrR[i].origin, aid.c_str()) == 0 ||
                strcmp(arrR[i].destination, aid.c_str()) == 0) {
                usedInRoute = true;
                break;
            }
        }
        if (usedInRoute) {
            delete[] arrR;
            ostringstream os;
            os << "{\"ok\":false,\"message\":\"Khong the xoa san bay " << jsonEscape(aid.c_str())
               << " vi dang duoc su dung trong mang luoi tuyen bay!\"}";
            sendResponse(client, "200 OK", "application/json; charset=utf-8", os.str());
            return;
        }

        // Kiem tra co chuyen bay nao dung san bay nay khong (FlightManager tra RESULT_IN_USE)
        ResultCode rc = sys.flightMgr.removeAirport(aid.c_str());
        if (rc == RESULT_OK) {
            // Dong bo lai Graph sau khi xoa san bay khong dung
            sys.routeGraph.clear();
            int nA = sys.flightMgr.getAirportTable().getSize();
            if (nA > 0) {
                Airport* arrA = new Airport[nA];
                sys.flightMgr.getAirportTable().toArray(arrA);
                for (int i = 0; i < nA; i++) sys.routeGraph.addAirport(arrA[i]);
                delete[] arrA;
            }
            for (int i = 0; i < actualR; i++) sys.routeGraph.addRouteFromModel(arrR[i]);
        }
        delete[] arrR;

        ostringstream os;
        if (rc == RESULT_IN_USE) {
            os << "{\"ok\":false,\"message\":\"Khong the xoa san bay " << jsonEscape(aid.c_str())
               << " vi dang co chuyen bay su dung!\"}";
        } else {
            os << "{\"ok\":" << (rc == RESULT_OK ? "true" : "false")
               << ",\"message\":\"" << jsonEscape(getResultMessage(rc)) << "\"}";
        }
        replyChange(rc == RESULT_OK, os);
        return;
    }

    // POST /api/route/add (F6)
    if (method == "POST" && path == "/api/route/add") {
        Route r;
        copySafe(r.route_id, getParam(body, "route_id").c_str(), sizeof(r.route_id));
        copySafe(r.origin, getParam(body, "origin").c_str(), sizeof(r.origin));
        copySafe(r.destination, getParam(body, "destination").c_str(), sizeof(r.destination));
        r.base_price = inputNumber(getParam(body, "base_price"));
        r.distance_km = inputNumber(getParam(body, "distance_km"));
        bool ok = fieldsOK(r) && r.distance_km > 0 && sys.routeGraph.addRouteFromModel(r);
        ostringstream os;
        os << "{\"ok\":" << (ok ? "true" : "false")
           << ",\"message\":\"" << (ok ? "Da them/cap nhat tuyen bay vao do thi!" : "Tuyen bay khong hop le (san bay phai ton tai, khac nhau, gia >= 0)") << "\"}";
        replyChange(ok, os);
        return;
    }

    // POST /api/flight/add or /api/flight/update (F1)
    if (method == "POST" && (path == "/api/flight/add" || path == "/api/flight/update")) {
        Flight f;
        copySafe(f.flight_id, getParam(body, "flight_id").c_str(), sizeof(f.flight_id));
        copySafe(f.route_id, getParam(body, "route_id").c_str(), sizeof(f.route_id));
        copySafe(f.origin, getParam(body, "origin").c_str(), sizeof(f.origin));
        copySafe(f.destination, getParam(body, "destination").c_str(), sizeof(f.destination));
        copySafe(f.departure_time, getParam(body, "departure_time").c_str(), sizeof(f.departure_time));
        f.price = inputNumber(getParam(body, "price"));
        f.total_seats = inputNumber(getParam(body, "total_seats"));
        f.available_seats = inputNumber(getParam(body, "available_seats"));
        bool edit = path == "/api/flight/update";
        if (getParam(body, "flight_id").size() >= sizeof(f.flight_id) ||
            !fieldsOK(f) || !f.isValid()) return reject("Thông tin chuyến bay không hợp lệ.");
        if (edit) {
            Flight* old = sys.flightMgr.findFlight(f.flight_id);
            if (!old) return reject("Không tìm thấy chuyến bay.");
            int waiting = sys.bookingMgr.getWaitlistSize(f.flight_id);
            int booked = bookingCount(sys, f.flight_id, true);
            if ((waiting && f.available_seats != 0) || f.total_seats - f.available_seats < booked)
                return reject("Số ghế không khớp với vé đã đặt hoặc hàng chờ.");
            if ((waiting || booked) && (strcmp(old->origin, f.origin) ||
                                         strcmp(old->destination, f.destination)))
                return reject("Không thể đổi hành trình khi còn vé hoặc khách chờ.");
        }
        ResultCode rc = edit ? sys.flightMgr.updateFlight(f) : sys.flightMgr.addFlight(f);
        ostringstream os;
        os << "{\"ok\":" << (rc == RESULT_OK ? "true" : "false")
           << ",\"message\":\"" << jsonEscape(getResultMessage(rc)) << "\"}";
        replyChange(rc == RESULT_OK, os);
        return;
    }

    // POST /api/flight/delete (F1 - Chan xoa neu chuyen bay dang co ve da dat hoac khach trong hang cho)
    if (method == "POST" && path == "/api/flight/delete") {
        string fid = getParam(body, "flight_id");
        int activeBookings = bookingCount(sys, fid.c_str(), true);
        if (!activeBookings && bookingCount(sys, fid.c_str(), false))
            return reject("Chuyến bay đang có lịch sử vé đã hủy.");
        int waitCount = sys.bookingMgr.getWaitlistSize(fid.c_str());
        if (activeBookings > 0 || waitCount > 0) {
            ostringstream os;
            os << "{\"ok\":false,\"message\":\"Khong the xoa chuyen bay " << jsonEscape(fid.c_str())
               << " vi dang co " << activeBookings << " ve da dat va "
               << waitCount << " khach trong danh sach cho!\"}";
            sendResponse(client, "200 OK", "application/json; charset=utf-8", os.str());
            return;
        }

        ResultCode rc = sys.flightMgr.removeFlight(fid.c_str());
        ostringstream os;
        os << "{\"ok\":" << (rc == RESULT_OK ? "true" : "false")
           << ",\"message\":\"" << jsonEscape(getResultMessage(rc)) << "\"}";
        replyChange(rc == RESULT_OK, os);
        return;
    }

    // POST /api/booking/create (F2 & F4)
    if (method == "POST" && path == "/api/booking/create") {
        string fid = getParam(body, "flight_id");
        string paxId = getParam(body, "passenger_id");
        string fullName = getParam(body, "full_name");
        string phone = getParam(body, "phone");
        string idCard = getParam(body, "id_card");
        string seat = getParam(body, "seat");

        Flight* fl = sys.flightMgr.findFlight(fid.c_str());
        if (fl == nullptr) {
            sendResponse(client, "200 OK", "application/json; charset=utf-8",
                         "{\"ok\":false,\"message\":\"Khong tim thay chuyen bay\"}");
            return;
        }

        bool newPassenger = paxId.empty();
        string vip = getParam(body, "is_vip");
        if (!vip.empty() && vip != "true" && vip != "false" && vip != "1" && vip != "0")
            return reject("Hạng khách không hợp lệ.");
        if (fl->available_seats > 0 && (seat.empty() || seat.size() >= sizeof(Booking::seat) ||
            seat.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") != string::npos))
            return reject("Vui lòng nhập số ghế hợp lệ.");
        if (newPassenger) {
            if (fullName.size() >= sizeof(Passenger::full_name) ||
                phone.size() >= sizeof(Passenger::phone) || idCard.size() >= sizeof(Passenger::id_card))
                return reject("Thông tin hành khách quá dài.");
            Passenger p;
            generateNextPassengerId(sys, p.passenger_id, sizeof(p.passenger_id));
            copySafe(p.full_name, fullName.c_str(), sizeof(p.full_name));
            copySafe(p.phone, phone.c_str(), sizeof(p.phone));
            copySafe(p.id_card, idCard.c_str(), sizeof(p.id_card));
            if (!fieldsOK(p) || !p.isValid() || !sys.passengers.insert(p)) {
                sendResponse(client, "200 OK", "application/json; charset=utf-8",
                             "{\"ok\":false,\"message\":\"Vui long nhap ho ten hanh khach moi\"}");
                return;
            }
            paxId = p.passenger_id;
        } else if (sys.passengers.find(paxId.c_str()) == nullptr) {
            sendResponse(client, "200 OK", "application/json; charset=utf-8",
                         "{\"ok\":false,\"message\":\"Ma hanh khach khong ton tai\"}");
            return;
        }

        Booking newBk;
        generateNextBookingId(sys, newBk.booking_id, sizeof(newBk.booking_id));
        copySafe(newBk.passenger_id, paxId.c_str(), sizeof(newBk.passenger_id));
        copySafe(newBk.flight_id, fid.c_str(), sizeof(newBk.flight_id));
        copySafe(newBk.seat, seat.c_str(), sizeof(newBk.seat));
        copySafe(newBk.status, "BOOKED", sizeof(newBk.status));
        getCurrentTimeString(newBk.booking_time, sizeof(newBk.booking_time));

        int bkCount = fl->available_seats ? sys.bookings.getSize() : 0;
        Booking* existingArr = (bkCount > 0) ? new Booking[bkCount] : nullptr;
        if (bkCount > 0) sys.bookings.toArray(existingArr);

        WaitlistEntry waitEntry;
        bool autoWait = (fl->available_seats == 0);
        BookingResult res = sys.bookingMgr.bookTicket(*fl, newBk, existingArr, bkCount, autoWait, &waitEntry,
                                                    vip == "true" || vip == "1");
        delete[] existingArr;

        ostringstream os;
        if (res == BOOKING_OK) {
            sys.bookings.insert(newBk);
            os << "{\"ok\":true,\"waitlisted\":false,\"booking_id\":\"" << jsonEscape(newBk.booking_id)
               << "\",\"message\":\"Dat ve thanh cong! Ma dat cho: " << jsonEscape(newBk.booking_id) << "\"}";
        } else if (res == BOOKING_ADDED_TO_WAITLIST) {
            int rank = sys.bookingMgr.waitlistRank(fid.c_str(), paxId.c_str());
            os << "{\"ok\":true,\"waitlisted\":true,\"position\":" << rank
               << ",\"registration\":" << waitEntry.position
               << ",\"is_vip\":" << (waitEntry.is_vip ? "true" : "false")
               << ",\"message\":\"Đã đăng ký chờ " << (waitEntry.is_vip ? "VIP" : "thường")
               << " cho " << jsonEscape(waitEntry.passenger_id) << " ở vị trí #" << rank << ".\"}";
        } else {
            if (newPassenger) sys.passengers.remove(paxId.c_str());
            os << "{\"ok\":false,\"message\":\"" << jsonEscape(getBookingResultMessage(res)) << "\"}";
        }
        replyChange(res == BOOKING_OK || res == BOOKING_ADDED_TO_WAITLIST, os);
        return;
    }

    // POST /api/booking/cancel (F2, F4, F7)
    if (method == "POST" && path == "/api/booking/cancel") {
        string bid = getParam(body, "booking_id");
        Booking* bk = sys.bookings.find(bid.c_str());
        if (bk == nullptr) {
            sendResponse(client, "200 OK", "application/json; charset=utf-8",
                         "{\"ok\":false,\"message\":\"Khong tim thay ma ve\"}");
            return;
        }
        Flight* fl = sys.flightMgr.findFlight(bk->flight_id);
        if (fl == nullptr) {
            sendResponse(client, "200 OK", "application/json; charset=utf-8",
                         "{\"ok\":false,\"message\":\"Khong tim thay chuyen bay tuong ung\"}");
            return;
        }
        char nextBkId[12];
        generateNextBookingId(sys, nextBkId, sizeof(nextBkId));
        char nowTime[20];
        getCurrentTimeString(nowTime, sizeof(nowTime));

        Booking reassignedBk;
        bool wasReassigned = false;
        BookingResult res = sys.bookingMgr.cancelBookingAndReassign(*fl, *bk, nextBkId, nowTime,
                                                                    &reassignedBk, &wasReassigned);
        ostringstream os;
        if (res != BOOKING_OK) {
            os << "{\"ok\":false,\"message\":\"" << jsonEscape(getBookingResultMessage(res)) << "\"}";
        } else if (wasReassigned) {
            sys.bookings.insert(reassignedBk);
            os << "{\"ok\":true,\"reassigned\":true,\"new_booking_id\":\"" << jsonEscape(reassignedBk.booking_id)
               << "\",\"new_passenger_id\":\"" << jsonEscape(reassignedBk.passenger_id)
               << "\",\"message\":\"Da huy ve " << jsonEscape(bk->booking_id)
               << " va TU DONG cap ghe " << jsonEscape(reassignedBk.seat)
               << " cho khach cho " << jsonEscape(reassignedBk.passenger_id)
               << " (ma ve moi: " << jsonEscape(reassignedBk.booking_id) << ")\"}";
        } else {
            os << "{\"ok\":true,\"reassigned\":false,\"message\":\"Da huy ve "
               << jsonEscape(bk->booking_id) << " va hoan 1 ghe trong. Co the bam Hoan tac (Undo)!\"}";
        }
        replyChange(res == BOOKING_OK, os);
        return;
    }

    // POST /api/booking/undo (F7 - Stack LIFO)
    if (method == "POST" && path == "/api/booking/undo") {
        UndoRecord rec;
        if (!sys.bookingMgr.peekLastUndo(rec)) {
            sendResponse(client, "200 OK", "application/json; charset=utf-8",
                         "{\"ok\":false,\"message\":\"Stack Undo dang rong, khong co thao tac huy nao!\"}");
            return;
        }
        Booking* bk = sys.bookings.find(rec.cancelledBooking.booking_id);
        Flight* fl = sys.flightMgr.findFlight(rec.cancelledBooking.flight_id);
        if (bk == nullptr || fl == nullptr) {
            sendResponse(client, "200 OK", "application/json; charset=utf-8",
                         "{\"ok\":false,\"message\":\"Khong tim thay ve hoac chuyen bay de hoan tac\"}");
            return;
        }
        BookingResult res = sys.bookingMgr.undoLastCancellation(*fl, *bk);
        ostringstream os;
        if (res == BOOKING_OK) {
            os << "{\"ok\":true,\"message\":\"HOAN TAC THANH CONG! Da khoi phuc ve "
               << jsonEscape(bk->booking_id) << " (ghe " << jsonEscape(bk->seat) << ") ve trang thai BOOKED!\"}";
        } else {
            os << "{\"ok\":false,\"message\":\"" << jsonEscape(getBookingResultMessage(res)) << "\"}";
        }
        replyChange(res == BOOKING_OK, os);
        return;
    }

    // POST /api/file/save & /api/file/load (F8)
    if (method == "POST" && path == "/api/file/save") {
        bool bin = (getParam(body, "format") == "binary");
        auto t0 = chrono::high_resolution_clock::now();
        bool ok = saveAllData(sys, "data", bin);
        auto t1 = chrono::high_resolution_clock::now();
        double ms = chrono::duration<double, milli>(t1 - t0).count();
        ostringstream os;
        os << "{\"ok\":" << (ok ? "true" : "false") << ",\"elapsedMs\":" << ms
           << ",\"message\":\"" << (ok ? (bin ? "Da luu 6 bang ra data/*.bin (Binary)" : "Da luu 6 bang ra data/*.csv (CSV)")
                                       : "Co loi khi luu file") << "\"}";
        sendResponse(client, "200 OK", "application/json; charset=utf-8", os.str());
        return;
    }

    if (method == "POST" && path == "/api/file/load") {
        bool bin = (getParam(body, "format") == "binary");
        auto t0 = chrono::high_resolution_clock::now();
        string error;
        bool ok = loadAllData(live, "data", bin, error);
        auto t1 = chrono::high_resolution_clock::now();
        double ms = chrono::duration<double, milli>(t1 - t0).count();
        ostringstream os;
        os << "{\"ok\":" << (ok ? "true" : "false") << ",\"elapsedMs\":" << ms
           << ",\"message\":\"" << (ok ? (bin ? "Da nap lai 6 bang tu data/*.bin (Binary)" : "Da nap lai 6 bang tu data/*.csv (CSV)")
                                       : "Không thể nạp " + error + ". Dữ liệu hiện tại được giữ nguyên.") << "\"}";
        replyChange(ok, os);
        return;
    }

    // POST /api/benchmark
    if (method == "POST" && path == "/api/benchmark") {
        sendResponse(client, "200 OK", "application/json; charset=utf-8", runLiveBenchmarkJSON());
        return;
    }

    sendResponse(client, "404 Not Found", "application/json", "{\"ok\":false,\"message\":\"Endpoint not found\"}");
}

int main(int argc, char* argv[]) {
    int port = 8099;
    if (argc >= 2 && atoi(argv[1]) > 0) {
        port = atoi(argv[1]);
    }
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup that bai!\n";
        return 1;
    }

    unique_ptr<FlightBookingSystem> live;
    string error;
    const char* session = latestSession();
    if (session && !loadAllData(live, session, true, error)) {
        cerr << "Loi ban tu luu: " << error << ". Thu phien truoc.\n";
        const char* previous = strcmp(session, "data/session-A") ? "data/session-A" : "data/session-B";
        if (!loadAllData(live, previous, true, error))
            cerr << "Khong co phien truoc hop le. Thu nap CSV.\n";
    }
    if (!live && !loadAllData(live, "data", false, error)) {
        cerr << "Khong the khoi dong: " << error << "\n";
        WSACleanup();
        return 1;
    }
    {
        FlightBookingSystem& sys = *live;
        cout << "[OK] Da nap du lieu ("
             << sys.flightMgr.getAirportTable().getSize() << " san bay, "
             << sys.routeGraph.getNumEdges() << " tuyen, "
             << sys.flightMgr.getFlightTable().getSize() << " chuyen bay, "
             << sys.bookings.getSize() << " ve, "
             << sys.bookingMgr.getTotalWaitlistCount() << " cho).\n";
    }

    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        cerr << "Khong tao duoc socket!\n";
        WSACleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons((u_short)port);

    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cerr << "Khong bind duoc cong " << port << " (co the cong dang duoc dung)!\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "listen() that bai!\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    cout << "==============================================================\n";
    cout << "  SKYBOOK DSA - WEB APP SERVER DANG CHAY TAI:\n";
    cout << "  >>>  http://localhost:" << port << "  <<<\n";
    cout << "  Nhan Ctrl + C de dung server.\n";
    cout << "==============================================================\n";
    cout.flush();

    while (true) {
        SOCKET client = accept(listenSock, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        char buf[16384];
        int received = recv(client, buf, sizeof(buf) - 1, 0);
        if (received > 0) {
            buf[received] = '\0';
            string req(buf, received);

            // Neu co Content-Length ma chua doc het body, doc not
            size_t headerEnd = req.find("\r\n\r\n");
            if (headerEnd != string::npos) {
                size_t clPos = req.find("Content-Length:");
                if (clPos == string::npos) clPos = req.find("content-length:");
                if (clPos != string::npos && clPos < headerEnd) {
                    int contentLen = atoi(req.c_str() + clPos + 15);
                    while ((int)(req.size() - (headerEnd + 4)) < contentLen) {
                        int more = recv(client, buf, sizeof(buf) - 1, 0);
                        if (more <= 0) break;
                        req.append(buf, more);
                    }
                }
            }

            size_t lineEnd = req.find("\r\n");
            string firstLine = (lineEnd != string::npos) ? req.substr(0, lineEnd) : req;
            istringstream ls(firstLine);
            string method, fullPath;
            ls >> method >> fullPath;

            string body = (headerEnd != string::npos) ? req.substr(headerEnd + 4) : "";
            handleRequest(live, client, method, fullPath, body);
        }
        closesocket(client);
    }

    closesocket(listenSock);
    WSACleanup();
    return 0;
}
