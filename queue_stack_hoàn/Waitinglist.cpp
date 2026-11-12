#include <iostream>
#include <string>
#include "Queue.h"
#include "PriorityQueue.h" // Nhúng thêm file Hàng đợi ưu tiên vừa tách riêng
#include "Stack.h"

using namespace std;

// ============================================================================
// 1. Cấu trúc dữ liệu giả lập (Sẽ được thay thế bằng cấu trúc chuẩn của nhóm ở Tuần 3)
// ============================================================================
struct HanhKhach {
    string maHanhKhach;
    string tenHanhKhach;
    string soGhe;
    bool laKhachVIP; // Thuộc tính bắt buộc để MyPriorityQueue so sánh độ ưu tiên
};

// Cấu trúc lưu vết để làm tính năng Hoàn tác (Undo)
struct HanhDong {
    string loaiHanhDong; // Ví dụ: "DAT_VE" (Đặt vé) hoặc "HUY_VE" (Hủy vé)
    HanhKhach thongTinKhach;
    string maChuyenBay;
};

// ============================================================================
// 2. Khai báo các công cụ lưu trữ (Sử dụng Template từ các file .h của Hoàn)
// ============================================================================
// Danh sách chờ của một chuyến bay (Sử dụng Hàng đợi ưu tiên, khách VIP tự động lên đầu)
MyPriorityQueue<HanhKhach> danhsachChoChuyenBay;

// Ngăn xếp lưu lịch sử các thao tác của hệ thống để Undo
MyStack<HanhDong> lichSuHeThong;


// ============================================================================
// 3. Các hàm logic xử lý thực tế (Phần việc cốt lõi của Hoàn)
// ============================================================================

// Tính năng 1: Thêm hành khách vào danh sách chờ khi chuyến bay đã hết chỗ 
// Độ phức tạp thời gian: O(N) do MyPriorityQueue phải duyệt tìm vị trí chèn khách VIP thích hợp
void themVaoDanhSachCho(string maKH, string tenKH, bool laVIP) {
    HanhKhach khachMoi;
    khachMoi.maHanhKhach = maKH;
    khachMoi.tenHanhKhach = tenKH;
    khachMoi.soGhe = "Chua co"; // Đang ở danh sách chờ nên chưa có ghế
    khachMoi.laKhachVIP = laVIP;

    danhsachChoChuyenBay.enqueue(khachMoi);
    
    cout << "[HONG VE] Da them hanh khach " << tenKH 
         << (laVIP ? " (VIP)" : " (Thuong)") 
         << " vao danh sach cho cua chuyen bay.\n";
}

// Tính năng 2: Xử lý khi có người hủy vé -> Tự động bốc người ở danh sách chờ lên cấp ghế
// Độ phức tạp thời gian: O(1) do lấy phần tử ở đầu hàng đợi và đẩy vào đỉnh Stack đều tốn chi phí cố định
void xulyHuyVeVaCapGhe(HanhKhach khachHuy, string maChuyenBay) {
    cout << "\n--- HE THONG XU LY HUY VE ---\n";
    cout << "Hanh khach " << khachHuy.tenHanhKhach << " da huy ve chuyen bay " << maChuyenBay << ".\n";

    // 1. Lưu hành động hủy vé này vào Stack để nếu bấm lỡ tay có thể Undo lại được
    HanhDong hdHuy;
    hdHuy.loaiHanhDong = "HUY_VE";
    hdHuy.thongTinKhach = khachHuy;
    hdHuy.maChuyenBay = maChuyenBay;
    lichSuHeThong.push(hdHuy);

    // 2. Kiểm tra xem danh sách chờ có ai không để đôn lên thế chỗ
    if (!danhsachChoChuyenBay.isEmpty()) {
        HanhKhach khachDuocCapGhe = danhsachChoChuyenBay.getFront();
        danhsachChoChuyenBay.dequeue(); // Xóa khỏi danh sách chờ

        khachDuocCapGhe.soGhe = khachHuy.soGhe; // Nhượng lại số ghế của người vừa hủy

        cout << "=> [DA CAP GHE] Danh sach cho da tu dong doc va cap ghe " << khachDuocCapGhe.soGhe 
             << " cho hanh khach tiep theo: " << khachDuocCapGhe.tenHanhKhach 
             << (khachDuocCapGhe.laKhachVIP ? " (VIP)" : " (Thuong)") << "\n";

        // Lưu tiếp hành động tự động đặt vé này vào Stack
        HanhDong hdDatMoi;
        hdDatMoi.loaiHanhDong = "DAT_VE";
        hdDatMoi.thongTinKhach = khachDuocCapGhe;
        hdDatMoi.maChuyenBay = maChuyenBay;
        lichSuHeThong.push(hdDatMoi);
    } else {
        cout << "=> Danh sach cho trong. Ghe " << khachHuy.soGhe << " hien tai dang trong.\n";
    }
}

// Tính năng 3: Hoàn tác thao tác cuối cùng (Undo)
// Độ phức tạp thời gian: O(1) do thao tác trực tiếp trên đỉnh Stack
void thucHienUndo() {
    cout << "\n--- HE THONG THUC HIEN UNDO (HOAN TAC) ---\n";
    if (lichSuHeThong.isEmpty()) {
        cout << "[LOI] Khong co hanh dong nao trong lich su de hoan tac!\n";
        return;
    }

    // Lấy hành động cuối cùng ra xem là gì
    HanhDong hanhDongCuoi = lichSuHeThong.top();
    lichSuHeThong.pop(); // Xóa khỏi Stack lịch sử

    if (hanhDongCuoi.loaiHanhDong == "DAT_VE") {
        cout << "=> [UNDO DAT VE]: Da thu hoi ve cua hanh khach " << hanhDongCuoi.thongTinKhach.tenHanhKhach 
             << " o ghe " << hanhDongCuoi.thongTinKhach.soGhe << ". Day hanh khach nay tro lai danh sach cho.\n";
        
        // Đảo ngược của ĐẶT VÉ là bắt người đó quay lại hàng chờ ưu tiên
        danhsachChoChuyenBay.enqueue(hanhDongCuoi.thongTinKhach);
    } 
    else if (hanhDongCuoi.loaiHanhDong == "HUY_VE") {
        cout << "=> [UNDO HUY VE]: Da phuc hoi ve cho hanh khach " << hanhDongCuoi.thongTinKhach.tenHanhKhach 
             << " o chuyen bay " << hanhDongCuoi.maChuyenBay << " (Ghe: " << hanhDongCuoi.thongTinKhach.soGhe << ").\n";
    }
}

// ============================================================================
// 4. Hàm main Menu tương tác nhập tay bằng bàn phím để Hoàn tự kiểm tra
// ============================================================================
int main() {
    int luaChon;
    do {
        cout << "\n=========================================\n";
        cout << "   MENU QUAN LY DANH SACH CHO & UNDO\n";
        cout << "=========================================\n";
        cout << "1. Them hanh khach vao danh sach cho\n";
        cout << "2. Gia lap hanh khach huy ve (Tu dong cap ghe)\n";
        cout << "3. Bam hoan tac thao tac cuoi (Undo)\n";
        cout << "0. Thoat chuong trinh\n";
        cout << "Nhap lua chon cua ban: ";
        cin >> luaChon;
        cin.ignore(); // Xóa bộ nhớ đệm sau khi nhập số

        if (luaChon == 1) {
            string maKH, tenKH;
            int laVIPInt;
            bool laVIP;

            cout << "Nhap ma hanh khach: ";
            getline(cin, maKH);
            cout << "Nhap ten hanh khach: ";
            getline(cin, tenKH);
            cout << "Co phai khach VIP khong? (1: Co, 0: Khong): ";
            cin >> laVIPInt;
            cin.ignore();
            laVIP = (laVIPInt == 1);

            themVaoDanhSachCho(maKH, tenKH, laVIP);
        } 
        else if (luaChon == 2) {
            HanhKhach khachHuy;
            string maChuyenBay;

            cout << "Nhap ten khach muon huy ve: ";
            getline(cin, khachHuy.tenHanhKhach);
            cout << "Nhap so ghe cua khach nay (vi du: 12A): ";
            getline(cin, khachHuy.soGhe);
            cout << "Nhap ma chuyen bay: ";
            getline(cin, maChuyenBay);
            khachHuy.laKhachVIP = false;

            xulyHuyVeVaCapGhe(khachHuy, maChuyenBay);
        } 
        else if (luaChon == 3) {
            thucHienUndo();
        }
    } while (luaChon != 0);

    cout << "\nDa thoat chuong trinh. Cam on ban!\n";
    return 0;
}
