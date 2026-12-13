#include "BookingManager.h"

// ============================================================================
// BookingManager.cpp - Cai dat F2 (Dat/Huy ve), F4 (Danh sach cho FIFO), F7 (Undo)
// Ky hieu: F = so chuyen bay co danh sach cho, W = so khach trong hang cho 1 chuyen,
//          B = so ve truyen vao khi kiem tra trung.
// ============================================================================

// Sao chep chuoi an toan, dam bao luon ket thuc bang '\0'. Time: O(maxLen), Space: O(1)
static void copyString(char* dest, const char* src, int maxLen) {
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

// Time: O(1), Space: O(1)
const char* getBookingResultMessage(BookingResult code) {
    switch (code) {
        case BOOKING_OK:                     return "Thanh cong";
        case BOOKING_ADDED_TO_WAITLIST:      return "Chuyen bay het ghe, da them vao danh sach cho";
        case BOOKING_INVALID_DATA:           return "Loi: du lieu khong hop le";
        case BOOKING_DUPLICATE:              return "Loi: trung ma ve, trung ghe hoac da co trong danh sach cho";
        case BOOKING_FLIGHT_FULL:            return "Loi: chuyen bay da het ghe";
        case BOOKING_ALREADY_CANCELLED:      return "Loi: ve da o trang thai huy truoc do";
        case BOOKING_MISMATCH:               return "Loi: ma chuyen bay hoac ma ve khong khop";
        case BOOKING_UNDO_EMPTY:             return "Loi: khong co lich su huy ve de hoan tac";
        case BOOKING_UNDO_DENIED_REASSIGNED: return "Tu choi Undo: ghe da duoc cap cho khach trong danh sach cho";
    }
    return "Loi khong xac dinh";
}

// Time: O(1), Space: O(1)
BookingManager::BookingManager() {
    waitlistHead = nullptr;
}

// Time: O(F + tong W + so UndoRecord), Space: O(1)
BookingManager::~BookingManager() {
    clear();
}

// Xoa toan bo danh sach cho va lich su Undo.
// Time: O(F + tong W + so UndoRecord), Space: O(1)
void BookingManager::clear() {
    FlightWaitlistNode* cur = waitlistHead;
    while (cur != nullptr) {
        FlightWaitlistNode* nextNode = cur->next;
        delete cur;
        cur = nextNode;
    }
    waitlistHead = nullptr;
    undoStack.clear();
}

// Tim node danh sach cho theo flight_id. Time: O(F), Space: O(1)
BookingManager::FlightWaitlistNode* BookingManager::findFlightWaitlist(const char* flightId) const {
    if (flightId == nullptr || flightId[0] == '\0') return nullptr;
    FlightWaitlistNode* cur = waitlistHead;
    while (cur != nullptr) {
        if (std::strcmp(cur->flight_id, flightId) == 0) return cur;
        cur = cur->next;
    }
    return nullptr;
}

// Tim hoac tao moi node danh sach cho theo flight_id. Time: O(F), Space: O(1)
BookingManager::FlightWaitlistNode* BookingManager::getOrCreateFlightWaitlist(const char* flightId) {
    FlightWaitlistNode* existing = findFlightWaitlist(flightId);
    if (existing != nullptr) return existing;

    FlightWaitlistNode* node = new FlightWaitlistNode();
    copyString(node->flight_id, flightId, sizeof(node->flight_id));
    node->nextPosition = 1;
    node->next = nullptr;

    if (waitlistHead == nullptr) {
        waitlistHead = node;
    } else {
        FlightWaitlistNode* tail = waitlistHead;
        while (tail->next != nullptr) tail = tail->next;
        tail->next = node;
    }
    return node;
}

// Kiem tra hanh khach da co trong hang cho cua chuyen bay chua (khoa kep flight_id, passenger_id).
// Time: O(W), Space: O(W)
bool BookingManager::isPassengerInWaitlist(const FlightWaitlistNode* node,
                                           const char* passengerId) const {
    if (node == nullptr || passengerId == nullptr || node->queue.isEmpty()) return false;
    int n = node->queue.size();
    WaitlistEntry* arr = new WaitlistEntry[n];
    node->queue.toArray(arr);

    bool found = false;
    for (int i = 0; i < n; i++) {
        if (std::strcmp(arr[i].passenger_id, passengerId) == 0) {
            found = true;
            break;
        }
    }
    delete[] arr;
    return found;
}

// F2: Dat ve cho hanh khach tren chuyen bay.
// Time: O(B) khi kiem tra trung (hoac O(1) neu existingBookings == nullptr),
//       cong O(F + W) neu het ghe va autoWaitlist == true.
// Space: O(1) (hoac O(W) khi autoWaitlist == true).
BookingResult BookingManager::bookTicket(Flight& flight, const Booking& newBooking,
                                         const Booking* existingBookings, int bookingCount,
                                         bool autoWaitlist, WaitlistEntry* outWaitEntry) {
    if (!flight.isValid() || !newBooking.isValid()) return BOOKING_INVALID_DATA;
    if (std::strcmp(newBooking.flight_id, flight.flight_id) != 0) return BOOKING_MISMATCH;
    if (std::strcmp(newBooking.status, "BOOKED") != 0) return BOOKING_INVALID_DATA;

    if (existingBookings != nullptr && bookingCount > 0) {
        for (int i = 0; i < bookingCount; i++) {
            if (std::strcmp(existingBookings[i].booking_id, newBooking.booking_id) == 0) {
                return BOOKING_DUPLICATE;
            }
            if (std::strcmp(existingBookings[i].status, "BOOKED") == 0 &&
                std::strcmp(existingBookings[i].flight_id, newBooking.flight_id) == 0 &&
                std::strcmp(existingBookings[i].seat, newBooking.seat) == 0) {
                return BOOKING_DUPLICATE;
            }
        }
    }

    if (flight.available_seats <= 0) {
        if (!autoWaitlist) return BOOKING_FLIGHT_FULL;
        BookingResult waitRes = addToWaitingList(flight.flight_id, newBooking.passenger_id,
                                                 newBooking.booking_time, outWaitEntry);
        if (waitRes != BOOKING_OK) return waitRes;
        return BOOKING_ADDED_TO_WAITLIST;
    }

    flight.available_seats--;
    return BOOKING_OK;
}

// F4: Them hanh khach vao danh sach cho cua chuyen bay (FIFO).
// Time: O(F + W) (tim hang cho chuyen bay + kiem tra trung khoa kep; enqueue la O(1)).
// Space: O(W) de kiem tra trung hanh khach trong hang cho.
BookingResult BookingManager::addToWaitingList(const char* flightId, const char* passengerId,
                                               const char* requestTime, WaitlistEntry* outEntry) {
    if (flightId == nullptr || passengerId == nullptr ||
        flightId[0] == '\0' || passengerId[0] == '\0') {
        return BOOKING_INVALID_DATA;
    }

    FlightWaitlistNode* node = getOrCreateFlightWaitlist(flightId);
    if (isPassengerInWaitlist(node, passengerId)) {
        return BOOKING_DUPLICATE;
    }

    WaitlistEntry entry;
    copyString(entry.flight_id, flightId, sizeof(entry.flight_id));
    copyString(entry.passenger_id, passengerId, sizeof(entry.passenger_id));
    entry.position = node->nextPosition;
    copyString(entry.request_time, requestTime != nullptr ? requestTime : "",
               sizeof(entry.request_time));

    if (!entry.isValid()) return BOOKING_INVALID_DATA;

    node->nextPosition++;
    node->queue.enqueue(entry);
    if (outEntry != nullptr) *outEntry = entry;
    return BOOKING_OK;
}

// Nap ban ghi danh sach cho tu File I/O (giu nguyen position).
// Time: O(F + W), Space: O(W)
BookingResult BookingManager::loadWaitlistEntry(const WaitlistEntry& entry) {
    if (!entry.isValid()) return BOOKING_INVALID_DATA;

    FlightWaitlistNode* node = getOrCreateFlightWaitlist(entry.flight_id);
    if (isPassengerInWaitlist(node, entry.passenger_id)) {
        return BOOKING_DUPLICATE;
    }

    node->queue.enqueue(entry);
    if (entry.position >= node->nextPosition) {
        node->nextPosition = entry.position + 1;
    }
    return BOOKING_OK;
}

// Lay so nguoi dang cho cua 1 chuyen bay. Time: O(F), Space: O(1)
int BookingManager::getWaitlistSize(const char* flightId) const {
    FlightWaitlistNode* node = findFlightWaitlist(flightId);
    return (node != nullptr) ? node->queue.size() : 0;
}

// Tong so luot cho tren tat ca chuyen bay. Time: O(F), Space: O(1)
int BookingManager::getTotalWaitlistCount() const {
    int total = 0;
    FlightWaitlistNode* cur = waitlistHead;
    while (cur != nullptr) {
        total += cur->queue.size();
        cur = cur->next;
    }
    return total;
}

// Xem nguoi dung dau hang cho cua 1 chuyen bay ma khong xoa. Time: O(F), Space: O(1)
bool BookingManager::peekNextWaitlist(const char* flightId, WaitlistEntry& outEntry) const {
    FlightWaitlistNode* node = findFlightWaitlist(flightId);
    if (node == nullptr || node->queue.isEmpty()) return false;
    outEntry = node->queue.getFront();
    return true;
}

// Xuat toan bo danh sach cho ra mang out (phuc vu luu file).
// Time: O(F + tong W), Space: O(1)
int BookingManager::exportWaitlist(WaitlistEntry* out) const {
    if (out == nullptr) return 0;
    int offset = 0;
    FlightWaitlistNode* cur = waitlistHead;
    while (cur != nullptr) {
        offset += cur->queue.toArray(out + offset);
        cur = cur->next;
    }
    return offset;
}

// Hien thi danh sach cho (neu flightId == nullptr thi in tat ca chuyen bay).
// Time: O(F + tong W), Space: O(max W)
void BookingManager::displayWaitlist(const char* flightId) const {
    bool printedAny = false;
    FlightWaitlistNode* cur = waitlistHead;

    while (cur != nullptr) {
        if (flightId == nullptr || std::strcmp(cur->flight_id, flightId) == 0) {
            int n = cur->queue.size();
            if (n > 0) {
                printedAny = true;
                std::cout << "=== Danh sach cho chuyen bay " << cur->flight_id
                          << " (" << n << " hanh khach) ===\n";
                WaitlistEntry* arr = new WaitlistEntry[n];
                cur->queue.toArray(arr);
                for (int i = 0; i < n; i++) {
                    std::cout << "  #" << arr[i].position
                              << " | Khach: " << arr[i].passenger_id
                              << " | Dang ky luc: " << arr[i].request_time << "\n";
                }
                delete[] arr;
            }
        }
        cur = cur->next;
    }

    if (!printedAny) {
        if (flightId != nullptr) {
            std::cout << "(Khong co danh sach cho cho chuyen bay " << flightId << ")\n";
        } else {
            std::cout << "(Danh sach cho trong)\n";
        }
    }
}

// F2 & F4: Huy ve va tu dong cap ghe cho nguoi dau hang cho cua dung chuyen bay do.
// Time: O(F) de tim hang cho cua chuyen bay; thao tac dequeue/push deu O(1).
// Space: O(1)
BookingResult BookingManager::cancelBookingAndReassign(Flight& flight, Booking& bookingToCancel,
                                                       const char* newBookingId,
                                                       const char* currentTime,
                                                       Booking* outReassignedBooking,
                                                       bool* outWasReassigned) {
    if (outWasReassigned != nullptr) *outWasReassigned = false;

    if (!flight.isValid() || !bookingToCancel.isValid()) return BOOKING_INVALID_DATA;
    if (std::strcmp(bookingToCancel.flight_id, flight.flight_id) != 0) return BOOKING_MISMATCH;
    if (std::strcmp(bookingToCancel.status, "CANCELLED") == 0) return BOOKING_ALREADY_CANCELLED;

    FlightWaitlistNode* node = findFlightWaitlist(flight.flight_id);
    bool hasWaiter = (node != nullptr && !node->queue.isEmpty());

    // Kiem tra du lieu ve moi truoc khi thay doi trang thai de dam bao tinh toan ven
    if (hasWaiter && (newBookingId == nullptr || newBookingId[0] == '\0')) {
        return BOOKING_INVALID_DATA;
    }

    // Cap nhat trang thai ve bi huy
    copyString(bookingToCancel.status, "CANCELLED", sizeof(bookingToCancel.status));

    UndoRecord record;
    record.cancelledBooking = bookingToCancel;

    if (hasWaiter) {
        WaitlistEntry nextInLine = node->queue.getFront();
        node->queue.dequeue(); // O(1)

        Booking newBooking;
        copyString(newBooking.booking_id, newBookingId, sizeof(newBooking.booking_id));
        copyString(newBooking.passenger_id, nextInLine.passenger_id, sizeof(newBooking.passenger_id));
        copyString(newBooking.flight_id, bookingToCancel.flight_id, sizeof(newBooking.flight_id));
        copyString(newBooking.seat, bookingToCancel.seat, sizeof(newBooking.seat));
        copyString(newBooking.status, "BOOKED", sizeof(newBooking.status));
        copyString(newBooking.booking_time, currentTime != nullptr ? currentTime : "",
                   sizeof(newBooking.booking_time));

        if (outReassignedBooking != nullptr) *outReassignedBooking = newBooking;
        if (outWasReassigned != nullptr) *outWasReassigned = true;

        // Ghe duoc chuyen ngay cho khach cho -> available_seats giu nguyen
        record.seatReassigned = true;
        undoStack.push(record); // O(1)
    } else {
        // Khong co khach cho -> tra lai 1 ghe trong cho chuyen bay
        if (flight.available_seats < flight.total_seats) {
            flight.available_seats++;
        }
        record.seatReassigned = false;
        undoStack.push(record); // O(1)
    }

    return BOOKING_OK;
}

// Time: O(1), Space: O(1)
bool BookingManager::hasUndoHistory() const {
    return !undoStack.isEmpty();
}

// Time: O(1), Space: O(1)
int BookingManager::getUndoHistorySize() const {
    return undoStack.size();
}

// Xem ban ghi huy ve gan nhat tren dinh Stack (de module goi tra cuu dung Flight & Booking).
// Time: O(1), Space: O(1)
bool BookingManager::peekLastUndo(UndoRecord& outRecord) const {
    if (undoStack.isEmpty()) return false;
    outRecord = undoStack.top();
    return true;
}

// F7: Hoan tac thao tac huy ve gan nhat (LIFO).
// Time: O(1), Space: O(1)
BookingResult BookingManager::undoLastCancellation(Flight& flight, Booking& targetBooking) {
    if (undoStack.isEmpty()) return BOOKING_UNDO_EMPTY;

    UndoRecord lastRecord = undoStack.top();

    // Rang buoc F7: Khong the Undo neu ghe da duoc cap cho nguoi trong danh sach cho
    if (lastRecord.seatReassigned) {
        return BOOKING_UNDO_DENIED_REASSIGNED;
    }

    if (std::strcmp(targetBooking.booking_id, lastRecord.cancelledBooking.booking_id) != 0 ||
        std::strcmp(flight.flight_id, lastRecord.cancelledBooking.flight_id) != 0) {
        return BOOKING_MISMATCH;
    }

    if (std::strcmp(targetBooking.status, "CANCELLED") != 0) {
        return BOOKING_INVALID_DATA;
    }

    if (flight.available_seats <= 0) {
        return BOOKING_FLIGHT_FULL;
    }

    undoStack.pop(); // O(1)
    copyString(targetBooking.status, "BOOKED", sizeof(targetBooking.status));
    flight.available_seats--;
    return BOOKING_OK;
}
