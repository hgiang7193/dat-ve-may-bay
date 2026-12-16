#include "../HashTable.h"
#include "../MergeSort.h"
#include <cstring>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

static int passed = 0, failed = 0;
static void check(bool ok, const char* name) {
    if (ok) ++passed;
    else ++failed;
    std::cout << (ok ? "[OK] " : "[FAIL] ") << name << '\n';
}
static Flight makeFlight(const char* id, double price = 1000) {
    Flight f;
    std::strcpy(f.flight_id, id);
    std::strcpy(f.route_id, "RT001");
    std::strcpy(f.origin, "HAN");
    std::strcpy(f.destination, "SGN");
    std::strcpy(f.departure_time, "2026-12-20 08:00");
    f.total_seats = 100;
    f.available_seats = 80;
    f.price = price;
    return f;
}
static bool sameFlight(const Flight& a, const Flight& b) {
    return std::strcmp(a.flight_id,b.flight_id)==0 &&
        std::strcmp(a.route_id,b.route_id)==0 &&
        std::strcmp(a.origin,b.origin)==0 &&
        std::strcmp(a.destination,b.destination)==0 &&
        std::strcmp(a.departure_time,b.departure_time)==0 &&
        a.price==b.price && a.total_seats==b.total_seats &&
        a.available_seats==b.available_seats;
}
int main() {
    FlightHashTable flights(8);
    Flight first = makeFlight("VN101");
    check(flights.insert(first), "Insert flight");
    check(flights.insert(makeFlight("VN110")), "Insert collision");
    check(hashString("VN101")%8==hashString("VN110")%8 &&
          flights.find("VN101") && flights.find("VN110"), "Both collision nodes found");
    check(!flights.insert(first), "Reject duplicate");
    Flight* address = flights.find("VN101");
    int size = flights.getSize(), cap = flights.getCapacity();
    Flight edited = first;
    edited.price = 1500;
    edited.total_seats = 120; edited.available_seats = 100;
    std::strcpy(edited.route_id,"RT002");
    std::strcpy(edited.destination,"DAD");
    std::strcpy(edited.departure_time,"2028-02-29 22:59");
    check(flights.updateFlight("VN101", edited) && sameFlight(*address,edited), "Update all non-key fields including leap date");
    check(flights.find("VN101")==address && flights.getSize()==size &&
          flights.getCapacity()==cap && flights.find("VN110"), "Update preserves node, size, capacity and collision chain");
    check(!flights.updateFlight("NOPE", makeFlight("NOPE")), "Reject missing flight");
    check(!flights.updateFlight(nullptr, edited), "Reject null key");
    check(!flights.updateFlight("", edited), "Reject empty key");
    Flight invalid = edited;
    std::strcpy(invalid.flight_id,"VN110");
    check(!flights.updateFlight("VN101",invalid), "Reject changed key even if target exists");
    invalid=edited; invalid.price=-1;
    check(!flights.updateFlight("VN101",invalid), "Reject negative price");
    invalid=edited; invalid.price=std::numeric_limits<double>::infinity();
    check(!flights.updateFlight("VN101",invalid), "Reject infinite price");
    invalid=edited; invalid.price=std::numeric_limits<double>::quiet_NaN();
    check(!flights.updateFlight("VN101",invalid), "Reject NaN price");
    invalid=edited; invalid.total_seats=0;
    check(!flights.updateFlight("VN101",invalid), "Reject zero total seats");
    invalid=edited; invalid.available_seats=-1;
    check(!flights.updateFlight("VN101",invalid), "Reject negative available seats");
    invalid=edited; invalid.available_seats=121;
    check(!flights.updateFlight("VN101",invalid), "Reject available > total");
    invalid=edited; invalid.route_id[0]='\0';
    check(!flights.updateFlight("VN101",invalid), "Reject empty route ID");
    invalid=edited; invalid.origin[0]='\0';
    check(!flights.updateFlight("VN101",invalid), "Reject empty origin");
    invalid=edited; invalid.destination[0]='\0';
    check(!flights.updateFlight("VN101",invalid), "Reject empty destination");
    invalid=edited; std::strcpy(invalid.destination,invalid.origin);
    check(!flights.updateFlight("VN101",invalid), "Reject identical airports");
    invalid=edited; std::memset(invalid.departure_time,'X',sizeof invalid.departure_time);
    check(!flights.updateFlight("VN101",invalid), "Reject nonterminated date");
    invalid=edited; std::memset(invalid.flight_id,'X',sizeof invalid.flight_id);
    check(!flights.updateFlight(invalid), "Reject nonterminated flight ID");
    const char* badTimes[] = {"2026-02-29 08:00","1900-02-29 08:00","2026-04-31 08:00",
        "2026-13-01 08:00","2026-01-00 08:00","2026-01-01 24:00","2026-01-01 08:60",
        "2026/01/01 08:00","2026-01-01 8:00","0000-01-01 08:00"};
    for (const char* t : badTimes) {
        invalid=edited; std::strcpy(invalid.departure_time,t);
        check(!flights.updateFlight("VN101",invalid), t);
    }
    check(sameFlight(*address,edited), "All rejected updates preserve old data");
    AirportHashTable airports;
    Airport a;
    std::strcpy(a.airport_id,"HAN"); airports.insert(a);
    std::strcpy(a.airport_id,"DAD"); airports.insert(a);
    Route route;
    std::strcpy(route.route_id,"RT002");
    std::strcpy(route.origin,"HAN");
    std::strcpy(route.destination,"DAD");
    route.base_price=500;
    Flight checked = edited; checked.price=2000;
    check(flights.updateFlight("VN101",checked,airports,route), "Update with supplied route and both airports");
    invalid=checked; std::strcpy(invalid.route_id,"RT999");
    check(!flights.updateFlight("VN101",invalid,airports,route), "Reject wrong route reference");
    invalid=checked; std::strcpy(invalid.destination,"SGN");
    check(!flights.updateFlight("VN101",invalid,airports,route), "Reject route endpoints mismatch");
    airports.remove("DAD");
    check(!flights.updateFlight("VN101",edited,airports,route) && sameFlight(*address,checked), "Reject missing airport; preserve old data");
    check(flights.updateFlight(edited) && sameFlight(*address,edited), "Convenience overload");
    Flight boundary = edited;
    boundary.price = 0; boundary.available_seats = 0;
    check(flights.updateFlight("VN101",boundary), "Accept zero price and sold-out flight");
    boundary.available_seats = boundary.total_seats;
    check(flights.updateFlight("VN101",boundary), "Accept all seats available");
    check(flights.updateFlight("VN101",edited), "Restore baseline for F3/F5");
    const char* more[]={"VN102","VN103","VN104","VN105","VN106"};
    for(const char* id:more) flights.insert(makeFlight(id));
    check(flights.getCapacity()==16 && flights.find("VN101")==address &&
          sameFlight(*address,edited) && flights.getSize()==7, "Rehash after updating flight");
    check(!flights.remove(nullptr) && flights.find(nullptr)==nullptr && !flights.insert(Flight()), "Reject invalid keys");
    Flight arr[7];
    check(flights.toArray(arr,6)==-1 && flights.toArray(nullptr)==-1 &&
          flights.toArray(arr,7)==7, "Safe array extraction");
    sortFlightsByPrice(arr,7);
    check(isSortedFlights(arr,7,compareByPriceAsc), "F5 sort updated prices");
    sortFlightsByPrice(arr,7,false);
    check(isSortedFlights(arr,7,compareByPriceDesc), "F5 descending prices");
    sortFlightsByDepartTime(arr,7);
    check(isSortedFlights(arr,7,compareByDepartTimeAsc), "F5 sort times ascending");
    sortFlightsByDepartTime(arr,7,false);
    check(isSortedFlights(arr,7,compareByDepartTimeDesc), "F5 sort times descending");
    Flight ties[]={makeFlight("A",500),makeFlight("B",100),makeFlight("C",500)};
    sortFlightsByPrice(ties,3);
    check(std::strcmp(ties[0].flight_id,"B")==0 && std::strcmp(ties[1].flight_id,"A")==0 &&
          std::strcmp(ties[2].flight_id,"C")==0, "Stable merge for equal prices");
    std::strcpy(ties[1].departure_time,"2026-12-20 09:00");
    SortCriterion criteria[]={{SORT_BY_PRICE,true},{SORT_BY_DEPARTURE_TIME,true}};
    sortFlightsByCriteria(ties,3,criteria,2);
    check(std::strcmp(ties[0].flight_id,"B")==0 && std::strcmp(ties[1].flight_id,"C")==0 &&
          std::strcmp(ties[2].flight_id,"A")==0, "Multi-criteria priority");
    check(!isSortedFlights(nullptr,2,compareByPriceAsc) && isSortedFlights(nullptr,0,compareByPriceAsc), "Sorted check handles empty/null");
    // Kiem thu hien thi F1/F5, bao gom thu tu va khong sua du lieu.
    std::ostringstream capture;
    std::streambuf* oldBuffer = std::cout.rdbuf(capture.rdbuf());
    const FlightHashTable& readOnly = flights;
    readOnly.displayFlights();
    std::cout.rdbuf(oldBuffer);
    std::string displayed = capture.str();
    bool allRows = displayed.find("DANH SACH CHUYEN BAY (7)") != std::string::npos &&
                   displayed.find("VN101") != std::string::npos &&
                   displayed.find("VN110") != std::string::npos &&
                   displayed.find("1500.00") != std::string::npos &&
                   displayed.find("2028-02-29 22:59") != std::string::npos;
    for (const char* id : more) allRows = allRows && displayed.find(id) != std::string::npos;
    check(allRows, "F1 displays all seven flights including updated fields");
    check(flights.getSize()==7 && flights.find("VN101")==address &&
          sameFlight(*address,edited), "F1 display does not mutate hash table");

    Flight sorted[] = {makeFlight("FIVE3",900), makeFlight("FIVE1",100), makeFlight("FIVE2",500)};
    sortFlightsByPrice(sorted,3);
    capture.str(""); capture.clear();
    oldBuffer = std::cout.rdbuf(capture.rdbuf());
    std::cout << std::hex << std::left;
    std::cout.precision(4); std::cout.fill('*');
    std::ios::fmtflags flags = std::cout.flags();
    hash_sort_quan::printFlightTable(sorted,3);
    bool formatRestored = std::cout.flags()==flags &&
                          std::cout.precision()==4 && std::cout.fill()=='*';
    std::cout << std::dec << std::right;
    std::cout.precision(6); std::cout.fill(' ');
    std::cout.rdbuf(oldBuffer);
    displayed = capture.str();
    std::size_t p1=displayed.find("FIVE1"), p2=displayed.find("FIVE2"), p3=displayed.find("FIVE3");
    check(p1!=std::string::npos && p2!=std::string::npos &&
          p3!=std::string::npos && p1<p2 && p2<p3, "F5 prints already sorted array in correct order");
    check(std::strcmp(sorted[0].flight_id,"FIVE1")==0 &&
          std::strcmp(sorted[1].flight_id,"FIVE2")==0 &&
          std::strcmp(sorted[2].flight_id,"FIVE3")==0 &&
          sorted[0].price==100 && sorted[1].price==500 && sorted[2].price==900, "F5 display leaves array unchanged");
    check(formatRestored, "Display restores cout formatting");
    capture.str(""); capture.clear();
    oldBuffer = std::cout.rdbuf(capture.rdbuf());
    FlightHashTable empty;
    empty.displayFlights();
    hash_sort_quan::printFlightTable(nullptr,0);
    hash_sort_quan::printFlightTable(nullptr,2);
    hash_sort_quan::printFlightTable(sorted,-1);
    std::cout.rdbuf(oldBuffer);
    displayed = capture.str();
    check(displayed=="Khong co chuyen bay.\nKhong co chuyen bay.\nDanh sach chuyen bay khong hop le.\nDanh sach chuyen bay khong hop le.\n",
          "Display handles empty lists and invalid inputs");
    std::cout << "\n--- Mau hien thi F1 ---\n";
    flights.displayFlights();
    std::cout << "\n--- Mau hien thi F5 (gia tang dan) ---\n";
    hash_sort_quan::printFlightTable(sorted,3);
    BookingHashTable bookings;
    Booking b;
    std::strcpy(b.booking_id,"BK001"); std::strcpy(b.passenger_id,"PAX001");
    std::strcpy(b.flight_id,"VN101"); std::strcpy(b.seat,"12A");
    check(bookings.insert(b) && lookupBooking(bookings,&flights,"BK001"), "F3 booking lookup links to updated flight");
    check(!lookupBooking(bookings,&flights,"NOPE") && !lookupBooking(bookings,&flights,nullptr), "F3 handles missing and null booking");
    check(flights.remove("VN110") && flights.find("VN110")==nullptr && flights.find("VN101"), "Remove collision node");
    flights.clear();
    check(flights.getSize()==0 && flights.find("VN101")==nullptr && flights.toArray(nullptr,0)==0, "Clear table");
    std::cout << "Result: " << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
