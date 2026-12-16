#include "HashTable.h"
#include "MergeSort.h"
#include <iostream>
#include <cstring>
#include <cmath>
#include <cstddef>

// ============================================================
// HashTable.cpp - Ham bam, ham lay khoa va F3 (tra cuu ve)
// ============================================================

// Time: O(L), Space: O(1)
unsigned long hashString(const char* str) {
    unsigned long hash = 5381;
    while (*str) {
        hash = hash * 33 + (unsigned char)(*str);
        str++;
    }
    return hash;
}

// Time: O(1), Space: O(1)
const char* getAirportKey(const Airport& a) { return a.airport_id; }

// Time: O(1), Space: O(1)
const char* getFlightKey(const Flight& f) { return f.flight_id; }

// Time: O(1), Space: O(1)
const char* getBookingKey(const Booking& b) { return b.booking_id; }

// Kiem tra chuoi C khong rong va co ky tu ket thuc trong kich thuoc mang.
template <std::size_t N>
static bool validText(const char (&text)[N]) {
    return text[0] != '\0' && std::memchr(text, '\0', N) != nullptr;
}

static bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

static int twoDigits(const char* s) {
    return (s[0] - '0') * 10 + (s[1] - '0');
}

// YYYY-MM-DD HH:MM, kiem tra lich, nam nhuan va thoi gian 24 gio.
static bool isValidDepartureTime(const char* t) {
    if (std::strlen(t) != 16 ||
        t[4] != '-' || t[7] != '-' || t[10] != ' ' || t[13] != ':')
        return false;
    for (int i = 0; i < 16; ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13) continue;
        if (!isDigit(t[i])) return false;
    }
    int year = twoDigits(t) * 100 + twoDigits(t + 2);
    int month = twoDigits(t + 5);
    int day = twoDigits(t + 8);
    int hour = twoDigits(t + 11);
    int minute = twoDigits(t + 14);
    if (year == 0 || month < 1 || month > 12 ||
        hour > 23 || minute > 59) return false;
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = days[month - 1];
    if (month == 2 && (year % 400 == 0 ||
        (year % 4 == 0 && year % 100 != 0))) ++maxDay;
    return day >= 1 && day <= maxDay;
}

// Chi kiem tra rang buoc tren mot Flight; khong so huu Graph/Booking.
static bool isValidFlightUpdate(const Flight& f) {
    if (!validText(f.flight_id) || !validText(f.route_id) ||
        !validText(f.origin) || !validText(f.destination) ||
        !validText(f.departure_time)) return false;
    return f.isValid() && std::isfinite(f.price) &&
           std::strcmp(f.origin, f.destination) != 0 &&
           isValidDepartureTime(f.departure_time);
}

// F1: Time O(1) trung binh, O(n) xau nhat, Space O(1)
// (voi Flight co kich thuoc co dinh va khoa co do dai gioi han).
bool FlightHashTable::updateFlight(const char* flightId, const Flight& updated) {
    if (flightId == nullptr || flightId[0] == '\0' ||
        !isValidFlightUpdate(updated)) return false;
    // Khong sua khoa chinh: thay doi flight_id se lam sai bucket va FK.
    if (std::strcmp(flightId, updated.flight_id) != 0) return false;

    Flight* existing = find(flightId);
    if (existing == nullptr) return false;

    // Chi ghi de sau khi tat ca kiem tra thanh cong.
    // Giu nguyen node, bucket, size, capacity va dia chi cua Flight.
    *existing = updated;
    return true;
}

// Time O(1) trung binh, O(n) xau nhat, Space O(1)
bool FlightHashTable::updateFlight(const Flight& updated) {
    return updateFlight(updated.flight_id, updated);
}

// F1: Kiem tra FK voi du lieu do module nghiep vu cung cap.
// Time O(1) trung binh, O(n + a) xau nhat (a: so san bay), Space O(1).
bool FlightHashTable::updateFlight(const char* flightId, const Flight& updated,
                                  const AirportHashTable& airports, const Route& route) {
    if (!isValidFlightUpdate(updated) ||
        !validText(route.route_id) || !validText(route.origin) ||
        !validText(route.destination) || !route.isValid() ||
        !std::isfinite(route.base_price)) return false;

    if (std::strcmp(updated.route_id, route.route_id) != 0 ||
        std::strcmp(updated.origin, route.origin) != 0 ||
        std::strcmp(updated.destination, route.destination) != 0) return false;

    if (airports.find(updated.origin) == nullptr ||
        airports.find(updated.destination) == nullptr) return false;

    return updateFlight(flightId, updated);
}

// F1: Hien thi tat ca chuyen bay, khong thay doi bang bam.
// Time: O(n + m), Space: O(n).
void FlightHashTable::displayFlights() const {
    int n = getSize();
    if (n == 0) {
        hash_sort_quan::printFlightTable(nullptr, 0);
        return;
    }

    Flight* arr = new Flight[n];
    int copied = toArray(arr, n);
    hash_sort_quan::printFlightTable(arr, copied);
    delete[] arr;
}

// F3: Tra cuu ve theo ma dat cho

// Time: O(1) trung binh (2 lan tra cuu hash), Space: O(1)
bool lookupBooking(const BookingHashTable& bookings, const FlightHashTable* flights,
                   const char* bookingId) {
    if (bookingId == nullptr || bookingId[0] == '\0') {
        std::cout << "Ma dat cho khong hop le\n";
        return false;
    }
    const Booking* b = bookings.find(bookingId);
    if (b == nullptr) {
        std::cout << "Khong tim thay ma dat cho: " << bookingId << "\n";
        return false;
    }

    std::cout << "=== THONG TIN VE ===\n";
    std::cout << "Ma dat cho   : " << b->booking_id << "\n";
    std::cout << "Hanh khach   : " << b->passenger_id << "\n";
    std::cout << "Chuyen bay   : " << b->flight_id << "\n";
    std::cout << "Ghe          : " << b->seat << "\n";
    std::cout << "Trang thai   : " << b->status << "\n";
    std::cout << "Thoi gian dat: " << b->booking_time << "\n";

    if (flights != nullptr) {
        const Flight* f = flights->find(b->flight_id);
        if (f != nullptr) {
            std::cout << "Hanh trinh   : " << f->origin << " -> " << f->destination << "\n";
            std::cout << "Khoi hanh    : " << f->departure_time << "\n";
        }
    }
    return true;
}
