#ifndef FILEIO_H
#define FILEIO_H

#include "../common/Models.h"

// ============================================================================
// FileIO.h - Muc 3.4.2 & F8: Doc/Ghi du lieu Text/CSV va Binary (khong dung STL)
// Ho tro day du 6 bang du lieu trong common/Models.h:
//   Airport, Route, Flight, Passenger, Booking, WaitlistEntry.
// Moi ham deu kiem tra tinh hop le (isValid()) va tra ve ma loi FileIOResult.
// ============================================================================

enum FileIOResult {
    FILEIO_OK = 0,
    FILEIO_INVALID_ARGUMENT,    // Con tro null hoac kich thuoc mang khong hop le
    FILEIO_CANNOT_OPEN,         // Khong mo duoc file
    FILEIO_INVALID_FORMAT,      // File binary sai dinh dang (magic / recordSize)
    FILEIO_BUFFER_TOO_SMALL,    // So ban ghi trong file vuot qua maxCount
    FILEIO_IO_ERROR             // Loi trong qua trinh doc/ghi luong file
};

// Doi ma ket qua thanh chuoi thong bao. Time: O(1), Space: O(1)
const char* getFileIOResultMessage(FileIOResult code);

// ---- Ham tien ich file ----
// Lay kich thuoc file tinh theo byte (-1 neu khong mo duoc). Time: O(1), Space: O(1)
long long getFileSize(const char* filename);

// Dem so dong du lieu trong file CSV (bo qua dong header va dong trong, -1 neu loi).
// Time: O(FileSize), Space: O(1)
int countCSVRows(const char* filename);

// Doc so ban ghi tu header file Binary (-1 neu loi hoac sai magic).
// expectedMagic la chuoi 4 ky tu (VD: "FLGT", "BOOK"...). Time: O(1), Space: O(1)
int getBinaryRecordCount(const char* filename, const char* expectedMagic);

// ---- 1. Bang airports (Airport) ----
FileIOResult loadAirportsCSV(const char* filename, Airport* out, int maxCount, int& outCount);
FileIOResult saveAirportsCSV(const char* filename, const Airport* arr, int count);
FileIOResult loadAirportsBinary(const char* filename, Airport* out, int maxCount, int& outCount);
FileIOResult saveAirportsBinary(const char* filename, const Airport* arr, int count);

// ---- 2. Bang routes (Route) ----
FileIOResult loadRoutesCSV(const char* filename, Route* out, int maxCount, int& outCount);
FileIOResult saveRoutesCSV(const char* filename, const Route* arr, int count);
FileIOResult loadRoutesBinary(const char* filename, Route* out, int maxCount, int& outCount);
FileIOResult saveRoutesBinary(const char* filename, const Route* arr, int count);

// ---- 3. Bang flights (Flight) ----
FileIOResult loadFlightsCSV(const char* filename, Flight* out, int maxCount, int& outCount);
FileIOResult saveFlightsCSV(const char* filename, const Flight* arr, int count);
FileIOResult loadFlightsBinary(const char* filename, Flight* out, int maxCount, int& outCount);
FileIOResult saveFlightsBinary(const char* filename, const Flight* arr, int count);

// ---- 4. Bang passengers (Passenger) ----
FileIOResult loadPassengersCSV(const char* filename, Passenger* out, int maxCount, int& outCount);
FileIOResult savePassengersCSV(const char* filename, const Passenger* arr, int count);
FileIOResult loadPassengersBinary(const char* filename, Passenger* out, int maxCount, int& outCount);
FileIOResult savePassengersBinary(const char* filename, const Passenger* arr, int count);

// ---- 5. Bang bookings (Booking) ----
FileIOResult loadBookingsCSV(const char* filename, Booking* out, int maxCount, int& outCount);
FileIOResult saveBookingsCSV(const char* filename, const Booking* arr, int count);
FileIOResult loadBookingsBinary(const char* filename, Booking* out, int maxCount, int& outCount);
FileIOResult saveBookingsBinary(const char* filename, const Booking* arr, int count);

// ---- 6. Bang waitlist (WaitlistEntry) ----
FileIOResult loadWaitlistCSV(const char* filename, WaitlistEntry* out, int maxCount, int& outCount);
FileIOResult saveWaitlistCSV(const char* filename, const WaitlistEntry* arr, int count);
FileIOResult loadWaitlistBinary(const char* filename, WaitlistEntry* out, int maxCount, int& outCount);
FileIOResult saveWaitlistBinary(const char* filename, const WaitlistEntry* arr, int count);

#endif // FILEIO_H
