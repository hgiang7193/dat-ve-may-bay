# Hash Table & Merge Sort —  (F1, F3, F5)

## Tích hợp


```
repo/
├── common/Models.h
├── hash_sort_quan/
│   ├── HashTable.h
│   ├── HashTable.cpp
│   ├── MergeSort.h
│   ├── MergeSort.cpp
│   ├── README.md
│   └── tests/TestHashSort.cpp
└── main.cpp (và các module chung)
```


Không sử dụng STL container hoặc std::sort. Các header thư viện chuẩn được include trực tiếp khi cần; bổ sung <cmath> để kiểm tra giá hữu hạn và <cstddef> cho std::size_t; <iomanip> để căn cột bảng hiển thị.

## F1: quản lý chuyến bay

```cpp
#include "hash_sort_quan/HashTable.h"

FlightHashTable flights;
flights.insert(flight); // flight: Flight đã được kiểm tra ràng buộc
Flight* f = flights.find("VN101");
if (f != nullptr) {
    Flight edited = *f;
    edited.price = 1800000;
    // Có thể sửa route_id, origin, destination, departure_time,
    // total_seats, available_seats sau khi kiểm tra nghiệp vụ.
    bool ok = flights.updateFlight("VN101", edited);
}
flights.remove("VN102");
flights.displayFlights(); // In toan bo danh sach theo thu tu bucket
```

`updateFlight(const char* flightId, const Flight& updated)` trả true nếu sửa thành công. Trả false nếu mã không tồn tại, mã rỗng/null, mã mới không khớp mã cũ, các chuỗi bắt buộc không hợp lệ, giá âm/NaN/vô cực, số ghế không hợp lệ, sân bay đi/đến giống nhau hoặc ngày giờ sai định dạng/lịch. Không thay đổi node, size, capacity hay địa chỉ Flight khi cập nhật; dữ liệu cũ được giữ nguyên nếu kiểm tra thất bại. `updateFlight(const Flight& updated)` là cách viết ngắn, tra cứu theo mã trong updated; muốn bảo vệ khỏi đổi nhầm mã phải dùng overload có mã cũ riêng.

`displayFlights() const` hiển thị toàn bộ chuyến bay (mã chuyến bay, mã tuyến, sân bay đi/đến, giờ khởi hành, giá, tổng ghế, ghế trống). Hàm sao chép dữ liệu bằng toArray() và dùng chung hàm in ở MergeSort; thứ tự là thứ tự duyệt bucket, không tự sắp xếp. Bảng băm không bị thay đổi.

### Kiểm tra khóa ngoại khi tích hợp

Nếu có bảng sân bay và Route thực sự đã được tìm trong Graph:
```cpp
// route: Route được nhóm trưởng/Đức tra cứu từ hệ thống bằng edited.route_id
// airports: AirportHashTable chứa các sân bay đang tồn tại
bool ok = flights.updateFlight("VN101", edited, airports, route);
```

Overload này kiểm tra thêm isValid() của Route, giá cơ bản hữu hạn, mã route và hai đầu tuyến khớp Flight, hai sân bay tồn tại. Nó không tự truy cập Graph hoặc tạo Route. Nếu hệ thống lưu sân bay ở Graph thay vì AirportHashTable, lớp nghiệp vụ phải thực hiện kiểm tra FK ở Graph rồi gọi overload cơ bản.

**Phạm vi nghiệp vụ:** lớp quản lý chung phải kiểm tra tuyến thực sự tồn tại, số vé BOOKED/ghế đang dùng, chính sách sửa hành trình khi đã có vé, xử lý hủy/hoàn tác/danh sách chờ và các ràng buộc liên bảng trước khi gọi update. Hàm update không tự sửa Booking, Route hoặc Queue. Không thay flight_id hoặc khóa chính của bất kỳ phần tử nào qua con trỏ trả về từ find(). Phải đưa một bản sao đã chỉnh sửa vào updateFlight, không sửa dữ liệu đang lưu trước khi gọi. Nếu nhóm muốn đổi mã chính thì cần nghiệp vụ đổi khóa và cập nhật FK riêng.

Các hàm insert/remove/find của HashTable nhận chuỗi C kết thúc bằng '\0'. insert chỉ quản lý tính duy nhất của khóa, không tự xác thực toàn bộ nghiệp vụ. Khi thêm chuyến cần kiểm tra Models.h và FK trong lớp nghiệp vụ.

## F3 và F5

```cpp
BookingHashTable bookings;
// bookings.insert(booking);
lookupBooking(bookings, &flights, "BK001");

int n = flights.getSize();
Flight* arr = new Flight[n];
int copied = flights.toArray(arr, n);  // -1 nếu dung lượng không đủ
if (copied >= 0) {
    SortCriterion criteria[] = {
        {SORT_BY_PRICE, true}, {SORT_BY_DEPARTURE_TIME, true}
    };
    sortFlightsByCriteria(arr, copied, criteria, 2);
    hash_sort_quan::printFlightTable(arr, copied); // In dung thu tu da sap xep
}
delete[] arr;
```

Có thể gọi sortFlightsByPrice(arr,n,ascending) hoặc sortFlightsByDepartTime(arr,n,ascending). Tiêu chí đầu có ưu tiên cao nhất; Merge Sort ổn định chạy từ tiêu chí cuối về đầu. Tính ổn định giữ thứ tự trên mảng đầu vào, không phải thứ tự chèn Hash Table. lookupBooking tra theo booking_id, in dữ liệu vé và chuyến bay nếu tìm được. Hàm `hash_sort_quan::printFlightTable(const Flight* arr, int n)` in mảng theo đúng thứ tự hiện tại, không tự sắp xếp và không thay đổi phần tử. Namespace riêng tránh trùng tên hàm in của FlightManager chung. Hai hàm hiển thị xử lý danh sách rỗng; nhóm trưởng chỉ cần gọi hàm trong menu F1/F5. Cần link cả HashTable.cpp và MergeSort.cpp vì displayFlights() dùng chung hàm in.

## Độ phức tạp và so sánh lý thuyết

Giả sử bản ghi và độ dài mã có giới hạn, phân bố khóa tốt; n là số phần tử, m là bucket, k là số tiêu chí, a là số sân bay.

| Hàm | Trung bình/amortized | Xấu nhất | Bộ nhớ phụ |
|---|---|---|---|
| insert | O(1) amortized | O(n + m) khi rehash | O(1), O(m) lúc rehash |
| find/remove/updateFlight | O(1) trung bình | O(n) | O(1) |
| updateFlight có FK | O(1) trung bình | O(n + a) | O(1) |
| rehash/toArray/clear | O(n + m) | O(n + m) | Rehash O(m); còn lại O(1) ngoài mảng đầu ra |
| displayFlights | O(n + m) | O(n + m) | O(n) |
| printFlightTable | O(n) | O(n) | O(1) |
| Merge Sort | O(n log n) | O(n log n) | O(n) |
| Merge Sort k tiêu chí | O(k n log n) | O(k n log n) | O(n) |

| Tra cứu | Trung bình | Xấu nhất | Điều kiện |
|---|---|---|---|
| Array (linear search) | O(n) | O(n) | Không cần mảng có thứ tự |
| Linked List | O(n) | O(n) | Duyệt node |
| Binary Search | O(log n) | O(log n) | Mảng đã sắp xếp, truy cập ngẫu nhiên O(1) |
| Hash Table chaining | O(1) | O(n) | Phân bố khóa tốt, hệ số tải được kiểm soát |

| Sắp xếp | Tốt nhất | Trung bình | Xấu nhất | Phụ | Ổn định |
|---|---|---|---|---|---|
| Merge Sort hiện tại | O(n log n) | O(n log n) | O(n log n) | O(n) | Có |
| Quick Sort thông thường | O(n log n) | O(n log n) | O(n²) | O(log n) TB; O(n) xấu nhất với đệ quy chuẩn | Thường không |
| Bubble Sort dừng sớm | O(n) | O(n²) | O(n²) | O(1) | Có, nếu chỉ đổi khi lớn hơn |

So sánh trên là lý thuyết, không phải số đo benchmark; Giang phụ trách đo hiệu năng tổng hợp.

## Kiểm thử riêng

Từ thư mục hash_sort_quan/:
```powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic tests/TestHashSort.cpp HashTable.cpp MergeSort.cpp -o test_hash_sort.exe
.\test_hash_sort.exe
```

Không thêm tests/TestHashSort.cpp vào lệnh link main.cpp của nhóm. Test không phụ thuộc FlightCatalog. Sử dụng Models.h đúng như nội dung đã dán trong chat (bản dựng lại dùng để kiểm tra, không đưa vào ZIP và không sửa file nhóm). Kiểm thử gồm sửa các trường dữ liệu, mã chính, giá, số ghế, lịch, FK có ngữ cảnh, xung đột băm, rehash, tra cứu vé, thứ tự giá/giờ và tính ổn định của Merge Sort.

Bổ sung kiểm thử F1/F5: số dòng và thông tin được cập nhật, thứ tự sau sắp xếp, dữ liệu không bị sửa, danh sách rỗng/đầu vào sai, khôi phục định dạng cout.

Kết quả kiểm thử bản bổ sung hiển thị: 61 passed, 0 failed (C++11, -Wall -Wextra -Wpedantic -Werror). ASan/UBSan không phát hiện lỗi trong các ca thử; LeakSanitizer bị tắt do giới hạn môi trường. Chưa build toàn bộ repo F1–F8.
