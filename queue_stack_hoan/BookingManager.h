#ifndef BOOKINGMANAGER_H
#define BOOKINGMANAGER_H

#include "../common/Models.h"
#include "Queue.h"
#include "PriorityQueue.h"
#include "Stack.h"

// ============================================================================
// BookingManager.h - Muc 3.3: Dat ve, huy ve, danh sach cho (VIP, sau do FIFO cung hang) & Undo (LIFO)
//   - F2: Dat ve & huy ve (kiem tra ghe trong, rang buoc (flight_id, seat))
//   - F4: Quan ly danh sach cho theo tung chuyen bay (Queue VIP, sau do FIFO cung hang) & tu dong cap ghe
//   - F7: Hoan tac thao tac huy ve gan nhat (Stack LIFO)
// Module doc lap, chi phu thuoc common/Models.h, Queue.h, Stack.h (khong dung STL).
// ============================================================================

enum BookingResult {
    BOOKING_OK = 0,
    BOOKING_ADDED_TO_WAITLIST,      // Chuyen bay het ghe, da dua vao danh sach cho
    BOOKING_INVALID_DATA,           // Du lieu dau vao khong hop le
    BOOKING_DUPLICATE,              // Trung ma ve / trung ghe da dat / trung khach trong hang cho
    BOOKING_FLIGHT_FULL,            // Chuyen bay het ghe (khong tu dong vao hang cho)
    BOOKING_ALREADY_CANCELLED,      // Ve da bi huy truoc do
    BOOKING_MISMATCH,               // Ma chuyen bay / ma ve khong khop
    BOOKING_UNDO_EMPTY,             // Khong co lich su huy ve de hoan tac
    BOOKING_UNDO_DENIED_REASSIGNED  // Khong the Undo vi ghe da cap cho nguoi trong hang cho
};

// Doi ma ket qua thanh thong bao doc duoc. Time: O(1), Space: O(1)
const char* getBookingResultMessage(BookingResult code);

// Ban ghi luu vet lich su huy ve cho chuc nang Hoan tac (F7 - Undo)
struct UndoRecord {
    Booking cancelledBooking;   // Thong tin ve da bi huy
    bool seatReassigned;        // True neu ghe da duoc cap cho khach khac

    UndoRecord() {
        seatReassigned = false;
    }
};

class BookingManager {
private:
    // Moi chuyen bay (flight_id) co mot hang doi VIP, sau do FIFO cung hang va bo dem vi tri rieng
    static bool higherPriority(const WaitlistEntry& a, const WaitlistEntry& b) {
        if (a.is_vip != b.is_vip) return a.is_vip;
        int timeOrder = std::strcmp(a.request_time, b.request_time);
        return timeOrder ? timeOrder < 0 : a.position < b.position;
    }

    struct FlightWaitlistNode {
        char flight_id[12];
        MyPriorityQueue<WaitlistEntry> queue;
        int nextPosition;
        FlightWaitlistNode* next;

        FlightWaitlistNode() : queue(higherPriority) {
            flight_id[0] = '\0';
            nextPosition = 1;
            next = nullptr;
        }
    };

    FlightWaitlistNode* waitlistHead;
    MyStack<UndoRecord> undoStack;

    // Cam copy nong
    BookingManager(const BookingManager&);
    BookingManager& operator=(const BookingManager&);

    FlightWaitlistNode* findFlightWaitlist(const char* flightId) const;
    FlightWaitlistNode* getOrCreateFlightWaitlist(const char* flightId);
    bool isPassengerInWaitlist(const FlightWaitlistNode* node, const char* passengerId) const;

public:
    BookingManager();
    ~BookingManager();

    void clear();

    // ---- F2: Dat ve ----
    // Kiem tra trung booking_id va trung (flight_id, seat) tren mang existingBookings (neu truyen vao).
    // Neu con ghe: giam flight.available_seats di 1 va tra ve BOOKING_OK.
    // Neu het ghe:
    //   - autoWaitlist == true: them vao danh sach cho cua chuyen bay, tra ve BOOKING_ADDED_TO_WAITLIST.
    //   - autoWaitlist == false: tra ve BOOKING_FLIGHT_FULL.
    BookingResult bookTicket(Flight& flight, const Booking& newBooking,
                             const Booking* existingBookings = nullptr, int bookingCount = 0,
                             bool autoWaitlist = false, WaitlistEntry* outWaitEntry = nullptr,
                             bool isVip = false);

    // ---- F4: Danh sach cho (VIP, sau do FIFO cung hang theo tung chuyen bay) ----
    BookingResult addToWaitingList(const char* flightId, const char* passengerId,
                                   const char* requestTime, WaitlistEntry* outEntry = nullptr,
                                   bool isVip = false);
    int waitlistRank(const char* flightId, const char* passengerId) const;

    // Nap 1 ban ghi tu file (VD: data/waitlist.csv), giu nguyen position va dong bo nextPosition
    BookingResult loadWaitlistEntry(const WaitlistEntry& entry);

    int getWaitlistSize(const char* flightId) const;
    int getTotalWaitlistCount() const;
    bool peekNextWaitlist(const char* flightId, WaitlistEntry& outEntry) const;
    int exportWaitlist(WaitlistEntry* out) const;
    void displayWaitlist(const char* flightId = nullptr) const;

    // ---- F2 & F4: Huy ve va tu dong cap ghe cho nguoi dau hang cho cua dung chuyen bay ----
    // Neu chuyen bay co khach cho: tao ve moi cho khach dau hang -> ghi ra *outReassignedBooking,
    // dat *outWasReassigned = true, giu nguyen flight.available_seats.
    // Neu khong co khach cho: tang flight.available_seats len 1, dat *outWasReassigned = false.
    BookingResult cancelBookingAndReassign(Flight& flight, Booking& bookingToCancel,
                                           const char* newBookingId, const char* currentTime,
                                           Booking* outReassignedBooking = nullptr,
                                           bool* outWasReassigned = nullptr);

    // ---- F7: Hoan tac thao tac huy ve gan nhat (Stack LIFO) ----
    bool hasUndoHistory() const;
    int getUndoHistorySize() const;
    bool peekLastUndo(UndoRecord& outRecord) const;

    // Khoi phuc trang thai BOOKED cho targetBooking va giam flight.available_seats di 1.
    // Tu choi neu ghe da bi cap cho khach cho (BOOKING_UNDO_DENIED_REASSIGNED).
    BookingResult undoLastCancellation(Flight& flight, Booking& targetBooking);
};

#endif // BOOKINGMANAGER_H
