# Quy chuẩn triển khai (Development Guide)

Tài liệu này tổng hợp các quy chuẩn kiến trúc, sở hữu bộ nhớ và quy trình phối hợp từ `Phan_cong_va_quy_chuan_trien_khai_DSA.pdf`.

## 1. Quy tắc kiến trúc không thay đổi

1. **Mỗi module có một chủ sở hữu duy nhất**: Người sở hữu chịu trách nhiệm cài đặt cấu trúc nội bộ, viết Unit Test, giải thích thuật toán và đo hiệu năng. Toàn bộ khai báo đặt trong `include/` (`.h`) và toàn bộ cài đặt đặt trong `src/` (`.cpp`); không dùng `.hpp`.
2. **Bản ghi lớp gốc (`LopHocPhan`) thuộc MC1 (`CourseStore`)**:
   - Chỉ MC1/CourseStore cấp phát và giải phóng mỗi `LopHocPhan` đúng một lần.
   - Các chỉ mục phụ (`MC2a`, `MC2b`, `YC3`, `CourseGroupIndex`) chỉ lưu tham chiếu `LopHocPhan*` không sở hữu; tuyệt đối không tạo bản sao nghiệp vụ độc lập hoặc `delete` con trỏ lớp.
3. **Quy tắc ổn định con trỏ `HashTable<V>`**:
   - Rehash chỉ thay mảng bucket và nối lại các nút (node) cũ, không di chuyển đối tượng gốc hoặc địa chỉ trường giá trị `V` trong nút băm.
   - Khi hủy lớp, Core phải gỡ mọi tham chiếu ở `MC2a`, `MC2b`, `YC3`, nhóm `MaMon`, dọn `Waitlist` và hồ sơ sinh viên trước khi `CourseStore` giải phóng bản ghi.
4. **Một bộ điều phối `RegistrationSystem` (kiến trúc 3 tầng)**:
   - Mọi nghiệp vụ thay đổi nhiều cấu trúc dữ liệu phải đi qua `RegistrationSystem` (`src/core/coordinator/`).
   - `src/presentation/` (CLI/web) và `src/persistence/` (JSON I/O) không chứa logic nghiệp vụ.
   - Các tệp `.cpp` khác nhau trong `src/core/coordinator/` triển khai từng nhóm hàm đã chia (`Registration.cpp`, `CourseAdministration.cpp`, `CapacityManagement.cpp`, `BulkLoader.cpp`).
5. **Quy tắc lớp `CLOSED` đã chốt**:
   - Không cho vào danh sách chờ, không cho rút tên thủ công và không xét đôn.
   - Ngoại lệ duy nhất: xóa dây chuyền tự động khi sinh viên có suất chính thức ở lớp khác cùng mã môn hoặc nhóm tương đương.
   - Phải ghi nhật ký (`OperationLog`) trước khi xóa dây chuyền, giữ nguyên thứ tự người chờ còn lại và không đưa lớp `CLOSED` trở lại Heap (`MC2b`).
6. **D2 là căn cứ nghiệp vụ**: Các điểm D2/D3 chưa thống nhất phải ghi vào danh sách chờ quyết định trong `docs/DATA_SCHEMA.md`; không tự ý đặt thêm quy tắc.

## 2. Quy trình Git (1 nhánh duy nhất `main`)

> **Lưu ý cập nhật nhóm**: Khác với đề xuất nhiều nhánh (`develop` + `feature/*`) trong PDF ban đầu, nhóm thống nhất làm việc trực tiếp trên **1 nhánh duy nhất `main`** để giảm phức tạp thao tác Git cho dự án nhỏ.

### Nguyên tắc tránh xung đột trên `main`
- **Không sửa chéo tệp của người khác.** Nếu cần thêm hàm/field ở module khác, báo chủ module hoặc cập nhật cùng nhau trong `docs/API_CONTRACT.md`.
- **Luôn kéo code trước khi làm và trước khi push:**
  ```powershell
  git pull --rebase origin main
  ```
- **Không commit thư mục `build/` hoặc tệp tạm** (đã được chặn trong `.gitignore`).
- **Thông điệp commit ngắn gọn, có phạm vi rõ ràng:**
  - `feat(mc1): implement HashTable reserve and rehash`
  - `feat(yc1): implement Waitlist remove by MSSV`
  - `test(mc2b): verify idx_ptr stability after swap and rehash`
  - `fix(yc2): handle schedule boundary check`
  - `docs(schema): clarify JSON required fields`

### Quyền sửa các tệp dùng chung
| Tệp | Người quản lý / Quy trình thay đổi |
| :--- | :--- |
| `include/core/models/Types.h` | Phú quản lý; cả nhóm thống nhất khi đổi tên trường, kiểu dữ liệu hoặc quyền sở hữu. |
| `include/core/coordinator/RegistrationSystem.h` | Phú quản lý giao diện public; các thành viên cài đặt phần `.cpp` tương ứng của mình. |
| `docs/DATA_SCHEMA.md` | Huy tổng hợp schema với Phú, Tường và chủ sở hữu từng loại dữ liệu. |
| `CMakeLists.txt` & `README.md` | Phú quản lý cấu hình build; Công bổ sung phần CLI/web; mỗi thành viên cập nhật hướng dẫn module của mình. |

## 3. Tiêu chuẩn kiểm thử & Benchmark

- **Unit Test (`tests/unit/`)**: Do chủ sở hữu từng module viết, kiểm tra đầy đủ biên và bất biến (collision, rehash giữ địa chỉ, FIFO, boundary TKB, tie-break Heap, prefix rỗng/K, DSU bắc cầu, JSON lỗi...).
- **Integration Test (`tests/integration/`)**: Kiểm tra 5 kịch bản phối hợp bắt buộc (đăng ký còn chỗ/đầy, hủy đăng ký/tăng chỉ tiêu đôn FIFO, xóa dây chuyền CLOSED, đóng/hủy/mở lớp, load -> thao tác -> save).
- **Benchmark (`benchmark/`)**:
  - Quy mô chuẩn: `10.000` và `100.000` lớp, cùng dataset/seed/chuỗi thao tác/môi trường.
  - MC1/MC2b/YC3 kiểm thử chuỗi `10.000` thao tác theo D2.
  - Đo trực tiếp trong C++ bằng `std::chrono::steady_clock`, **không tính** thời gian I/O hoặc giao diện.
  - Trực quan hóa trên web chỉ dùng fixture nhỏ (`5-15` phần tử).

## 4. Definition of Done (DoD)

Một đầu việc chỉ được coi là hoàn thành khi:
1. Đúng phạm vi sở hữu tệp và giao diện `API_CONTRACT.md`.
2. Biên dịch sạch trên C++17 (không lỗi) và toàn bộ test liên quan pass.
3. Tuân thủ quy định tự cài đặt DSA (trừ `MC2a` dùng `std::map` theo thiết kế).
4. Có kết quả đo benchmark thực tế nếu đầu việc yêu cầu (không suy đoán).
5. Ghi nhận đầy đủ nhật ký sử dụng AI theo yêu cầu D7 của môn học.
