#include "FileIO.h"
#include <fstream>
#include <cmath>
#include <cstddef>

// ============================================================================
// FileIO.cpp - Cai dat doc/ghi Text/CSV va Binary cho 6 bang trong Models.h
// Ky hieu: n = so ban ghi, L = do dai trung binh moi dong CSV.
// ============================================================================

namespace {

const int MAX_CSV_LINE_LEN = 512;

// Header co dinh dau moi file Binary de nhan dien dung bang du lieu va kich thuoc struct
struct BinaryHeader {
    char magic[4];
    int recordSize;
    int recordCount;
};

// Sao chep chuoi an toan, dam bao ket thuc '\0'. Time: O(maxLen), Space: O(1)
void copyField(char* dest, const char* src, int maxLen) {
    if (dest == nullptr || maxLen <= 0) return;
    if (src == nullptr) {
        dest[0] = '\0';
        return;
    }
    std::strncpy(dest, src, maxLen - 1);
    dest[maxLen - 1] = '\0';
}

// Loai bo ky tu '\r' va '\n' o cuoi dong (ho tro ca Windows CRLF va Linux LF).
// Time: O(L), Space: O(1)
void stripLineEnding(char* line) {
    int len = (int)std::strlen(line);
    while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
        line[--len] = '\0';
    }
}

// Kiem tra dong chi gom khoang trang/tab. Time: O(L), Space: O(1)
bool isBlankLine(const char* line) {
    while (*line != '\0') {
        if (*line != ' ' && *line != '\t' && *line != '\r' && *line != '\n') return false;
        line++;
    }
    return true;
}

// Loai bo khoang trang dau/cuoi mot truong CSV. Time: O(len), Space: O(1)
char* trimSpaces(char* s) {
    while (*s == ' ' || *s == '\t') s++;
    int len = (int)std::strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
    return s;
}

// Tach dong CSV thanh cac truong theo dau ',' (sua truc tiep tren buffer line).
// Time: O(L), Space: O(1)
int splitCSVLine(char* line, char* fields[], int maxFields) {
    int count = 0;
    char* cur = line;
    while (count < maxFields) {
        fields[count++] = cur;
        char* comma = std::strchr(cur, ',');
        if (comma == nullptr) break;
        *comma = '\0';
        cur = comma + 1;
    }
    for (int i = 0; i < count; i++) {
        fields[i] = trimSpaces(fields[i]);
    }
    return count;
}

// Chuyen chuoi thanh so nguyen co kiem tra hop le (khong dung STL).
// Time: O(digits), Space: O(1)
bool parseInt(const char* s, int& out) {
    if (s == nullptr || *s == '\0') return false;
    bool neg = false;
    if (*s == '-') {
        neg = true;
        s++;
    } else if (*s == '+') {
        s++;
    }
    if (*s < '0' || *s > '9') return false;

    long long val = 0;
    while (*s != '\0') {
        if (*s < '0' || *s > '9') return false;
        val = val * 10 + (*s - '0');
        s++;
    }
    out = (int)(neg ? -val : val);
    return true;
}

// Chuyen chuoi thanh so thuc double co kiem tra hop le (khong dung STL).
// Time: O(digits), Space: O(1)
bool parseDouble(const char* s, double& out) {
    if (s == nullptr || *s == '\0') return false;
    bool neg = false;
    if (*s == '-') {
        neg = true;
        s++;
    } else if (*s == '+') {
        s++;
    }

    bool hasDigit = false;
    double val = 0.0;
    while (*s >= '0' && *s <= '9') {
        hasDigit = true;
        val = val * 10.0 + (*s - '0');
        s++;
    }
    if (*s == '.') {
        s++;
        double factor = 0.1;
        while (*s >= '0' && *s <= '9') {
            hasDigit = true;
            val += (*s - '0') * factor;
            factor *= 0.1;
            s++;
        }
    }
    if (!hasDigit || *s != '\0') return false;
    out = neg ? -val : val;
    return true;
}

// Dinh dang so thuc double tranh dang khoa hoc (VD: 1550000 thay vi 1.55e+06).
// Neu co phan thap phan thi lam tron toi da 2 chu so va bo so 0 du.
// Time: O(digits), Space: O(1)
void formatDouble(double val, char* buf) {
    int pos = 0;
    if (val < 0.0) {
        buf[pos++] = '-';
        val = -val;
    }

    long long scaled = (long long)std::floor(val * 100.0 + 0.5);
    long long intPart = scaled / 100;
    int fracPart = (int)(scaled % 100);

    char tmp[32];
    int len = 0;
    if (intPart == 0) {
        tmp[len++] = '0';
    } else {
        while (intPart > 0) {
            tmp[len++] = (char)('0' + (intPart % 10));
            intPart /= 10;
        }
    }
    while (len > 0) buf[pos++] = tmp[--len];

    if (fracPart > 0) {
        buf[pos++] = '.';
        int d1 = fracPart / 10;
        int d2 = fracPart % 10;
        buf[pos++] = (char)('0' + d1);
        if (d2 > 0) buf[pos++] = (char)('0' + d2);
    }
    buf[pos] = '\0';
}

// Ham template ghi mang struct ra file Binary theo khoi (bulk write).
// Time: O(n), Space: O(1)
template <typename T>
FileIOResult saveBinaryBlock(const char* filename, const char* magic,
                             const T* arr, int count) {
    if (filename == nullptr || count < 0 || (count > 0 && arr == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ofstream outFile(filename, std::ios::binary | std::ios::trunc);
    if (!outFile.is_open()) return FILEIO_CANNOT_OPEN;

    BinaryHeader header;
    std::memcpy(header.magic, magic, 4);
    header.recordSize = (int)sizeof(T);
    header.recordCount = count;

    outFile.write(reinterpret_cast<const char*>(&header), (std::streamsize)sizeof(BinaryHeader));
    if (count > 0) {
        outFile.write(reinterpret_cast<const char*>(arr),
                      (std::streamsize)((std::size_t)count * sizeof(T)));
    }
    outFile.flush();
    if (!outFile.good()) return FILEIO_IO_ERROR;

    outFile.close();
    return FILEIO_OK;
}

// Ham template doc mang struct tu file Binary theo khoi (bulk read).
// Time: O(n), Space: O(1)
template <typename T>
FileIOResult loadBinaryBlock(const char* filename, const char* expectedMagic,
                             T* out, int maxCount, int& outCount) {
    outCount = 0;
    if (filename == nullptr || maxCount < 0 || (maxCount > 0 && out == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile.is_open()) return FILEIO_CANNOT_OPEN;

    BinaryHeader header;
    inFile.read(reinterpret_cast<char*>(&header), (std::streamsize)sizeof(BinaryHeader));
    if (!inFile.good()) return FILEIO_INVALID_FORMAT;

    if (std::memcmp(header.magic, expectedMagic, 4) != 0 ||
        header.recordSize != (int)sizeof(T) ||
        header.recordCount < 0) {
        return FILEIO_INVALID_FORMAT;
    }

    if (header.recordCount > maxCount) {
        if (maxCount > 0) {
            inFile.read(reinterpret_cast<char*>(out),
                        (std::streamsize)((std::size_t)maxCount * sizeof(T)));
            outCount = inFile.good() ? maxCount : 0;
        }
        return FILEIO_BUFFER_TOO_SMALL;
    }

    if (header.recordCount > 0) {
        inFile.read(reinterpret_cast<char*>(out),
                    (std::streamsize)((std::size_t)header.recordCount * sizeof(T)));
        if (!inFile.good()) return FILEIO_IO_ERROR;
    }

    outCount = header.recordCount;
    return FILEIO_OK;
}

} // namespace

// ============================================================================
// Ham tien ich chung
// ============================================================================

// Time: O(1), Space: O(1)
const char* getFileIOResultMessage(FileIOResult code) {
    switch (code) {
        case FILEIO_OK:               return "Thanh cong";
        case FILEIO_INVALID_ARGUMENT: return "Loi: tham so dau vao khong hop le";
        case FILEIO_CANNOT_OPEN:      return "Loi: khong the mo file";
        case FILEIO_INVALID_FORMAT:   return "Loi: dinh dang file khong hop le";
        case FILEIO_BUFFER_TOO_SMALL: return "Loi: mang chua nho hon so ban ghi trong file";
        case FILEIO_IO_ERROR:         return "Loi: qua trinh doc/ghi file bi gian doan";
    }
    return "Loi khong xac dinh";
}

// Time: O(1), Space: O(1)
long long getFileSize(const char* filename) {
    if (filename == nullptr) return -1;
    std::ifstream inFile(filename, std::ios::binary | std::ios::ate);
    if (!inFile.is_open()) return -1;
    return (long long)inFile.tellg();
}

// Time: O(FileSize), Space: O(1)
int countCSVRows(const char* filename) {
    if (filename == nullptr) return -1;
    std::ifstream inFile(filename);
    if (!inFile.is_open()) return -1;

    char line[MAX_CSV_LINE_LEN];
    // Bo qua dong header dau tien
    if (!inFile.getline(line, MAX_CSV_LINE_LEN)) return 0;

    int count = 0;
    while (inFile.getline(line, MAX_CSV_LINE_LEN)) {
        stripLineEnding(line);
        if (!isBlankLine(line)) count++;
    }
    return inFile.eof() ? count : -1;
}

// Time: O(1), Space: O(1)
int getBinaryRecordCount(const char* filename, const char* expectedMagic) {
    if (filename == nullptr || expectedMagic == nullptr) return -1;
    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile.is_open()) return -1;

    BinaryHeader header;
    inFile.read(reinterpret_cast<char*>(&header), (std::streamsize)sizeof(BinaryHeader));
    if (!inFile.good()) return -1;
    if (std::memcmp(header.magic, expectedMagic, 4) != 0 || header.recordCount < 0) return -1;
    // Check length before allocating a buffer based on the header.
    if (header.recordSize <= 0) return -1;
    inFile.seekg(0, std::ios::end);
    if (inFile.tellg() != (long long)sizeof(BinaryHeader) +
                          (long long)header.recordSize * header.recordCount) return -1;
    return header.recordCount;
}

// ============================================================================
// 1. Bang airports (Airport)
// ============================================================================

// Time: O(n * L), Space: O(1)
FileIOResult loadAirportsCSV(const char* filename, Airport* out, int maxCount, int& outCount) {
    outCount = 0;
    if (filename == nullptr || maxCount < 0 || (maxCount > 0 && out == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ifstream inFile(filename);
    if (!inFile.is_open()) return FILEIO_CANNOT_OPEN;

    char line[MAX_CSV_LINE_LEN];
    if (!inFile.getline(line, MAX_CSV_LINE_LEN)) return FILEIO_OK; // file rong

    while (inFile.getline(line, MAX_CSV_LINE_LEN)) {
        stripLineEnding(line);
        if (isBlankLine(line)) continue;

        char* fields[4];
        if (splitCSVLine(line, fields, 4) != 3) continue;

        Airport a;
        copyField(a.airport_id, fields[0], sizeof(a.airport_id));
        copyField(a.name, fields[1], sizeof(a.name));
        copyField(a.city, fields[2], sizeof(a.city));
        if (!a.isValid()) continue;

        if (outCount >= maxCount) return FILEIO_BUFFER_TOO_SMALL;
        out[outCount++] = a;
    }
    return FILEIO_OK;
}

// Time: O(n * L), Space: O(1)
FileIOResult saveAirportsCSV(const char* filename, const Airport* arr, int count) {
    if (filename == nullptr || count < 0 || (count > 0 && arr == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ofstream outFile(filename, std::ios::trunc);
    if (!outFile.is_open()) return FILEIO_CANNOT_OPEN;

    outFile << "airport_id,name,city\n";
    for (int i = 0; i < count; i++) {
        outFile << arr[i].airport_id << ','
                << arr[i].name << ','
                << arr[i].city << '\n';
    }
    outFile.flush();
    if (!outFile.good()) return FILEIO_IO_ERROR;
    return FILEIO_OK;
}

// Time: O(n), Space: O(1)
FileIOResult loadAirportsBinary(const char* filename, Airport* out, int maxCount, int& outCount) {
    return loadBinaryBlock<Airport>(filename, "AIRP", out, maxCount, outCount);
}

// Time: O(n), Space: O(1)
FileIOResult saveAirportsBinary(const char* filename, const Airport* arr, int count) {
    return saveBinaryBlock<Airport>(filename, "AIRP", arr, count);
}

// ============================================================================
// 2. Bang routes (Route)
// ============================================================================

// Time: O(n * L), Space: O(1)
FileIOResult loadRoutesCSV(const char* filename, Route* out, int maxCount, int& outCount) {
    outCount = 0;
    if (filename == nullptr || maxCount < 0 || (maxCount > 0 && out == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ifstream inFile(filename);
    if (!inFile.is_open()) return FILEIO_CANNOT_OPEN;

    char line[MAX_CSV_LINE_LEN];
    if (!inFile.getline(line, MAX_CSV_LINE_LEN)) return FILEIO_OK;

    while (inFile.getline(line, MAX_CSV_LINE_LEN)) {
        stripLineEnding(line);
        if (isBlankLine(line)) continue;

        char* fields[6];
        if (splitCSVLine(line, fields, 6) != 5) continue;

        Route r;
        copyField(r.route_id, fields[0], sizeof(r.route_id));
        copyField(r.origin, fields[1], sizeof(r.origin));
        copyField(r.destination, fields[2], sizeof(r.destination));
        if (!parseDouble(fields[3], r.base_price)) continue;
        if (!parseInt(fields[4], r.distance_km)) continue;
        if (!r.isValid()) continue;

        if (outCount >= maxCount) return FILEIO_BUFFER_TOO_SMALL;
        out[outCount++] = r;
    }
    return FILEIO_OK;
}

// Time: O(n * L), Space: O(1)
FileIOResult saveRoutesCSV(const char* filename, const Route* arr, int count) {
    if (filename == nullptr || count < 0 || (count > 0 && arr == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ofstream outFile(filename, std::ios::trunc);
    if (!outFile.is_open()) return FILEIO_CANNOT_OPEN;

    char priceBuf[32];
    outFile << "route_id,origin,destination,base_price,distance_km\n";
    for (int i = 0; i < count; i++) {
        formatDouble(arr[i].base_price, priceBuf);
        outFile << arr[i].route_id << ','
                << arr[i].origin << ','
                << arr[i].destination << ','
                << priceBuf << ','
                << arr[i].distance_km << '\n';
    }
    outFile.flush();
    if (!outFile.good()) return FILEIO_IO_ERROR;
    return FILEIO_OK;
}

// Time: O(n), Space: O(1)
FileIOResult loadRoutesBinary(const char* filename, Route* out, int maxCount, int& outCount) {
    return loadBinaryBlock<Route>(filename, "ROUT", out, maxCount, outCount);
}

// Time: O(n), Space: O(1)
FileIOResult saveRoutesBinary(const char* filename, const Route* arr, int count) {
    return saveBinaryBlock<Route>(filename, "ROUT", arr, count);
}

// ============================================================================
// 3. Bang flights (Flight)
// ============================================================================

// Time: O(n * L), Space: O(1)
FileIOResult loadFlightsCSV(const char* filename, Flight* out, int maxCount, int& outCount) {
    outCount = 0;
    if (filename == nullptr || maxCount < 0 || (maxCount > 0 && out == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ifstream inFile(filename);
    if (!inFile.is_open()) return FILEIO_CANNOT_OPEN;

    char line[MAX_CSV_LINE_LEN];
    if (!inFile.getline(line, MAX_CSV_LINE_LEN)) return FILEIO_OK;

    while (inFile.getline(line, MAX_CSV_LINE_LEN)) {
        stripLineEnding(line);
        if (isBlankLine(line)) continue;

        char* fields[9];
        if (splitCSVLine(line, fields, 9) != 8) continue;

        Flight f;
        copyField(f.flight_id, fields[0], sizeof(f.flight_id));
        copyField(f.route_id, fields[1], sizeof(f.route_id));
        copyField(f.origin, fields[2], sizeof(f.origin));
        copyField(f.destination, fields[3], sizeof(f.destination));
        copyField(f.departure_time, fields[4], sizeof(f.departure_time));
        if (!parseDouble(fields[5], f.price)) continue;
        if (!parseInt(fields[6], f.total_seats)) continue;
        if (!parseInt(fields[7], f.available_seats)) continue;
        if (!f.isValid()) continue;

        if (outCount >= maxCount) return FILEIO_BUFFER_TOO_SMALL;
        out[outCount++] = f;
    }
    return FILEIO_OK;
}

// Time: O(n * L), Space: O(1)
FileIOResult saveFlightsCSV(const char* filename, const Flight* arr, int count) {
    if (filename == nullptr || count < 0 || (count > 0 && arr == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ofstream outFile(filename, std::ios::trunc);
    if (!outFile.is_open()) return FILEIO_CANNOT_OPEN;

    char priceBuf[32];
    outFile << "flight_id,route_id,origin,destination,departure_time,price,total_seats,available_seats\n";
    for (int i = 0; i < count; i++) {
        formatDouble(arr[i].price, priceBuf);
        outFile << arr[i].flight_id << ','
                << arr[i].route_id << ','
                << arr[i].origin << ','
                << arr[i].destination << ','
                << arr[i].departure_time << ','
                << priceBuf << ','
                << arr[i].total_seats << ','
                << arr[i].available_seats << '\n';
    }
    outFile.flush();
    if (!outFile.good()) return FILEIO_IO_ERROR;
    return FILEIO_OK;
}

// Time: O(n), Space: O(1)
FileIOResult loadFlightsBinary(const char* filename, Flight* out, int maxCount, int& outCount) {
    return loadBinaryBlock<Flight>(filename, "FLGT", out, maxCount, outCount);
}

// Time: O(n), Space: O(1)
FileIOResult saveFlightsBinary(const char* filename, const Flight* arr, int count) {
    return saveBinaryBlock<Flight>(filename, "FLGT", arr, count);
}

// ============================================================================
// 4. Bang passengers (Passenger)
// ============================================================================

// Time: O(n * L), Space: O(1)
FileIOResult loadPassengersCSV(const char* filename, Passenger* out, int maxCount, int& outCount) {
    outCount = 0;
    if (filename == nullptr || maxCount < 0 || (maxCount > 0 && out == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ifstream inFile(filename);
    if (!inFile.is_open()) return FILEIO_CANNOT_OPEN;

    char line[MAX_CSV_LINE_LEN];
    if (!inFile.getline(line, MAX_CSV_LINE_LEN)) return FILEIO_OK;

    while (inFile.getline(line, MAX_CSV_LINE_LEN)) {
        stripLineEnding(line);
        if (isBlankLine(line)) continue;

        char* fields[5];
        if (splitCSVLine(line, fields, 5) != 4) continue;

        Passenger p;
        copyField(p.passenger_id, fields[0], sizeof(p.passenger_id));
        copyField(p.full_name, fields[1], sizeof(p.full_name));
        copyField(p.phone, fields[2], sizeof(p.phone));
        copyField(p.id_card, fields[3], sizeof(p.id_card));
        if (!p.isValid()) continue;

        if (outCount >= maxCount) return FILEIO_BUFFER_TOO_SMALL;
        out[outCount++] = p;
    }
    return FILEIO_OK;
}

// Time: O(n * L), Space: O(1)
FileIOResult savePassengersCSV(const char* filename, const Passenger* arr, int count) {
    if (filename == nullptr || count < 0 || (count > 0 && arr == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ofstream outFile(filename, std::ios::trunc);
    if (!outFile.is_open()) return FILEIO_CANNOT_OPEN;

    outFile << "passenger_id,full_name,phone,id_card\n";
    for (int i = 0; i < count; i++) {
        outFile << arr[i].passenger_id << ','
                << arr[i].full_name << ','
                << arr[i].phone << ','
                << arr[i].id_card << '\n';
    }
    outFile.flush();
    if (!outFile.good()) return FILEIO_IO_ERROR;
    return FILEIO_OK;
}

// Time: O(n), Space: O(1)
FileIOResult loadPassengersBinary(const char* filename, Passenger* out, int maxCount, int& outCount) {
    return loadBinaryBlock<Passenger>(filename, "PAXN", out, maxCount, outCount);
}

// Time: O(n), Space: O(1)
FileIOResult savePassengersBinary(const char* filename, const Passenger* arr, int count) {
    return saveBinaryBlock<Passenger>(filename, "PAXN", arr, count);
}

// ============================================================================
// 5. Bang bookings (Booking)
// ============================================================================

// Time: O(n * L), Space: O(1)
FileIOResult loadBookingsCSV(const char* filename, Booking* out, int maxCount, int& outCount) {
    outCount = 0;
    if (filename == nullptr || maxCount < 0 || (maxCount > 0 && out == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ifstream inFile(filename);
    if (!inFile.is_open()) return FILEIO_CANNOT_OPEN;

    char line[MAX_CSV_LINE_LEN];
    if (!inFile.getline(line, MAX_CSV_LINE_LEN)) return FILEIO_OK;

    while (inFile.getline(line, MAX_CSV_LINE_LEN)) {
        stripLineEnding(line);
        if (isBlankLine(line)) continue;

        char* fields[7];
        if (splitCSVLine(line, fields, 7) != 6) continue;

        Booking b;
        copyField(b.booking_id, fields[0], sizeof(b.booking_id));
        copyField(b.passenger_id, fields[1], sizeof(b.passenger_id));
        copyField(b.flight_id, fields[2], sizeof(b.flight_id));
        copyField(b.seat, fields[3], sizeof(b.seat));
        copyField(b.status, fields[4], sizeof(b.status));
        copyField(b.booking_time, fields[5], sizeof(b.booking_time));
        if (!b.isValid()) continue;

        if (outCount >= maxCount) return FILEIO_BUFFER_TOO_SMALL;
        out[outCount++] = b;
    }
    return FILEIO_OK;
}

// Time: O(n * L), Space: O(1)
FileIOResult saveBookingsCSV(const char* filename, const Booking* arr, int count) {
    if (filename == nullptr || count < 0 || (count > 0 && arr == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ofstream outFile(filename, std::ios::trunc);
    if (!outFile.is_open()) return FILEIO_CANNOT_OPEN;

    outFile << "booking_id,passenger_id,flight_id,seat,status,booking_time\n";
    for (int i = 0; i < count; i++) {
        outFile << arr[i].booking_id << ','
                << arr[i].passenger_id << ','
                << arr[i].flight_id << ','
                << arr[i].seat << ','
                << arr[i].status << ','
                << arr[i].booking_time << '\n';
    }
    outFile.flush();
    if (!outFile.good()) return FILEIO_IO_ERROR;
    return FILEIO_OK;
}

// Time: O(n), Space: O(1)
FileIOResult loadBookingsBinary(const char* filename, Booking* out, int maxCount, int& outCount) {
    return loadBinaryBlock<Booking>(filename, "BOOK", out, maxCount, outCount);
}

// Time: O(n), Space: O(1)
FileIOResult saveBookingsBinary(const char* filename, const Booking* arr, int count) {
    return saveBinaryBlock<Booking>(filename, "BOOK", arr, count);
}

// ============================================================================
// 6. Bang waitlist (WaitlistEntry)
// ============================================================================

// Time: O(n * L), Space: O(1)
FileIOResult loadWaitlistCSV(const char* filename, WaitlistEntry* out, int maxCount, int& outCount) {
    outCount = 0;
    if (filename == nullptr || maxCount < 0 || (maxCount > 0 && out == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ifstream inFile(filename);
    if (!inFile.is_open()) return FILEIO_CANNOT_OPEN;

    char line[MAX_CSV_LINE_LEN];
    if (!inFile.getline(line, MAX_CSV_LINE_LEN)) return FILEIO_OK;

    while (inFile.getline(line, MAX_CSV_LINE_LEN)) {
        stripLineEnding(line);
        if (isBlankLine(line)) continue;

        char* fields[6];
        int columns = splitCSVLine(line, fields, 6);
        if (columns != 4 && columns != 5) return FILEIO_INVALID_FORMAT;

        WaitlistEntry w;
        if (columns == 5) {
            if (!std::strcmp(fields[4], "1") || !std::strcmp(fields[4], "true")) w.is_vip = true;
            else if (std::strcmp(fields[4], "0") && std::strcmp(fields[4], "false"))
                return FILEIO_INVALID_FORMAT;
        }
        copyField(w.flight_id, fields[0], sizeof(w.flight_id));
        copyField(w.passenger_id, fields[1], sizeof(w.passenger_id));
        if (!parseInt(fields[2], w.position)) continue;
        copyField(w.request_time, fields[3], sizeof(w.request_time));
        if (!w.isValid()) continue;

        if (outCount >= maxCount) return FILEIO_BUFFER_TOO_SMALL;
        out[outCount++] = w;
    }
    return FILEIO_OK;
}

// Time: O(n * L), Space: O(1)
FileIOResult saveWaitlistCSV(const char* filename, const WaitlistEntry* arr, int count) {
    if (filename == nullptr || count < 0 || (count > 0 && arr == nullptr)) {
        return FILEIO_INVALID_ARGUMENT;
    }

    std::ofstream outFile(filename, std::ios::trunc);
    if (!outFile.is_open()) return FILEIO_CANNOT_OPEN;

    outFile << "flight_id,passenger_id,position,request_time,is_vip\n";
    for (int i = 0; i < count; i++) {
        outFile << arr[i].flight_id << ','
                << arr[i].passenger_id << ','
                << arr[i].position << ','
                << arr[i].request_time << ',' << (arr[i].is_vip ? 1 : 0) << '\n';
    }
    outFile.flush();
    if (!outFile.good()) return FILEIO_IO_ERROR;
    return FILEIO_OK;
}

// Time: O(n), Space: O(1)
FileIOResult loadWaitlistBinary(const char* filename, WaitlistEntry* out, int maxCount, int& outCount) {
    // Old WAIT rows ended just before the new flag.
    outCount = 0;
    if (!filename || maxCount < 0 || (maxCount && !out)) return FILEIO_INVALID_ARGUMENT;
    std::ifstream in(filename, std::ios::binary);
    if (!in) return FILEIO_CANNOT_OPEN;
    BinaryHeader h;
    if (!in.read(reinterpret_cast<char*>(&h), sizeof(h)) ||
        std::memcmp(h.magic, "WAIT", 4) || h.recordCount < 0)
        return FILEIO_INVALID_FORMAT;

    if (h.recordSize == offsetof(WaitlistEntry, is_vip)) {
        for (; outCount < h.recordCount && outCount < maxCount; ++outCount) {
            if (!in.read(reinterpret_cast<char*>(&out[outCount]), h.recordSize)) return FILEIO_IO_ERROR;
            out[outCount].is_vip = false;
        }
        return outCount < h.recordCount ? FILEIO_BUFFER_TOO_SMALL : FILEIO_OK;
    }
    FileIOResult result = loadBinaryBlock<WaitlistEntry>(filename, "WAIT", out, maxCount, outCount);
    for (int i = 0; i < outCount; ++i) {
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&out[i]);
        if (bytes[offsetof(WaitlistEntry, is_vip)] > 1) return FILEIO_INVALID_FORMAT;
    }
    return result;
}

// Time: O(n), Space: O(1)
FileIOResult saveWaitlistBinary(const char* filename, const WaitlistEntry* arr, int count) {
    return saveBinaryBlock<WaitlistEntry>(filename, "WAIT", arr, count);
}
