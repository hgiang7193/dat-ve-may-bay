#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdio>
#include <ctime>

#include "common/Models.h"
#include "hash_sort_quan/HashTable.h"
#include "hash_sort_quan/MergeSort.h"
#include "hash_sort_quan/FlightManager.h"
#include "graph_duc/Graph.h"
#include "graph_duc/Dijkstra.h"
#include "queue_stack_hoan/BookingManager.h"
#include "fileio_giang/FileIO.h"

// ============================================================================
// main.cpp - Chuong trinh chinh He thong Dat ve May bay (Console UI: F1 -> F8)
// Tich hop 4 module (khong dung STL container):
//   - hash_sort_quan/   : F1 (Quan ly CB/SB), F3 (Tra cuu ve), F5 (Sap xep)
//   - queue_stack_hoan/ : F2 (Dat/Huy ve), F4 (Danh sach cho), F7 (Hoan tac Undo)
//   - graph_duc/        : F6 (Mang bay Danh sach ke + Min-Heap + Dijkstra)
//   - fileio_giang/     : F8 (Doc/Ghi 6 bang du lieu CSV & Binary)
//
// Bien dich:
//   g++ -std=c++11 -O2 -Wall main.cpp graph_duc/Graph.cpp graph_duc/Dijkstra.cpp
//       hash_sort_quan/FlightManager.cpp hash_sort_quan/HashTable.cpp hash_sort_quan/MergeSort.cpp
//       fileio_giang/FileIO.cpp queue_stack_hoan/BookingManager.cpp -o booking_system.exe
// ============================================================================

using namespace std;

// Khoa cho bang bam hanh khach (su dung template HashTable<T> tu hash_sort_quan)
static const char* getPassengerKey(const Passenger& p) {
    return p.passenger_id;
}

class PassengerHashTable : public HashTable<Passenger> {
public:
    explicit PassengerHashTable(int initialCapacity = 32)
        : HashTable<Passenger>(getPassengerKey, initialCapacity) {}
};

// Trang thai tong the cua he thong trong RAM
struct FlightBookingSystem {
    FlightManager flightMgr;       // F1, F5 (AirportHashTable + FlightHashTable)
    BookingHashTable bookings;     // F3 (BookingHashTable)
    PassengerHashTable passengers; // Quan ly hanh khach (PassengerHashTable)
    Graph routeGraph;              // F6 (Do thi tuyen bay)
    BookingManager bookingMgr;     // F2, F4, F7 (Queue waitlist + Stack undo)
    int nextBookingSeq;
    int nextPassengerSeq;

    FlightBookingSystem() : nextBookingSeq(1), nextPassengerSeq(1) {}
};

// ============================================================================
// Ham tien ich nhap lieu an toan & dinh dang thoi gian
// ============================================================================

static void copySafe(char* dest, const char* src, int maxLen) {
    if (dest == nullptr || maxLen <= 0) return;
    if (src == nullptr) {
        dest[0] = '\0';
        return;
    }
    int i = 0;
    while (i < maxLen - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

static bool readLine(const char* prompt, char* buf, int maxLen) {
    if (prompt != nullptr) cout << prompt;
    if (!cin.getline(buf, maxLen)) {
        if (cin.eof()) return false;
        cin.clear();
        cin.ignore(10000, '\n');
        buf[0] = '\0';
        return true;
    }
    int len = (int)strlen(buf);
    while (len > 0 && (buf[len - 1] == '\r' || buf[len - 1] == '\n')) {
        buf[--len] = '\0';
    }
    return true;
}

static bool readInt(const char* prompt, int& outVal) {
    char buf[64];
    while (true) {
        if (!readLine(prompt, buf, sizeof(buf))) return false;
        char* endPtr = nullptr;
        long val = strtol(buf, &endPtr, 10);
        if (buf[0] != '\0' && endPtr != nullptr && *endPtr == '\0') {
            outVal = (int)val;
            return true;
        }
        cout << "  [!] Vui long nhap so nguyen hop le.\n";
    }
}

static bool readDouble(const char* prompt, double& outVal) {
    char buf[64];
    while (true) {
        if (!readLine(prompt, buf, sizeof(buf))) return false;
        char* endPtr = nullptr;
        double val = strtod(buf, &endPtr);
        if (buf[0] != '\0' && endPtr != nullptr && *endPtr == '\0') {
            outVal = val;
            return true;
        }
        cout << "  [!] Vui long nhap so thuc hop le.\n";
    }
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

// ============================================================================
// F8: Nap va Luu toan bo 6 bang du lieu (CSV hoac Binary)
// ============================================================================

static void resetSystem(FlightBookingSystem& sys) {
    sys.flightMgr.getFlightTable().clear();
    sys.flightMgr.getAirportTable().clear();
    sys.bookings.clear();
    sys.passengers.clear();
    sys.routeGraph.clear();
    sys.bookingMgr.clear();
    sys.nextBookingSeq = 1;
    sys.nextPassengerSeq = 1;
}

static bool loadAllData(FlightBookingSystem& sys, const char* dir, bool useBinary) {
    resetSystem(sys);
    char path[256];
    int okTables = 0;

    // 1. Airports
    snprintf(path, sizeof(path), "%s/airports.%s", dir, useBinary ? "bin" : "csv");
    int capA = useBinary ? getBinaryRecordCount(path, "AIRP") : countCSVRows(path);
    if (capA > 0) {
        Airport* arr = new Airport[capA];
        int n = 0;
        FileIOResult res = useBinary ? loadAirportsBinary(path, arr, capA, n)
                                     : loadAirportsCSV(path, arr, capA, n);
        if (res == FILEIO_OK) {
            for (int i = 0; i < n; i++) {
                sys.flightMgr.addAirport(arr[i]);
                sys.routeGraph.addAirport(arr[i]);
            }
            okTables++;
        }
        delete[] arr;
    }

    // 2. Routes
    snprintf(path, sizeof(path), "%s/routes.%s", dir, useBinary ? "bin" : "csv");
    int capR = useBinary ? getBinaryRecordCount(path, "ROUT") : countCSVRows(path);
    if (capR > 0) {
        Route* arr = new Route[capR];
        int n = 0;
        FileIOResult res = useBinary ? loadRoutesBinary(path, arr, capR, n)
                                     : loadRoutesCSV(path, arr, capR, n);
        if (res == FILEIO_OK) {
            for (int i = 0; i < n; i++) {
                sys.routeGraph.addRouteFromModel(arr[i]);
            }
            okTables++;
        }
        delete[] arr;
    }

    // 3. Flights
    snprintf(path, sizeof(path), "%s/flights.%s", dir, useBinary ? "bin" : "csv");
    int capF = useBinary ? getBinaryRecordCount(path, "FLGT") : countCSVRows(path);
    if (capF > 0) {
        Flight* arr = new Flight[capF];
        int n = 0;
        FileIOResult res = useBinary ? loadFlightsBinary(path, arr, capF, n)
                                     : loadFlightsCSV(path, arr, capF, n);
        if (res == FILEIO_OK) {
            for (int i = 0; i < n; i++) {
                sys.flightMgr.addFlight(arr[i]);
            }
            okTables++;
        }
        delete[] arr;
    }

    // 4. Passengers
    snprintf(path, sizeof(path), "%s/passengers.%s", dir, useBinary ? "bin" : "csv");
    int capP = useBinary ? getBinaryRecordCount(path, "PAXN") : countCSVRows(path);
    if (capP > 0) {
        Passenger* arr = new Passenger[capP];
        int n = 0;
        FileIOResult res = useBinary ? loadPassengersBinary(path, arr, capP, n)
                                     : loadPassengersCSV(path, arr, capP, n);
        if (res == FILEIO_OK) {
            for (int i = 0; i < n; i++) {
                sys.passengers.insert(arr[i]);
                int seq = parseTrailingNumber(arr[i].passenger_id, "PAX");
                if (seq >= sys.nextPassengerSeq) sys.nextPassengerSeq = seq + 1;
            }
            okTables++;
        }
        delete[] arr;
    }

    // 5. Bookings
    snprintf(path, sizeof(path), "%s/bookings.%s", dir, useBinary ? "bin" : "csv");
    int capB = useBinary ? getBinaryRecordCount(path, "BOOK") : countCSVRows(path);
    if (capB > 0) {
        Booking* arr = new Booking[capB];
        int n = 0;
        FileIOResult res = useBinary ? loadBookingsBinary(path, arr, capB, n)
                                     : loadBookingsCSV(path, arr, capB, n);
        if (res == FILEIO_OK) {
            for (int i = 0; i < n; i++) {
                sys.bookings.insert(arr[i]);
                int seq = parseTrailingNumber(arr[i].booking_id, "BK");
                if (seq >= sys.nextBookingSeq) sys.nextBookingSeq = seq + 1;
            }
            okTables++;
        }
        delete[] arr;
    }

    // 6. Waitlist
    snprintf(path, sizeof(path), "%s/waitlist.%s", dir, useBinary ? "bin" : "csv");
    int capW = useBinary ? getBinaryRecordCount(path, "WAIT") : countCSVRows(path);
    if (capW > 0) {
        WaitlistEntry* arr = new WaitlistEntry[capW];
        int n = 0;
        FileIOResult res = useBinary ? loadWaitlistBinary(path, arr, capW, n)
                                     : loadWaitlistCSV(path, arr, capW, n);
        if (res == FILEIO_OK) {
            for (int i = 0; i < n; i++) {
                sys.bookingMgr.loadWaitlistEntry(arr[i]);
            }
            okTables++;
        }
        delete[] arr;
    }

    return okTables > 0;
}

static bool saveAllData(FlightBookingSystem& sys, const char* dir, bool useBinary) {
    char path[256];
    bool allOk = true;

    // 1. Airports
    int nA = sys.flightMgr.getAirportTable().getSize();
    Airport* arrA = (nA > 0) ? new Airport[nA] : nullptr;
    if (nA > 0) sys.flightMgr.getAirportTable().toArray(arrA);
    snprintf(path, sizeof(path), "%s/airports.%s", dir, useBinary ? "bin" : "csv");
    FileIOResult rA = useBinary ? saveAirportsBinary(path, arrA, nA) : saveAirportsCSV(path, arrA, nA);
    delete[] arrA;
    if (rA != FILEIO_OK) allOk = false;

    // 2. Routes
    int nR = sys.routeGraph.getNumEdges();
    Route* arrR = (nR > 0) ? new Route[nR] : nullptr;
    if (nR > 0) nR = sys.routeGraph.exportRoutes(arrR, nR);
    snprintf(path, sizeof(path), "%s/routes.%s", dir, useBinary ? "bin" : "csv");
    FileIOResult rR = useBinary ? saveRoutesBinary(path, arrR, nR) : saveRoutesCSV(path, arrR, nR);
    delete[] arrR;
    if (rR != FILEIO_OK) allOk = false;

    // 3. Flights
    int nF = sys.flightMgr.getFlightTable().getSize();
    Flight* arrF = (nF > 0) ? new Flight[nF] : nullptr;
    if (nF > 0) sys.flightMgr.getFlightTable().toArray(arrF);
    snprintf(path, sizeof(path), "%s/flights.%s", dir, useBinary ? "bin" : "csv");
    FileIOResult rF = useBinary ? saveFlightsBinary(path, arrF, nF) : saveFlightsCSV(path, arrF, nF);
    delete[] arrF;
    if (rF != FILEIO_OK) allOk = false;

    // 4. Passengers
    int nP = sys.passengers.getSize();
    Passenger* arrP = (nP > 0) ? new Passenger[nP] : nullptr;
    if (nP > 0) sys.passengers.toArray(arrP);
    snprintf(path, sizeof(path), "%s/passengers.%s", dir, useBinary ? "bin" : "csv");
    FileIOResult rP = useBinary ? savePassengersBinary(path, arrP, nP) : savePassengersCSV(path, arrP, nP);
    delete[] arrP;
    if (rP != FILEIO_OK) allOk = false;

    // 5. Bookings
    int nB = sys.bookings.getSize();
    Booking* arrB = (nB > 0) ? new Booking[nB] : nullptr;
    if (nB > 0) sys.bookings.toArray(arrB);
    snprintf(path, sizeof(path), "%s/bookings.%s", dir, useBinary ? "bin" : "csv");
    FileIOResult rB = useBinary ? saveBookingsBinary(path, arrB, nB) : saveBookingsCSV(path, arrB, nB);
    delete[] arrB;
    if (rB != FILEIO_OK) allOk = false;

    // 6. Waitlist
    int nW = sys.bookingMgr.getTotalWaitlistCount();
    WaitlistEntry* arrW = (nW > 0) ? new WaitlistEntry[nW] : nullptr;
    if (nW > 0) nW = sys.bookingMgr.exportWaitlist(arrW);
    snprintf(path, sizeof(path), "%s/waitlist.%s", dir, useBinary ? "bin" : "csv");
    FileIOResult rW = useBinary ? saveWaitlistBinary(path, arrW, nW) : saveWaitlistCSV(path, arrW, nW);
    delete[] arrW;
    if (rW != FILEIO_OK) allOk = false;

    return allOk;
}

// ============================================================================
// F1: Quan ly san bay va chuyen bay
// ============================================================================

static void handleF1(FlightBookingSystem& sys) {
    while (true) {
        cout << "\n+---------------- [F1] QUAN LY SAN BAY & CHUYEN BAY ----------------+\n";
        cout << "| 1. Hien thi danh sach san bay                                     |\n";
        cout << "| 2. Them san bay moi                                               |\n";
        cout << "| 3. Hien thi danh sach chuyen bay                                  |\n";
        cout << "| 4. Them chuyen bay moi                                            |\n";
        cout << "| 5. Sua thong tin chuyen bay                                       |\n";
        cout << "| 6. Xoa chuyen bay                                                 |\n";
        cout << "| 0. Quay lai menu chinh                                            |\n";
        cout << "+-------------------------------------------------------------------+\n";

        int choice = 0;
        if (!readInt("Chon thao tac [0-6]: ", choice) || choice == 0) return;

        if (choice == 1) {
            cout << "\n";
            sys.flightMgr.displayAirports();
        } else if (choice == 2) {
            Airport a;
            if (!readLine("  Ma san bay (VD: VII): ", a.airport_id, sizeof(a.airport_id))) return;
            if (!readLine("  Ten san bay: ", a.name, sizeof(a.name))) return;
            if (!readLine("  Thanh pho: ", a.city, sizeof(a.city))) return;
            ResultCode rc = sys.flightMgr.addAirport(a);
            if (rc == RESULT_OK) {
                sys.routeGraph.addAirport(a);
                cout << "  [+] Da them san bay " << a.airport_id << " thanh cong!\n";
            } else {
                cout << "  [!] " << getResultMessage(rc) << "\n";
            }
        } else if (choice == 3) {
            cout << "\n";
            sys.flightMgr.displayFlights();
        } else if (choice == 4) {
            Flight f;
            if (!readLine("  Ma chuyen bay (VD: VN901): ", f.flight_id, sizeof(f.flight_id))) return;
            if (!readLine("  Ma tuyen bay (VD: RT001): ", f.route_id, sizeof(f.route_id))) return;
            if (!readLine("  San bay di (VD: HAN): ", f.origin, sizeof(f.origin))) return;
            if (!readLine("  San bay den (VD: SGN): ", f.destination, sizeof(f.destination))) return;
            if (!readLine("  Gio khoi hanh (YYYY-MM-DD HH:MM): ", f.departure_time, sizeof(f.departure_time))) return;
            if (!readDouble("  Gia ve (VND): ", f.price)) return;
            if (!readInt("  Tong so ghe: ", f.total_seats)) return;
            if (!readInt("  So ghe con trong: ", f.available_seats)) return;
            ResultCode rc = sys.flightMgr.addFlight(f);
            if (rc == RESULT_OK) {
                cout << "  [+] Da them chuyen bay " << f.flight_id << " thanh cong!\n";
            } else {
                cout << "  [!] " << getResultMessage(rc) << "\n";
            }
        } else if (choice == 5) {
            char fid[12];
            if (!readLine("  Nhap ma chuyen bay can sua: ", fid, sizeof(fid))) return;
            Flight* existing = sys.flightMgr.findFlight(fid);
            if (existing == nullptr) {
                cout << "  [!] Khong tim thay chuyen bay " << fid << ".\n";
                continue;
            }
            Flight edited = *existing;
            cout << "  Thong tin hien tai: " << edited.origin << " -> " << edited.destination
                 << " | Gio: " << edited.departure_time << " | Gia: " << (long long)edited.price
                 << " | Ghe trong: " << edited.available_seats << "/" << edited.total_seats << "\n";
            char buf[64];
            if (!readLine("  Gio khoi hanh moi (Enter de giu nguyen): ", buf, sizeof(buf))) return;
            if (buf[0] != '\0') copySafe(edited.departure_time, buf, sizeof(edited.departure_time));
            double newPrice = edited.price;
            if (!readDouble("  Gia ve moi (VND): ", newPrice)) return;
            edited.price = newPrice;
            ResultCode rc = sys.flightMgr.updateFlight(edited);
            cout << "  -> " << getResultMessage(rc) << "\n";
        } else if (choice == 6) {
            char fid[12];
            if (!readLine("  Nhap ma chuyen bay can xoa: ", fid, sizeof(fid))) return;
            ResultCode rc = sys.flightMgr.removeFlight(fid);
            cout << "  -> " << getResultMessage(rc) << "\n";
        } else {
            cout << "  [!] Lua chon khong hop le.\n";
        }
    }
}

// ============================================================================
// F2: Dat ve va Huy ve (ket hop F4 & F7)
// ============================================================================

static void handleBookTicket(FlightBookingSystem& sys) {
    cout << "\n--- DAT VE MOI (F2) ---\n";
    char fid[12];
    if (!readLine("  Ma chuyen bay (VD: VN101 hoac VJ201): ", fid, sizeof(fid))) return;
    Flight* flight = sys.flightMgr.findFlight(fid);
    if (flight == nullptr) {
        cout << "  [!] Khong tim thay chuyen bay " << fid << ".\n";
        return;
    }
    cout << "  Chuyen bay: " << flight->flight_id << " (" << flight->origin << " -> "
         << flight->destination << ") | Gio: " << flight->departure_time
         << " | Gia: " << (long long)flight->price << " VND"
         << " | Con trong: " << flight->available_seats << "/" << flight->total_seats << "\n";

    char paxId[12];
    if (!readLine("  Ma hanh khach (VD: PAX001, hoac Enter de tao moi): ", paxId, sizeof(paxId))) return;
    if (paxId[0] == '\0') {
        Passenger p;
        generateNextPassengerId(sys, p.passenger_id, sizeof(p.passenger_id));
        if (!readLine("  Ho va ten: ", p.full_name, sizeof(p.full_name))) return;
        if (!readLine("  So dien thoai: ", p.phone, sizeof(p.phone))) return;
        if (!readLine("  CCCD / Passport: ", p.id_card, sizeof(p.id_card))) return;
        if (!p.isValid() || !sys.passengers.insert(p)) {
            cout << "  [!] Khong the tao hanh khach moi.\n";
            return;
        }
        copySafe(paxId, p.passenger_id, sizeof(paxId));
        cout << "  [+] Da tao hanh khach moi: " << paxId << " (" << p.full_name << ")\n";
    } else if (sys.passengers.find(paxId) == nullptr) {
        cout << "  [!] Ma hanh khach " << paxId << " chua co trong he thong.\n";
        return;
    }

    char seat[8];
    if (!readLine("  Chon so ghe (VD: 05A): ", seat, sizeof(seat))) return;

    Booking newBk;
    generateNextBookingId(sys, newBk.booking_id, sizeof(newBk.booking_id));
    copySafe(newBk.passenger_id, paxId, sizeof(newBk.passenger_id));
    copySafe(newBk.flight_id, fid, sizeof(newBk.flight_id));
    copySafe(newBk.seat, seat, sizeof(newBk.seat));
    copySafe(newBk.status, "BOOKED", sizeof(newBk.status));
    getCurrentTimeString(newBk.booking_time, sizeof(newBk.booking_time));

    int bkCount = sys.bookings.getSize();
    Booking* existingArr = (bkCount > 0) ? new Booking[bkCount] : nullptr;
    if (bkCount > 0) sys.bookings.toArray(existingArr);

    WaitlistEntry waitEntry;
    bool autoWait = (flight->available_seats == 0);
    BookingResult res = sys.bookingMgr.bookTicket(*flight, newBk, existingArr, bkCount,
                                                  autoWait, &waitEntry);
    delete[] existingArr;

    if (res == BOOKING_OK) {
        sys.bookings.insert(newBk);
        cout << "  [+] DAT VE THANH CONG!\n";
        cout << "      Ma dat cho : " << newBk.booking_id << "\n";
        cout << "      Chuyen bay : " << newBk.flight_id << " | Ghe: " << newBk.seat
             << " | Ghe con lai: " << flight->available_seats << "\n";
    } else if (res == BOOKING_ADDED_TO_WAITLIST) {
        cout << "  [*] Chuyen bay " << fid << " da het ghe!\n";
        cout << "      Da tu dong them hanh khach " << waitEntry.passenger_id
             << " vao danh sach cho tai vi tri #" << waitEntry.position << ".\n";
    } else {
        cout << "  [!] " << getBookingResultMessage(res) << "\n";
    }
}

static void handleCancelBooking(FlightBookingSystem& sys) {
    cout << "\n--- HUY VE & TU DONG CAP GHE (F2 / F4 / F7) ---\n";
    char bid[12];
    if (!readLine("  Nhap ma dat cho can huy (VD: BK001 hoac BK003): ", bid, sizeof(bid))) return;

    Booking* bk = sys.bookings.find(bid);
    if (bk == nullptr) {
        cout << "  [!] Khong tim thay ma dat cho " << bid << ".\n";
        return;
    }
    Flight* flight = sys.flightMgr.findFlight(bk->flight_id);
    if (flight == nullptr) {
        cout << "  [!] Khong tim thay chuyen bay " << bk->flight_id << " cua ve nay.\n";
        return;
    }

    char nextBkId[12];
    generateNextBookingId(sys, nextBkId, sizeof(nextBkId));
    char nowTime[20];
    getCurrentTimeString(nowTime, sizeof(nowTime));

    Booking reassignedBk;
    bool wasReassigned = false;
    BookingResult res = sys.bookingMgr.cancelBookingAndReassign(
        *flight, *bk, nextBkId, nowTime, &reassignedBk, &wasReassigned);

    if (res != BOOKING_OK) {
        cout << "  [!] " << getBookingResultMessage(res) << "\n";
        return;
    }

    cout << "  [+] Da huy ve " << bk->booking_id << " (Chuyen " << bk->flight_id
         << ", ghe " << bk->seat << ").\n";
    if (wasReassigned) {
        sys.bookings.insert(reassignedBk);
        cout << "  [*] TU DONG CAP GHE tu danh sach cho:\n";
        cout << "      Ma ve moi  : " << reassignedBk.booking_id << "\n";
        cout << "      Hanh khach : " << reassignedBk.passenger_id << "\n";
        cout << "      Ghe duoc cap: " << reassignedBk.seat << "\n";
        cout << "      (Luu y: khong the Undo ve " << bk->booking_id << " vi ghe da cap cho khach cho)\n";
    } else {
        cout << "  [+] Da hoan lai 1 ghe trong cho chuyen " << flight->flight_id
             << " (hien con " << flight->available_seats << "/" << flight->total_seats << " ghe).\n";
        cout << "  [*] Ban co the chon muc [7] de Hoan tac (Undo) thao tac huy nay.\n";
    }
}

static void handleF2(FlightBookingSystem& sys) {
    cout << "\n+------------------- [F2] DAT VE & HUY VE --------------------------+\n";
    cout << "| 1. Dat ve moi (tu dong vao danh sach cho neu het ghe)             |\n";
    cout << "| 2. Huy ve (tu dong cap ghe cho khach cho neu co)                  |\n";
    cout << "| 0. Quay lai menu chinh                                            |\n";
    cout << "+-------------------------------------------------------------------+\n";
    int choice = 0;
    if (!readInt("Chon thao tac [0-2]: ", choice) || choice == 0) return;
    if (choice == 1) handleBookTicket(sys);
    else if (choice == 2) handleCancelBooking(sys);
    else cout << "  [!] Lua chon khong hop le.\n";
}

// ============================================================================
// F3: Tra cuu ve theo ma dat cho (Hash Table O(1))
// ============================================================================

static void handleF3(FlightBookingSystem& sys) {
    cout << "\n--- [F3] TRA CUU VE THEO MA DAT CHO (HASH TABLE) ---\n";
    char bid[12];
    if (!readLine("  Nhap ma dat cho (VD: BK001, BK003, BK006): ", bid, sizeof(bid))) return;
    cout << "\n";
    if (lookupBooking(sys.bookings, &sys.flightMgr.getFlightTable(), bid)) {
        const Booking* bk = sys.bookings.find(bid);
        if (bk != nullptr) {
            const Passenger* pax = sys.passengers.find(bk->passenger_id);
            if (pax != nullptr) {
                cout << "Ten khach    : " << pax->full_name
                     << " | SDT: " << pax->phone << " | CCCD: " << pax->id_card << "\n";
            }
        }
    }
}

// ============================================================================
// F4: Quan ly danh sach cho (Queue FIFO)
// ============================================================================

static void handleF4(FlightBookingSystem& sys) {
    cout << "\n+--------------- [F4] DANH SACH CHO (QUEUE FIFO) -------------------+\n";
    cout << "| 1. Xem toan bo danh sach cho                                      |\n";
    cout << "| 2. Xem danh sach cho theo ma chuyen bay                           |\n";
    cout << "| 3. Dang ky vao danh sach cho                                      |\n";
    cout << "| 0. Quay lai menu chinh                                            |\n";
    cout << "+-------------------------------------------------------------------+\n";
    int choice = 0;
    if (!readInt("Chon thao tac [0-3]: ", choice) || choice == 0) return;

    if (choice == 1) {
        cout << "\n";
        sys.bookingMgr.displayWaitlist();
    } else if (choice == 2) {
        char fid[12];
        if (!readLine("  Nhap ma chuyen bay (VD: VJ201, VN401): ", fid, sizeof(fid))) return;
        cout << "\n";
        sys.bookingMgr.displayWaitlist(fid);
    } else if (choice == 3) {
        char fid[12], paxId[12], nowTime[20];
        if (!readLine("  Ma chuyen bay: ", fid, sizeof(fid))) return;
        if (sys.flightMgr.findFlight(fid) == nullptr) {
            cout << "  [!] Chuyen bay " << fid << " khong ton tai.\n";
            return;
        }
        if (!readLine("  Ma hanh khach (VD: PAX002): ", paxId, sizeof(paxId))) return;
        if (sys.passengers.find(paxId) == nullptr) {
            cout << "  [!] Hanh khach " << paxId << " khong ton tai.\n";
            return;
        }
        getCurrentTimeString(nowTime, sizeof(nowTime));
        WaitlistEntry outEntry;
        BookingResult res = sys.bookingMgr.addToWaitingList(fid, paxId, nowTime, &outEntry);
        if (res == BOOKING_OK) {
            cout << "  [+] Da xep " << paxId << " vao danh sach cho chuyen " << fid
                 << " tai vi tri #" << outEntry.position << ".\n";
        } else {
            cout << "  [!] " << getBookingResultMessage(res) << "\n";
        }
    }
}

// ============================================================================
// F5: Sap xep & hien thi chuyen bay (Merge Sort on dinh)
// ============================================================================

static void handleF5(FlightBookingSystem& sys) {
    cout << "\n+------------- [F5] SAP XEP CHUYEN BAY (MERGE SORT) ----------------+\n";
    cout << "| 1. Gia ve tang dan                                                |\n";
    cout << "| 2. Gia ve giam dan                                                |\n";
    cout << "| 3. Gio khoi hanh tang dan                                         |\n";
    cout << "| 4. Gio khoi hanh giam dan                                         |\n";
    cout << "| 5. Da tieu chi: Gia tang dan -> Gio khoi hanh tang dan            |\n";
    cout << "| 0. Quay lai menu chinh                                            |\n";
    cout << "+-------------------------------------------------------------------+\n";
    int choice = 0;
    if (!readInt("Chon tieu chi [0-5]: ", choice) || choice == 0) return;

    cout << "\n";
    if (choice == 1) {
        SortCriterion c[1] = {{SORT_BY_PRICE, true}};
        sys.flightMgr.displaySortedFlights(c, 1);
    } else if (choice == 2) {
        SortCriterion c[1] = {{SORT_BY_PRICE, false}};
        sys.flightMgr.displaySortedFlights(c, 1);
    } else if (choice == 3) {
        SortCriterion c[1] = {{SORT_BY_DEPARTURE_TIME, true}};
        sys.flightMgr.displaySortedFlights(c, 1);
    } else if (choice == 4) {
        SortCriterion c[1] = {{SORT_BY_DEPARTURE_TIME, false}};
        sys.flightMgr.displaySortedFlights(c, 1);
    } else if (choice == 5) {
        SortCriterion c[2] = {{SORT_BY_PRICE, true}, {SORT_BY_DEPARTURE_TIME, true}};
        sys.flightMgr.displaySortedFlights(c, 2);
    } else {
        cout << "  [!] Lua chon khong hop le.\n";
    }
}

// ============================================================================
// F6: Tim hanh trinh re nhat (Graph Danh sach ke + Min-Heap + Dijkstra)
// ============================================================================

static void handleF6(FlightBookingSystem& sys) {
    cout << "\n+--------- [F6] TIM HANH TRINH RE NHAT (DIJKSTRA + HEAP) -----------+\n";
    cout << "| 1. Tim hanh trinh re nhat giua 2 san bay                          |\n";
    cout << "| 2. Hien thi toan bo mang luoi tuyen bay (Danh sach ke)            |\n";
    cout << "| 3. Them tuyen bay truc tiep moi vao do thi                        |\n";
    cout << "| 0. Quay lai menu chinh                                            |\n";
    cout << "+-------------------------------------------------------------------+\n";
    int choice = 0;
    if (!readInt("Chon thao tac [0-3]: ", choice) || choice == 0) return;

    if (choice == 1) {
        char fromId[8], toId[8];
        if (!readLine("  San bay di  (VD: HPH, HAN): ", fromId, sizeof(fromId))) return;
        if (!readLine("  San bay den (VD: PQC, SGN): ", toId, sizeof(toId))) return;
        cout << "\n";
        PathResult res = Dijkstra::findCheapestPath(sys.routeGraph, fromId, toId);
        Dijkstra::printPathResult(sys.routeGraph, res, fromId, toId);
    } else if (choice == 2) {
        cout << "\n";
        sys.routeGraph.displayGraph();
    } else if (choice == 3) {
        Route r;
        if (!readLine("  Ma tuyen bay (VD: RT016): ", r.route_id, sizeof(r.route_id))) return;
        if (!readLine("  San bay di : ", r.origin, sizeof(r.origin))) return;
        if (!readLine("  San bay den: ", r.destination, sizeof(r.destination))) return;
        if (!readDouble("  Gia ve co ban (VND >= 0): ", r.base_price)) return;
        if (!readInt("  Khoang cach (km): ", r.distance_km)) return;
        if (sys.routeGraph.addRouteFromModel(r)) {
            cout << "  [+] Da them tuyen bay " << r.origin << " -> " << r.destination << " vao do thi!\n";
        } else {
            cout << "  [!] Khong the them tuyen bay (kiem tra san bay ton tai va gia >= 0).\n";
        }
    }
}

// ============================================================================
// F7: Hoan tac huy ve gan nhat (Stack LIFO)
// ============================================================================

static void handleF7(FlightBookingSystem& sys) {
    cout << "\n--- [F7] HOAN TAC HUY VE GAN NHAT (STACK LIFO) ---\n";
    UndoRecord rec;
    if (!sys.bookingMgr.peekLastUndo(rec)) {
        cout << "  [!] Chua co thao tac huy ve nao trong Stack de hoan tac.\n";
        return;
    }

    cout << "  Thao tac huy gan nhat tren dinh Stack:\n";
    cout << "    Ma dat cho : " << rec.cancelledBooking.booking_id
         << " | Chuyen: " << rec.cancelledBooking.flight_id
         << " | Ghe: " << rec.cancelledBooking.seat
         << " | Da cap cho khach cho: " << (rec.seatReassigned ? "CO" : "KHONG") << "\n";

    Booking* targetBk = sys.bookings.find(rec.cancelledBooking.booking_id);
    Flight* flight = sys.flightMgr.findFlight(rec.cancelledBooking.flight_id);
    if (targetBk == nullptr || flight == nullptr) {
        cout << "  [!] Khong tim thay du lieu ve hoac chuyen bay tuong ung.\n";
        return;
    }

    BookingResult res = sys.bookingMgr.undoLastCancellation(*flight, *targetBk);
    if (res == BOOKING_OK) {
        cout << "  [+] HOAN TAC THANH CONG! Da khoi phuc ve " << targetBk->booking_id
             << " ve trang thai BOOKED (ghe con lai: " << flight->available_seats << ").\n";
    } else {
        cout << "  [!] " << getBookingResultMessage(res) << "\n";
    }
}

// ============================================================================
// F8: Luu / Nap du lieu (CSV & Binary)
// ============================================================================

static void handleF8(FlightBookingSystem& sys) {
    cout << "\n+------------ [F8] LUU / NAP DU LIEU (CSV & BINARY) ----------------+\n";
    cout << "| 1. Luu toan bo 6 bang ra CSV   (thu muc data/*.csv)               |\n";
    cout << "| 2. Luu toan bo 6 bang ra Binary (thu muc data/*.bin)              |\n";
    cout << "| 3. Nap lai toan bo 6 bang tu CSV   (data/*.csv)                   |\n";
    cout << "| 4. Nap lai toan bo 6 bang tu Binary (data/*.bin)                  |\n";
    cout << "| 0. Quay lai menu chinh                                            |\n";
    cout << "+-------------------------------------------------------------------+\n";
    int choice = 0;
    if (!readInt("Chon thao tac [0-4]: ", choice) || choice == 0) return;

    if (choice == 1) {
        cout << (saveAllData(sys, "data", false)
                 ? "  [+] Da luu thanh cong 6 file CSV trong thu muc data/.\n"
                 : "  [!] Co loi khi luu mot so file CSV.\n");
    } else if (choice == 2) {
        cout << (saveAllData(sys, "data", true)
                 ? "  [+] Da luu thanh cong 6 file Binary (.bin) trong thu muc data/.\n"
                 : "  [!] Co loi khi luu mot so file Binary.\n");
    } else if (choice == 3) {
        cout << (loadAllData(sys, "data", false)
                 ? "  [+] Da nap lai du lieu tu data/*.csv thanh cong!\n"
                 : "  [!] Khong the nap du lieu tu data/*.csv.\n");
    } else if (choice == 4) {
        cout << (loadAllData(sys, "data", true)
                 ? "  [+] Da nap lai du lieu tu data/*.bin thanh cong!\n"
                 : "  [!] Khong tim thay file data/*.bin (hay luu Binary truoc).\n");
    }
}

// ============================================================================
// Hien thi banner trang thai & Menu chinh
// ============================================================================

static void printMainMenu(FlightBookingSystem& sys) {
    cout << "\n+===================================================================+\n";
    cout << "|           HE THONG DAT VE MAY BAY (C++ - DSA PROJECT)             |\n";
    cout << "+===================================================================+\n";
    cout << "| San bay:" << setw(3) << sys.flightMgr.getAirportTable().getSize()
         << " | Tuyen:" << setw(3) << sys.routeGraph.getNumEdges()
         << " | Chuyen bay:" << setw(3) << sys.flightMgr.getFlightTable().getSize()
         << " | Ve:" << setw(3) << sys.bookings.getSize()
         << " | Cho:" << setw(3) << sys.bookingMgr.getTotalWaitlistCount() << "       |\n";
    cout << "+-------------------------------------------------------------------+\n";
    cout << "| 1. [F1] Quan ly san bay & chuyen bay (Hash Table)                 |\n";
    cout << "| 2. [F2] Dat ve & Huy ve (Tu dong cap ghe cho khach cho)           |\n";
    cout << "| 3. [F3] Tra cuu ve theo ma dat cho (Hash Table O(1))              |\n";
    cout << "| 4. [F4] Quan ly danh sach cho (Queue FIFO)                        |\n";
    cout << "| 5. [F5] Sap xep & hien thi chuyen bay (Merge Sort on dinh)        |\n";
    cout << "| 6. [F6] Tim hanh trinh re nhat (Graph + Min-Heap + Dijkstra)      |\n";
    cout << "| 7. [F7] Hoan tac huy ve gan nhat (Stack LIFO - Undo)              |\n";
    cout << "| 8. [F8] Luu / Nap du lieu (Text/CSV & Binary)                     |\n";
    cout << "| 0. Thoat chuong trinh                                             |\n";
    cout << "+===================================================================+\n";
}

int main() {
    FlightBookingSystem sys;

    cout << "Dang khoi dong He thong Dat ve May bay...\n";
    if (loadAllData(sys, "data", false)) {
        cout << "[OK] Da nap du lieu mau tu thu muc data/ ("
             << sys.flightMgr.getAirportTable().getSize() << " san bay, "
             << sys.routeGraph.getNumEdges() << " tuyen, "
             << sys.flightMgr.getFlightTable().getSize() << " chuyen bay, "
             << sys.passengers.getSize() << " hanh khach, "
             << sys.bookings.getSize() << " ve, "
             << sys.bookingMgr.getTotalWaitlistCount() << " cho).\n";
    } else {
        cout << "[!] Khong tim thay file du lieu trong data/. Khoi tao he thong rong.\n";
    }

    while (true) {
        printMainMenu(sys);
        int choice = 0;
        if (!readInt("Chon chuc nang [0-8]: ", choice)) {
            cout << "\nKet thuc phien lam viec.\n";
            break;
        }

        switch (choice) {
            case 1: handleF1(sys); break;
            case 2: handleF2(sys); break;
            case 3: handleF3(sys); break;
            case 4: handleF4(sys); break;
            case 5: handleF5(sys); break;
            case 6: handleF6(sys); break;
            case 7: handleF7(sys); break;
            case 8: handleF8(sys); break;
            case 0: {
                char ans[8];
                if (readLine("Ban co muon luu du lieu ra data/*.csv truoc khi thoat? (y/n): ",
                             ans, sizeof(ans))) {
                    if (ans[0] == 'y' || ans[0] == 'Y') {
                        if (saveAllData(sys, "data", false)) {
                            cout << "[OK] Da luu toan bo du lieu ra data/*.csv!\n";
                        } else {
                            cout << "[!] Co loi khi luu file.\n";
                        }
                    }
                }
                cout << "Tam biet!\n";
                return 0;
            }
            default:
                cout << "  [!] Lua chon khong hop le, vui long chon tu 0 den 8.\n";
                break;
        }
    }

    return 0;
}
