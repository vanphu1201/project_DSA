# Giao diện Web — Hệ thống Đăng ký Học phần (ĐKHP)

Giao diện web tối giản (HTML/CSS/JS thuần, không CDN, không thư viện ngoài) kết nối trực tiếp xuống **C++ Core** thông qua `web/server.py` → `build/web_bridge.exe`. Toàn bộ logic DSA và nghiệp vụ ĐKHP (MC1, MC2a, MC2b, YC1–YC5, `OperationLog`, `BulkLoader`, `JsonWriter`) đều chạy 100% trong C++.

## 1. Biên dịch `build/web_bridge.exe` (Windows PowerShell)

Chạy tại thư mục `project_DSA`:

```powershell
$srcs = @("tools/web_bridge.cpp") +
  (Get-ChildItem src/core/structures, src/core/repositories, src/core/modules, src/core/coordinator, src/persistence -Filter *.cpp | ForEach-Object { $_.FullName })
g++ -std=c++17 -Wall -Wextra -Iinclude $srcs -o build/web_bridge.exe
```

## 2. Chạy Web Server cục bộ

- Chạy với dữ liệu mẫu mặc định (`data/fixtures` → xuất ra `data/output`):
  ```powershell
  python web/server.py
  ```
- Chạy với bộ dữ liệu JSON chính thức ở `data/input` (cổng tùy chọn `8080`):
  ```powershell
  python web/server.py 8080 data/input data/output
  ```

Sau đó mở trình duyệt tại `http://127.0.0.1:8080`.

## 3. Các tab chức năng chính
- **Sinh viên:** chọn MSSV thật, xem hồ sơ + CTĐT + TKB tuần, tra cứu MC1 / MC2a / YC3 / YC2 / YC5, đăng ký, hủy, vào chờ, rút chờ, gợi ý & xác nhận lớp thay thế (YC4).
- **Phòng Đào tạo:** xem `IndexedMaxHeap` (MC2b) + `Waitlist` FIFO (YC1), mở/cập nhật/đóng/hủy lớp, tăng chỉ tiêu, xét đôn FIFO, quản lý môn tương đương (YC5), rà soát lớp thay thế cuối đợt (YC4), lưu đủ 5 file JSON ra `data/output`.
- **Nhật ký thao tác:** xem và lọc `OperationLog` theo từ khóa (mới nhất → cũ nhất).
- **Benchmark (CSV):** chọn các tệp kết quả đo thực tế như `benchmark/mc1_results.csv`, `benchmark/yc3_results.csv` để xem bảng và thanh so sánh.
