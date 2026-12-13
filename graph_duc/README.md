# graph_duc - Đồ thị (Danh sách kề), Min-Heap & Dijkstra

Phần việc của **Đức** trong đồ án *Hệ thống đặt vé máy bay* (C++, không dùng STL container).

| Mục | Chức năng | Cấu trúc dữ liệu & Giải thuật |
|-----|-----------|-------------------------------|
| 3.2 | Biểu diễn mạng bay & tìm hành trình rẻ nhất | Đồ thị Danh sách kề + Min-Heap tự cài đặt + Dijkstra |
| F6 | Tìm đường đi có tổng giá vé thấp nhất giữa hai sân bay (có thể nối chuyến) | `Graph`, `MinHeap`, `Dijkstra` |

## Cấu trúc file

```text
graph_duc/
├── Graph.h / Graph.cpp       # Đồ thị có hướng danh sách kề (tối đa 1.000 sân bay)
├── MinHeap.h                 # Hàng đợi ưu tiên tối thiểu tự cài đặt bằng mảng tĩnh
├── Dijkstra.h / Dijkstra.cpp # Thuật toán Dijkstra tìm hành trình rẻ nhất (F6)
├── TestGraph.cpp             # Chương trình kiểm thử độc lập + Benchmark std::chrono
└── README.md
```

## Biên dịch và chạy test

Từ thư mục gốc dự án (`dat-ve-may-bay/`):

```bash
g++ -std=c++11 -O2 -Wall -Wextra graph_duc/TestGraph.cpp graph_duc/Graph.cpp graph_duc/Dijkstra.cpp -o test_graph
./test_graph        # Linux / Mac / Git Bash
.\test_graph.exe    # Windows PowerShell / CMD
```

Hoặc mở terminal trực tiếp trong thư mục `graph_duc/`:

```bash
g++ -std=c++11 -O2 -Wall -Wextra TestGraph.cpp Graph.cpp Dijkstra.cpp -o test_graph
.\test_graph.exe
```

## Độ phức tạp

| Thao tác | Time | Space |
|----------|------|-------|
| `Graph::addAirport` / `getAirportIndex` | O(V) | O(1) |
| `Graph::addRoute` / `addRouteFromModel` | O(V + deg⁺(u)) | O(1) |
| `Graph::exportRoutes` / `displayGraph` / `~Graph` | O(V + E) | O(1) |
| `MinHeap::push` / `pop` | O(log N) | O(1) |
| `MinHeap::peek` / `isEmpty` | O(1) | O(1) |
| `Dijkstra::findCheapestPath` (F6) | O((V + E) log V) | O(V + E) |
