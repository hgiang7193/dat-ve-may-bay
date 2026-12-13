# fileio_giang - Lưu trữ dữ liệu (Text/CSV & Binary) & Benchmark

Phần việc của **Giang** trong đồ án *Hệ thống đặt vé máy bay* (C++, không dùng STL container).

| Mục | Chức năng | Kỹ thuật áp dụng |
|-----|-----------|------------------|
| 3.4.2 | So sánh & cài đặt lưu trữ dữ liệu Text/CSV so với Binary | `FileIO.h` / `FileIO.cpp` hỗ trợ đầy đủ 6 bảng trong `common/Models.h` |
| F8 | Lưu dữ liệu khi thoát, khôi phục khi khởi động, xử lý ngoại lệ file hỏng | `FileIOResult`, `BinaryHeader` (magic + recordSize + recordCount), `isValid()` |
| Chương 5 | Sinh dữ liệu mẫu quy mô lớn & đo hiệu năng | Bộ sinh LCG seed cố định + `std::chrono::high_resolution_clock` |

## Cấu trúc file

```text
fileio_giang/
├── FileIO.h / FileIO.cpp   # Đọc/ghi CSV & Binary cho 6 bảng (Airport, Route, Flight, Passenger, Booking, WaitlistEntry)
├── Benchmark.cpp           # Unit tests + Edge cases + Benchmark 10k / 50k / 100k bản ghi
└── README.md
```

## Biên dịch và chạy test / benchmark

Từ thư mục gốc dự án (`dat-ve-may-bay/`):

```bash
g++ -std=c++11 -O2 -Wall -Wextra fileio_giang/Benchmark.cpp fileio_giang/FileIO.cpp -o benchmark_io
./benchmark_io        # Linux / Mac / Git Bash
.\benchmark_io.exe    # Windows PowerShell / CMD
```

Hoặc mở terminal trực tiếp trong thư mục `fileio_giang/`:

```bash
g++ -std=c++11 -O2 -Wall -Wextra Benchmark.cpp FileIO.cpp -o benchmark_io
.\benchmark_io.exe
```

## Định dạng file Binary

Mỗi file `.bin` gồm `BinaryHeader` 12 byte (`magic[4]`, `recordSize`, `recordCount`) theo sau bởi mảng liên tiếp `recordCount` bản ghi struct:

| Bảng | Struct | Mã `magic` |
|------|--------|------------|
| Sân bay | `Airport` | `"AIRP"` |
| Tuyến bay | `Route` | `"ROUT"` |
| Chuyến bay | `Flight` | `"FLGT"` |
| Hành khách | `Passenger` | `"PAXN"` |
| Đặt chỗ / Vé | `Booking` | `"BOOK"` |
| Danh sách chờ | `WaitlistEntry` | `"WAIT"` |

## Độ phức tạp

Ký hiệu: $n$ = số bản ghi, $L$ = độ dài trung bình mỗi dòng CSV.

| Thao tác | Time | Space |
|----------|------|-------|
| `load*CSV` / `save*CSV` | O(n · L) | O(1) |
| `load*Binary` / `save*Binary` | O(n) (bulk I/O) | O(1) |
| `countCSVRows` | O(FileSize) | O(1) |
| `getBinaryRecordCount` / `getFileSize` | O(1) | O(1) |
