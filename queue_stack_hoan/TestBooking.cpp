#include <iostream>
#include <cstring>
#include "BookingManager.h"
#include "PriorityQueue.h"

// File test doc lap cho module Queue, Stack, PriorityQueue, BookingManager (Muc 3.3: F2, F4, F7)
// Bien dich:
//   g++ -std=c++11 -Wall -Wextra TestBooking.cpp BookingManager.cpp -o test_booking
using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool ok, const char* name) {
    ok ? passed++ : failed++;
    cout << (ok ? "[OK]   " : "[FAIL] ") << name << "\n";
}

static Flight makeFlight(const char* id, const char* route, const char* from, const char* to,
                         const char* time, double price, int total, int avail) {
    Flight f;
    strcpy(f.flight_id, id);
    strcpy(f.route_id, route);
    strcpy(f.origin, from);
    strcpy(f.destination, to);
    strcpy(f.departure_time, time);
    f.price = price;
    f.total_seats = total;
    f.available_seats = avail;
    return f;
}

static Booking makeBooking(const char* id, const char* pax, const char* flight,
                           const char* seat, const char* status, const char* time) {
    Booking b;
    strcpy(b.booking_id, id);
    strcpy(b.passenger_id, pax);
    strcpy(b.flight_id, flight);
    strcpy(b.seat, seat);
    strcpy(b.status, status);
    strcpy(b.booking_time, time);
    return b;
}

static bool higherWaitPriority(const WaitlistEntry& a, const WaitlistEntry& b) {
    return a.position < b.position;
}

int main() {
    // ===================== 1. Test Queue, Stack, PriorityQueue =====================
    cout << "--- 1. Cau truc du lieu Queue / Stack / PriorityQueue ---\n";
    MyQueue<int> q;
    check(q.isEmpty() && q.size() == 0, "Queue ban dau rong");
    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);
    check(q.size() == 3 && q.getFront() == 10, "Queue enqueue FIFO");
    q.dequeue();
    check(q.size() == 2 && q.getFront() == 20, "Queue dequeue dung thu tu");

    MyStack<int> st;
    check(st.isEmpty() && st.size() == 0, "Stack ban dau rong");
    st.push(1);
    st.push(2);
    st.push(3);
    check(st.size() == 3 && st.top() == 3, "Stack push LIFO");
    st.pop();
    check(st.size() == 2 && st.top() == 2, "Stack pop dung thu tu");

    MyPriorityQueue<WaitlistEntry> pq(higherWaitPriority);
    WaitlistEntry w1, w2, w3;
    strcpy(w1.flight_id, "VJ201"); strcpy(w1.passenger_id, "PAX007"); w1.position = 3;
    strcpy(w2.flight_id, "VJ201"); strcpy(w2.passenger_id, "PAX005"); w2.position = 1;
    strcpy(w3.flight_id, "VJ201"); strcpy(w3.passenger_id, "PAX006"); w3.position = 2;
    pq.enqueue(w1);
    pq.enqueue(w2);
    pq.enqueue(w3);
    check(pq.size() == 3 && strcmp(pq.getFront().passenger_id, "PAX005") == 0,
          "PriorityQueue sap xep dung theo comparator");

    // ===================== 2. Test Dat ve (F2) =====================
    cout << "\n--- 2. Dat ve (F2) ---\n";
    BookingManager bm;
    Flight vn101 = makeFlight("VN101", "RT001", "HAN", "SGN", "2026-11-20 08:00", 1550000, 180, 120);
    Flight vj201 = makeFlight("VJ201", "RT003", "HAN", "DAD", "2026-11-20 07:15", 850000, 150, 0);

    Booking existing[2] = {
        makeBooking("BK001", "PAX001", "VN101", "01A", "BOOKED", "2026-11-15 08:30"),
        makeBooking("BK003", "PAX003", "VJ201", "12A", "BOOKED", "2026-11-15 09:00")
    };

    Booking bkNew = makeBooking("BK002", "PAX002", "VN101", "01B", "BOOKED", "2026-11-15 08:35");
    check(bm.bookTicket(vn101, bkNew, existing, 2) == BOOKING_OK && vn101.available_seats == 119,
          "Dat ve thanh cong va giam available_seats");

    Booking bkDupSeat = makeBooking("BK099", "PAX009", "VN101", "01A", "BOOKED", "2026-11-15 08:40");
    check(bm.bookTicket(vn101, bkDupSeat, existing, 2) == BOOKING_DUPLICATE && vn101.available_seats == 119,
          "Tu choi trung ghe (flight_id, seat)");

    Booking bkFull = makeBooking("BK010", "PAX005", "VJ201", "12C", "BOOKED", "2026-11-15 10:20");
    check(bm.bookTicket(vj201, bkFull, existing, 2, false) == BOOKING_FLIGHT_FULL,
          "Chuyen het ghe (autoWaitlist=false) -> FLIGHT_FULL");

    WaitlistEntry autoEntry;
    check(bm.bookTicket(vj201, bkFull, existing, 2, true, &autoEntry) == BOOKING_ADDED_TO_WAITLIST
          && strcmp(autoEntry.passenger_id, "PAX005") == 0 && autoEntry.position == 1,
          "Chuyen het ghe (autoWaitlist=true) -> tu dong them vao danh sach cho VJ201");

    // ===================== 3. Test Danh sach cho tach rieng theo chuyen bay (F4) =====================
    cout << "\n--- 3. Danh sach cho tach theo tung chuyen bay (F4) ---\n";
    check(bm.addToWaitingList("VJ201", "PAX005", "2026-11-15 10:22") == BOOKING_DUPLICATE,
          "Tu choi them trung (VJ201, PAX005) vao hang cho");
    check(bm.addToWaitingList("VJ201", "PAX006", "2026-11-15 10:25") == BOOKING_OK,
          "Them PAX006 vao hang cho VJ201");
    check(bm.addToWaitingList("VN401", "PAX008", "2026-11-15 11:00") == BOOKING_OK,
          "Them PAX008 vao hang cho VN401 (position rieng = 1)");
    check(bm.addToWaitingList("", "PAX009", "2026-11-15 11:05") == BOOKING_INVALID_DATA,
          "Du lieu rong -> INVALID_DATA");

    check(bm.getWaitlistSize("VJ201") == 2 && bm.getWaitlistSize("VN401") == 1
          && bm.getTotalWaitlistCount() == 3,
          "Dem dung so luong hang cho rieng tung chuyen bay");

    WaitlistEntry vn401Front;
    check(bm.peekNextWaitlist("VN401", vn401Front)
          && strcmp(vn401Front.passenger_id, "PAX008") == 0 && vn401Front.position == 1,
          "Vi tri cho cua VN401 bat dau tu 1 doc lap voi VJ201");

    bm.displayWaitlist();

    // ===================== 4. Test Huy ve & Cap ghe tu dong + Undo (F2, F4, F7) =====================
    cout << "\n--- 4. Huy ve, Cap ghe tu dong & Hoan tac (Undo) ---\n";

    // Case A: Huy ve tren chuyen VN101 (KHONG co nguoi cho) -> cho phep Undo
    Booking bkVN101 = existing[0]; // BK001, VN101, 01A
    bool reassigned = false;
    check(bm.cancelBookingAndReassign(vn101, bkVN101, "BK900", "2026-11-16 09:00", nullptr, &reassigned) == BOOKING_OK
          && strcmp(bkVN101.status, "CANCELLED") == 0
          && !reassigned
          && vn101.available_seats == 120,
          "Huy ve VN101 (khong co khach cho): tang available_seats, khong cap ghe cho khach VJ201/VN401");

    check(bm.cancelBookingAndReassign(vn101, bkVN101, "BK901", "2026-11-16 09:01") == BOOKING_ALREADY_CANCELLED,
          "Huy lai ve da huy -> ALREADY_CANCELLED");

    UndoRecord peekRec;
    check(bm.peekLastUndo(peekRec)
          && strcmp(peekRec.cancelledBooking.booking_id, "BK001") == 0
          && !peekRec.seatReassigned,
          "peekLastUndo tra ve dung BK001");

    check(bm.undoLastCancellation(vn101, bkVN101) == BOOKING_OK
          && strcmp(bkVN101.status, "BOOKED") == 0
          && vn101.available_seats == 119
          && !bm.hasUndoHistory(),
          "Undo thanh cong BK001: khoi phuc status=BOOKED va giam available_seats");

    check(bm.undoLastCancellation(vn101, bkVN101) == BOOKING_UNDO_EMPTY,
          "Undo khi Stack rong -> UNDO_EMPTY");

    // Case B: Huy ve tren chuyen VJ201 (CO khach cho) -> tu dong cap ghe & TU CHOI Undo
    Booking bkVJ201 = existing[1]; // BK003, VJ201, 12A
    Booking newBk;
    check(bm.cancelBookingAndReassign(vj201, bkVJ201, "BK050", "2026-11-16 09:30", &newBk, &reassigned) == BOOKING_OK
          && strcmp(bkVJ201.status, "CANCELLED") == 0
          && reassigned
          && strcmp(newBk.booking_id, "BK050") == 0
          && strcmp(newBk.passenger_id, "PAX005") == 0
          && strcmp(newBk.flight_id, "VJ201") == 0
          && strcmp(newBk.seat, "12A") == 0
          && strcmp(newBk.status, "BOOKED") == 0
          && vj201.available_seats == 0
          && bm.getWaitlistSize("VJ201") == 1
          && bm.getWaitlistSize("VN401") == 1,
          "Huy ve VJ201: cap dung ghe 12A cho PAX005 (nguoi dau VJ201), giu nguyen hang cho VN401");

    check(bm.undoLastCancellation(vj201, bkVJ201) == BOOKING_UNDO_DENIED_REASSIGNED
          && strcmp(bkVJ201.status, "CANCELLED") == 0,
          "Tu choi Undo khi ghe da duoc cap cho nguoi trong danh sach cho (F7)");

    // ===================== 5. Test Export Waitlist (cho File I/O) =====================
    cout << "\n--- 5. Xuat & Nap danh sach cho (ho tro File I/O) ---\n";
    int totalW = bm.getTotalWaitlistCount();
    WaitlistEntry* exported = new WaitlistEntry[totalW];
    int exportedCount = bm.exportWaitlist(exported);
    check(exportedCount == 2 && totalW == 2, "exportWaitlist tra ve dung 2 ban ghi con lai");

    BookingManager bm2;
    bool loadedAll = true;
    for (int i = 0; i < exportedCount; i++) {
        loadedAll = (bm2.loadWaitlistEntry(exported[i]) == BOOKING_OK) && loadedAll;
    }
    check(loadedAll && bm2.getWaitlistSize("VJ201") == 1 && bm2.getWaitlistSize("VN401") == 1,
          "loadWaitlistEntry nap lai dung danh sach cho");
    delete[] exported;

    // Kiem tra nextPosition sau khi load (VJ201 da co pos=2 -> tiep theo phai la 3)
    WaitlistEntry afterLoad;
    check(bm2.addToWaitingList("VJ201", "PAX099", "2026-11-16 10:00", &afterLoad) == BOOKING_OK
          && afterLoad.position == 3,
          "Dong bo nextPosition sau khi loadWaitlistEntry");

    // F4: VIP first, then request time and registration number.
    BookingManager priority;
    WaitlistEntry regular, vip, secondVip, first;
    check(priority.addToWaitingList("VJ201", "A", "2026-11-20 09:00", &regular) == BOOKING_OK
          && !regular.is_vip, "Regular passenger by default");
    check(priority.addToWaitingList("VJ201", "B", "2026-11-20 09:30", &vip, true) == BOOKING_OK
          && vip.is_vip && vip.position == 2, "VIP keeps registration number");
    check(priority.waitlistRank("VJ201", "B") == 1 && priority.waitlistRank("VJ201", "A") == 2,
          "VIP goes ahead of earlier regular passenger");
    check(priority.addToWaitingList("VJ201", "C", "2026-11-20 09:30", &secondVip, true) == BOOKING_OK
          && priority.waitlistRank("VJ201", "C") == 2, "Same-minute VIP tie");
    check(priority.addToWaitingList("VJ201", "A", "2026-11-20 09:31", nullptr, true)
          == BOOKING_DUPLICATE, "Changing tier cannot duplicate an entry");
    BookingManager restored;
    check(restored.loadWaitlistEntry(secondVip) == BOOKING_OK &&
          restored.loadWaitlistEntry(vip) == BOOKING_OK && restored.peekNextWaitlist("VJ201", first)
          && !strcmp(first.passenger_id, "B"), "Reload reverse order preserves priority");
    WaitlistEntry conflict = vip;
    strcpy(conflict.passenger_id, "D");
    check(restored.loadWaitlistEntry(conflict) == BOOKING_DUPLICATE, "Reject reused registration number");
    check(restored.addToWaitingList("VJ201", "D", "2026-11-20 08:00", nullptr, true) == BOOKING_OK
          && restored.waitlistRank("VJ201", "D") == 1, "Earlier request time wins within VIP");
    Flight full = makeFlight("VJ201","RT003","HAN","DAD","2026-11-20 07:15",850000,1,0);
    Booking occupied = makeBooking("OLD","X","VJ201","1A","BOOKED","2026-11-15 08:00");
    Booking replacement;
    check(priority.cancelBookingAndReassign(full, occupied, "NEW", "2026-11-20 10:00", &replacement)
          == BOOKING_OK && !strcmp(replacement.passenger_id,"B") && !strcmp(replacement.seat,"1A")
          && full.available_seats == 0, "Reassign exact seat to first VIP");
    check(priority.peekNextWaitlist("VJ201", first) && !strcmp(first.passenger_id,"C"),
          "Next VIP now at front");
    Booking request = makeBooking("REQ","D","VJ201","1A","BOOKED","2026-11-20 11:00");
    request.seat[0] = '\0';
    check(priority.bookTicket(full, request, &replacement, 1, true, nullptr, true)
          == BOOKING_ADDED_TO_WAITLIST, "Full flight does not require a free seat");
    strcpy(request.seat, "1A");
    BookingManager direct;
    full.total_seats = 3;
    full.available_seats = 2;
    check(direct.cancelBookingAndReassign(full, replacement, "NEXT", "2026-11-20 11:00")
          == BOOKING_OK && direct.bookTicket(full, request) == BOOKING_OK, "Direct resale");
    check(direct.undoLastCancellation(full, replacement) == BOOKING_UNDO_DENIED_REASSIGNED
          && !strcmp(replacement.status, "CANCELLED") && full.available_seats == 2
          && direct.hasUndoHistory(), "Direct resale blocks undo without popping");

    cout << "\nKet qua: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
