#include <iostream>
#include <fstream>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <chrono>
#include "FileIO.h"

// ============================================================================
// Benchmark.cpp - Kiem thu & Do hieu nang File I/O: Text/CSV vs Binary (Muc 3.4.2)
// Su dung std::chrono::high_resolution_clock de do thoi gian chinh xac cao.
// Bien dich (chay tu thu muc goc hoac tu folder fileio_giang):
//   g++ -std=c++11 -O2 -Wall -Wextra fileio_giang/Benchmark.cpp fileio_giang/FileIO.cpp -o benchmark_io
// ============================================================================

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool ok, const char* name) {
    ok ? passed++ : failed++;
    cout << (ok ? "[OK]   " : "[FAIL] ") << name << "\n";
}

// Bo sinh so gia ngau nhien LCG (khong dung STL)
static unsigned long rngSeed = 20261209UL;
static unsigned long nextRand() {
    rngSeed = rngSeed * 1103515245UL + 12345UL;
    return (rngSeed >> 16) & 0x7fffUL;
}

static void makeCode(char* out, const char* prefix, int num) {
    int len = (int)strlen(prefix);
    strcpy(out, prefix);
    char digits[16];
    int d = 0;
    if (num == 0) digits[d++] = '0';
    while (num > 0) {
        digits[d++] = (char)('0' + (num % 10));
        num /= 10;
    }
    for (int i = 0; i < d; i++) out[len + i] = digits[d - 1 - i];
    out[len + d] = '\0';
}

static void makeTime(char* out, int day, int minute) {
    int hh = minute / 60;
    int mm = minute % 60;
    strcpy(out, "2026-11-00 00:00");
    out[8]  = (char)('0' + day / 10);  out[9]  = (char)('0' + day % 10);
    out[11] = (char)('0' + hh / 10);   out[12] = (char)('0' + hh % 10);
    out[14] = (char)('0' + mm / 10);   out[15] = (char)('0' + mm % 10);
}

static void buildPath(char* out, const char* baseDir, const char* file) {
    strcpy(out, baseDir);
    strcat(out, file);
}

static bool flightEquals(const Flight& a, const Flight& b) {
    return strcmp(a.flight_id, b.flight_id) == 0 &&
           strcmp(a.route_id, b.route_id) == 0 &&
           strcmp(a.origin, b.origin) == 0 &&
           strcmp(a.destination, b.destination) == 0 &&
           strcmp(a.departure_time, b.departure_time) == 0 &&
           fabs(a.price - b.price) < 1e-6 &&
           a.total_seats == b.total_seats &&
           a.available_seats == b.available_seats;
}

static bool bookingEquals(const Booking& a, const Booking& b) {
    return strcmp(a.booking_id, b.booking_id) == 0 &&
           strcmp(a.passenger_id, b.passenger_id) == 0 &&
           strcmp(a.flight_id, b.flight_id) == 0 &&
           strcmp(a.seat, b.seat) == 0 &&
           strcmp(a.status, b.status) == 0 &&
           strcmp(a.booking_time, b.booking_time) == 0;
}

typedef std::chrono::high_resolution_clock HighResClock;
typedef std::chrono::time_point<HighResClock> TimePoint;

static double elapsedMs(const TimePoint& startTick, const TimePoint& endTick) {
    return std::chrono::duration<double, std::milli>(endTick - startTick).count();
}

static void printPadded(const char* s, int width) {
    cout << s;
    for (int i = (int)strlen(s); i < width; i++) cout << ' ';
}

static void formatFixed2(double val, char* buf) {
    int pos = 0;
    if (val < 0.0) {
        buf[pos++] = '-';
        val = -val;
    }
    long long scaled = (long long)floor(val * 100.0 + 0.5);
    long long intPart = scaled / 100;
    int fracPart = (int)(scaled % 100);

    char tmp[32];
    int len = 0;
    if (intPart == 0) tmp[len++] = '0';
    while (intPart > 0) {
        tmp[len++] = (char)('0' + (intPart % 10));
        intPart /= 10;
    }
    while (len > 0) buf[pos++] = tmp[--len];
    buf[pos++] = '.';
    buf[pos++] = (char)('0' + fracPart / 10);
    buf[pos++] = (char)('0' + fracPart % 10);
    buf[pos] = '\0';
}

static void printIntPadded(long long v, int width) {
    char buf[32];
    int pos = 0;
    if (v < 0) { buf[pos++] = '-'; v = -v; }
    char tmp[32];
    int len = 0;
    if (v == 0) tmp[len++] = '0';
    while (v > 0) { tmp[len++] = (char)('0' + (v % 10)); v /= 10; }
    while (len > 0) buf[pos++] = tmp[--len];
    buf[pos] = '\0';
    printPadded(buf, width);
}

static void printDoublePadded(double v, int width) {
    char buf[32];
    formatFixed2(v, buf);
    printPadded(buf, width);
}

// ============================================================================
// Phan 1: Kiem thu doc/ghi 6 bang du lieu mau trong data/
// ============================================================================
static void runUnitTests(const char* dataDir) {
    cout << "--- 1. Kiem thu doc/ghi 6 file CSV mau & Binary round-trip ---\n";
    char path[256];

    // 1. Airports
    Airport airports[32], airportsCsv[32], airportsBin[32];
    int nAir = 0, nAirCsv = 0, nAirBin = 0;
    buildPath(path, dataDir, "airports.csv");
    check(countCSVRows(path) == 8, "countCSVRows(airports.csv) == 8");
    check(loadAirportsCSV(path, airports, 32, nAir) == FILEIO_OK && nAir == 8,
          "loadAirportsCSV doc du 8 san bay");
    check(saveAirportsCSV("_tmp_airports.csv", airports, nAir) == FILEIO_OK &&
          loadAirportsCSV("_tmp_airports.csv", airportsCsv, 32, nAirCsv) == FILEIO_OK &&
          nAirCsv == nAir && strcmp(airports[0].airport_id, airportsCsv[0].airport_id) == 0,
          "Airports CSV round-trip khop du lieu");
    check(saveAirportsBinary("_tmp_airports.bin", airports, nAir) == FILEIO_OK &&
          getBinaryRecordCount("_tmp_airports.bin", "AIRP") == nAir &&
          loadAirportsBinary("_tmp_airports.bin", airportsBin, 32, nAirBin) == FILEIO_OK &&
          nAirBin == nAir && strcmp(airports[7].city, airportsBin[7].city) == 0,
          "Airports Binary round-trip khop du lieu");

    // 2. Routes
    Route routes[32], routesCsv[32], routesBin[32];
    int nRt = 0, nRtCsv = 0, nRtBin = 0;
    buildPath(path, dataDir, "routes.csv");
    check(loadRoutesCSV(path, routes, 32, nRt) == FILEIO_OK && nRt == 15,
          "loadRoutesCSV doc du 15 tuyen bay");
    check(saveRoutesCSV("_tmp_routes.csv", routes, nRt) == FILEIO_OK &&
          loadRoutesCSV("_tmp_routes.csv", routesCsv, 32, nRtCsv) == FILEIO_OK &&
          nRtCsv == nRt && fabs(routes[0].base_price - routesCsv[0].base_price) < 1e-6,
          "Routes CSV round-trip khop du lieu");
    check(saveRoutesBinary("_tmp_routes.bin", routes, nRt) == FILEIO_OK &&
          loadRoutesBinary("_tmp_routes.bin", routesBin, 32, nRtBin) == FILEIO_OK &&
          nRtBin == nRt && routes[14].distance_km == routesBin[14].distance_km,
          "Routes Binary round-trip khop du lieu");

    // 3. Flights
    Flight flights[32], flightsCsv[32], flightsBin[32];
    int nFl = 0, nFlCsv = 0, nFlBin = 0;
    buildPath(path, dataDir, "flights.csv");
    check(loadFlightsCSV(path, flights, 32, nFl) == FILEIO_OK && nFl == 11,
          "loadFlightsCSV doc du 11 chuyen bay");
    check(saveFlightsCSV("_tmp_flights.csv", flights, nFl) == FILEIO_OK &&
          loadFlightsCSV("_tmp_flights.csv", flightsCsv, 32, nFlCsv) == FILEIO_OK &&
          nFlCsv == nFl && flightEquals(flights[0], flightsCsv[0]) &&
          flightEquals(flights[10], flightsCsv[10]),
          "Flights CSV round-trip khop du lieu");
    check(saveFlightsBinary("_tmp_flights.bin", flights, nFl) == FILEIO_OK &&
          loadFlightsBinary("_tmp_flights.bin", flightsBin, 32, nFlBin) == FILEIO_OK &&
          nFlBin == nFl && flightEquals(flights[5], flightsBin[5]),
          "Flights Binary round-trip khop du lieu");

    // 4. Passengers
    Passenger pax[32], paxCsv[32], paxBin[32];
    int nPax = 0, nPaxCsv = 0, nPaxBin = 0;
    buildPath(path, dataDir, "passengers.csv");
    check(loadPassengersCSV(path, pax, 32, nPax) == FILEIO_OK && nPax == 8,
          "loadPassengersCSV doc du 8 hanh khach");
    check(savePassengersCSV("_tmp_passengers.csv", pax, nPax) == FILEIO_OK &&
          loadPassengersCSV("_tmp_passengers.csv", paxCsv, 32, nPaxCsv) == FILEIO_OK &&
          nPaxCsv == nPax && strcmp(pax[3].id_card, paxCsv[3].id_card) == 0,
          "Passengers CSV round-trip khop du lieu");
    check(savePassengersBinary("_tmp_passengers.bin", pax, nPax) == FILEIO_OK &&
          loadPassengersBinary("_tmp_passengers.bin", paxBin, 32, nPaxBin) == FILEIO_OK &&
          nPaxBin == nPax && strcmp(pax[7].full_name, paxBin[7].full_name) == 0,
          "Passengers Binary round-trip khop du lieu");

    // 5. Bookings
    Booking bookings[32], bookingsCsv[32], bookingsBin[32];
    int nBk = 0, nBkCsv = 0, nBkBin = 0;
    buildPath(path, dataDir, "bookings.csv");
    check(loadBookingsCSV(path, bookings, 32, nBk) == FILEIO_OK && nBk == 6,
          "loadBookingsCSV doc du 6 ve dat");
    check(saveBookingsCSV("_tmp_bookings.csv", bookings, nBk) == FILEIO_OK &&
          loadBookingsCSV("_tmp_bookings.csv", bookingsCsv, 32, nBkCsv) == FILEIO_OK &&
          nBkCsv == nBk && bookingEquals(bookings[5], bookingsCsv[5]),
          "Bookings CSV round-trip khop du lieu");
    check(saveBookingsBinary("_tmp_bookings.bin", bookings, nBk) == FILEIO_OK &&
          loadBookingsBinary("_tmp_bookings.bin", bookingsBin, 32, nBkBin) == FILEIO_OK &&
          nBkBin == nBk && bookingEquals(bookings[0], bookingsBin[0]),
          "Bookings Binary round-trip khop du lieu");

    // 6. Waitlist
    WaitlistEntry waits[32], waitsCsv[32], waitsBin[32];
    int nWl = 0, nWlCsv = 0, nWlBin = 0;
    buildPath(path, dataDir, "waitlist.csv");
    check(loadWaitlistCSV(path, waits, 32, nWl) == FILEIO_OK && nWl == 5,
          "loadWaitlistCSV doc du 5 ban ghi danh sach cho");
    check(saveWaitlistCSV("_tmp_waitlist.csv", waits, nWl) == FILEIO_OK &&
          loadWaitlistCSV("_tmp_waitlist.csv", waitsCsv, 32, nWlCsv) == FILEIO_OK &&
          nWlCsv == nWl && waits[4].position == waitsCsv[4].position,
          "Waitlist CSV round-trip khop du lieu");
    check(saveWaitlistBinary("_tmp_waitlist.bin", waits, nWl) == FILEIO_OK &&
          loadWaitlistBinary("_tmp_waitlist.bin", waitsBin, 32, nWlBin) == FILEIO_OK &&
          nWlBin == nWl && strcmp(waits[2].passenger_id, waitsBin[2].passenger_id) == 0,
          "Waitlist Binary round-trip khop du lieu");

    // 7. Kiem tra xu ly loi va du lieu ban (Edge cases)
    int dummyCount = 0;
    check(loadFlightsCSV(nullptr, flights, 32, dummyCount) == FILEIO_INVALID_ARGUMENT,
          "Truyen con tro nullptr -> FILEIO_INVALID_ARGUMENT");
    check(loadFlightsCSV("_khong_ton_tai_.csv", flights, 32, dummyCount) == FILEIO_CANNOT_OPEN,
          "Doc file khong ton tai -> FILEIO_CANNOT_OPEN");
    check(loadFlightsBinary("_tmp_airports.bin", flights, 32, dummyCount) == FILEIO_INVALID_FORMAT,
          "Doc file Binary sai magic -> FILEIO_INVALID_FORMAT");
    check(loadFlightsBinary("_tmp_flights.bin", flights, 3, dummyCount) == FILEIO_BUFFER_TOO_SMALL
          && dummyCount == 3,
          "Mang chua nho hon so ban ghi -> FILEIO_BUFFER_TOO_SMALL");

    // 7b. File CSV co dong trong, thieu cot, gia am, so ghe khong hop le -> bo qua an toan
    {
        std::ofstream badCsv("_tmp_bad_flights.csv", std::ios::trunc);
        badCsv << "flight_id,route_id,origin,destination,departure_time,price,total_seats,available_seats\n";
        badCsv << "\n";
        badCsv << "BAD1,RT001,HAN\n";                                                      // thieu cot
        badCsv << "BAD2,RT001,HAN,SGN,2026-11-20 08:00,-500000,180,100\n";                 // gia am
        badCsv << "BAD3,RT001,HAN,SGN,2026-11-20 08:00,1500000,100,120\n";                 // avail > total
        badCsv << "BAD4,RT001,HAN,SGN,2026-11-20 08:00,abc,180,100\n";                     // sai kieu so
        badCsv << "VN999,RT001,HAN,SGN,2026-11-20 08:00,1200000,180,90\n";                 // dong hop le
        badCsv.close();

        Flight parsed[8];
        int parsedCount = 0;
        check(loadFlightsCSV("_tmp_bad_flights.csv", parsed, 8, parsedCount) == FILEIO_OK
              && parsedCount == 1 && strcmp(parsed[0].flight_id, "VN999") == 0,
              "CSV co dong loi/ban: bo qua dong sai, nap dung ban ghi hop le");
        remove("_tmp_bad_flights.csv");
    }

    // 7c. File Binary bi cat cut giua chung -> FILEIO_INVALID_FORMAT / FILEIO_IO_ERROR
    {
        std::ofstream truncBin("_tmp_trunc.bin", std::ios::binary | std::ios::trunc);
        const char badBytes[6] = {'F', 'L', 'G', 'T', 1, 2};
        truncBin.write(badBytes, 6);
        truncBin.close();
        check(loadFlightsBinary("_tmp_trunc.bin", flights, 32, dummyCount) == FILEIO_INVALID_FORMAT,
              "Doc file Binary bi cat cut header -> FILEIO_INVALID_FORMAT");
        remove("_tmp_trunc.bin");
    }

    // Don sach file tam
    remove("_tmp_airports.csv");    remove("_tmp_airports.bin");
    remove("_tmp_routes.csv");      remove("_tmp_routes.bin");
    remove("_tmp_flights.csv");     remove("_tmp_flights.bin");
    remove("_tmp_passengers.csv");  remove("_tmp_passengers.bin");
    remove("_tmp_bookings.csv");    remove("_tmp_bookings.bin");
    remove("_tmp_waitlist.csv");    remove("_tmp_waitlist.bin");
}

// ============================================================================
// Phan 2: Benchmark hieu nang Text/CSV vs Binary voi dataset lon (Flight & Booking)
// ============================================================================
static void benchmarkFlights(int n) {
    static const char* airportCodes[8] = {"HAN", "SGN", "DAD", "CXR", "PQC", "HPH", "HUI", "DLI"};

    Flight* src = new Flight[n];
    Flight* loadedCsv = new Flight[n];
    Flight* loadedBin = new Flight[n];

    for (int i = 0; i < n; i++) {
        makeCode(src[i].flight_id, "VN", i);
        makeCode(src[i].route_id, "RT", 1 + (i % 15));
        int oIdx = (int)(nextRand() % 8);
        int dIdx = (oIdx + 1 + (int)(nextRand() % 7)) % 8;
        strcpy(src[i].origin, airportCodes[oIdx]);
        strcpy(src[i].destination, airportCodes[dIdx]);
        makeTime(src[i].departure_time, 1 + (int)(nextRand() % 28), (int)(nextRand() % 1440));
        src[i].price = 500000.0 + (double)(nextRand() % 200) * 10000.0;
        src[i].total_seats = 180;
        src[i].available_seats = (int)(nextRand() % 181);
    }

    const char* csvFile = "_bench_flights.csv";
    const char* binFile = "_bench_flights.bin";
    int countCsv = 0, countBin = 0;

    TimePoint t0 = HighResClock::now();
    FileIOResult rSaveCsv = saveFlightsCSV(csvFile, src, n);
    TimePoint t1 = HighResClock::now();
    FileIOResult rLoadCsv = loadFlightsCSV(csvFile, loadedCsv, n, countCsv);
    TimePoint t2 = HighResClock::now();
    FileIOResult rSaveBin = saveFlightsBinary(binFile, src, n);
    TimePoint t3 = HighResClock::now();
    FileIOResult rLoadBin = loadFlightsBinary(binFile, loadedBin, n, countBin);
    TimePoint t4 = HighResClock::now();

    long long sizeCsv = getFileSize(csvFile);
    long long sizeBin = getFileSize(binFile);

    double writeCsvMs = elapsedMs(t0, t1);
    double readCsvMs  = elapsedMs(t1, t2);
    double writeBinMs = elapsedMs(t2, t3);
    double readBinMs  = elapsedMs(t3, t4);

    bool exactMatch = (rSaveCsv == FILEIO_OK && rLoadCsv == FILEIO_OK &&
                       rSaveBin == FILEIO_OK && rLoadBin == FILEIO_OK &&
                       countCsv == n && countBin == n);
    for (int i = 0; i < n && exactMatch; i++) {
        if (!flightEquals(src[i], loadedCsv[i]) || !flightEquals(src[i], loadedBin[i])) {
            exactMatch = false;
        }
    }

    printIntPadded(n, 10);
    printDoublePadded(writeCsvMs, 12);
    printDoublePadded(writeBinMs, 12);
    printDoublePadded(readCsvMs, 12);
    printDoublePadded(readBinMs, 12);
    printDoublePadded((double)sizeCsv / 1024.0, 12);
    printDoublePadded((double)sizeBin / 1024.0, 12);
    cout << (exactMatch ? "OK\n" : "MISMATCH\n");

    check(exactMatch, "Benchmark Flight dataset khop 100% CSV & Binary");

    remove(csvFile);
    remove(binFile);
    delete[] src;
    delete[] loadedCsv;
    delete[] loadedBin;
}

static void benchmarkBookings(int n) {
    Booking* src = new Booking[n];
    Booking* loadedCsv = new Booking[n];
    Booking* loadedBin = new Booking[n];

    for (int i = 0; i < n; i++) {
        makeCode(src[i].booking_id, "BK", i);
        makeCode(src[i].passenger_id, "PAX", i % 20000);
        makeCode(src[i].flight_id, "VN", i % 5000);
        char seat[8];
        int row = 1 + (i % 30);
        seat[0] = (char)('0' + row / 10);
        seat[1] = (char)('0' + row % 10);
        seat[2] = (char)('A' + (i % 6));
        seat[3] = '\0';
        strcpy(src[i].seat, seat);
        strcpy(src[i].status, (i % 10 == 0) ? "CANCELLED" : "BOOKED");
        makeTime(src[i].booking_time, 1 + (int)(nextRand() % 28), (int)(nextRand() % 1440));
    }

    const char* csvFile = "_bench_bookings.csv";
    const char* binFile = "_bench_bookings.bin";
    int countCsv = 0, countBin = 0;

    TimePoint t0 = HighResClock::now();
    FileIOResult rSaveCsv = saveBookingsCSV(csvFile, src, n);
    TimePoint t1 = HighResClock::now();
    FileIOResult rLoadCsv = loadBookingsCSV(csvFile, loadedCsv, n, countCsv);
    TimePoint t2 = HighResClock::now();
    FileIOResult rSaveBin = saveBookingsBinary(binFile, src, n);
    TimePoint t3 = HighResClock::now();
    FileIOResult rLoadBin = loadBookingsBinary(binFile, loadedBin, n, countBin);
    TimePoint t4 = HighResClock::now();

    long long sizeCsv = getFileSize(csvFile);
    long long sizeBin = getFileSize(binFile);

    bool exactMatch = (rSaveCsv == FILEIO_OK && rLoadCsv == FILEIO_OK &&
                       rSaveBin == FILEIO_OK && rLoadBin == FILEIO_OK &&
                       countCsv == n && countBin == n);
    for (int i = 0; i < n && exactMatch; i++) {
        if (!bookingEquals(src[i], loadedCsv[i]) || !bookingEquals(src[i], loadedBin[i])) {
            exactMatch = false;
        }
    }

    printIntPadded(n, 10);
    printDoublePadded(elapsedMs(t0, t1), 12);
    printDoublePadded(elapsedMs(t2, t3), 12);
    printDoublePadded(elapsedMs(t1, t2), 12);
    printDoublePadded(elapsedMs(t3, t4), 12);
    printDoublePadded((double)sizeCsv / 1024.0, 12);
    printDoublePadded((double)sizeBin / 1024.0, 12);
    cout << (exactMatch ? "OK\n" : "MISMATCH\n");

    check(exactMatch, "Benchmark Booking dataset khop 100% CSV & Binary");

    remove(csvFile);
    remove(binFile);
    delete[] src;
    delete[] loadedCsv;
    delete[] loadedBin;
}

int main() {
    const char* dataDir = "data/";
    if (getFileSize("data/flights.csv") < 0 && getFileSize("../data/flights.csv") >= 0) {
        dataDir = "../data/";
    }

    runUnitTests(dataDir);

    cout << "\n--- 2. Benchmark hieu nang Text/CSV vs Binary: Bang Flight ---\n";
    printPadded("Records", 10);
    printPadded("CSV W(ms)", 12);
    printPadded("BIN W(ms)", 12);
    printPadded("CSV R(ms)", 12);
    printPadded("BIN R(ms)", 12);
    printPadded("CSV(KB)", 12);
    printPadded("BIN(KB)", 12);
    cout << "Verify\n";

    benchmarkFlights(10000);
    benchmarkFlights(50000);
    benchmarkFlights(100000);

    cout << "\n--- 3. Benchmark hieu nang Text/CSV vs Binary: Bang Booking ---\n";
    printPadded("Records", 10);
    printPadded("CSV W(ms)", 12);
    printPadded("BIN W(ms)", 12);
    printPadded("CSV R(ms)", 12);
    printPadded("BIN R(ms)", 12);
    printPadded("CSV(KB)", 12);
    printPadded("BIN(KB)", 12);
    cout << "Verify\n";

    benchmarkBookings(10000);
    benchmarkBookings(50000);
    benchmarkBookings(100000);

    cout << "\nKet qua: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
