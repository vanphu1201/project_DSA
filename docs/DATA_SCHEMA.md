# DATA SCHEMA — Hệ thống Đăng ký Học phần (D3 / HUY-04)

> Chuẩn định dạng JSON thống nhất giữa tầng **Persistence** (`JsonLoader`, `JsonWriter`) và tầng **DSA Core** (`BulkLoader`, `RegistrationSystem`).  
> Mã hóa: **UTF-8** (parser tự bỏ qua UTF-8 BOM nếu có).  
> Nguyên tắc lưu trữ: **không lưu** con trỏ (`Waitlist*`, `WaitlistNode*`), chỉ số Heap (`idx_ptr`), cây Trie hay bitmask `tkb[7]`. Các cấu trúc phụ được dựng lại trong RAM khi nạp dữ liệu.

---

## 1. Bốn tệp JSON đầu vào (Input)

### 1.1. `ctdt.json` — Chương trình đào tạo (chỉ đọc trong phiên)
- Khóa gốc: `"curricula"` (`array<object>`, bắt buộc).

| Trường | Kiểu | Bắt buộc | Ràng buộc / Ghi chú |
| --- | --- | :---: | --- |
| `maNganh` | `string` | Có | Không rỗng |
| `maMonList` | `array<string>` | Có | Mỗi phần tử là mã môn không rỗng |

### 1.2. `lop_hoc_phan.json` — Danh mục lớp học phần
- Khóa gốc: `"classes"` (`array<object>`, bắt buộc).

| Trường | Kiểu | Bắt buộc | Ràng buộc / Ghi chú |
| --- | --- | :---: | --- |
| `maLop` | `string` | Có | Không rỗng, định danh lớp |
| `maMon` | `string` | Có | Không rỗng |
| `tenMon` | `string` | Có | Cho phép rỗng |
| `giangVien` | `string` | Có | Cho phép rỗng |
| `maKhoa` | `string` | Có | Cho phép rỗng |
| `tinChi` | `int` | Có | `>= 1` |
| `siSo` | `int` | Có | `>= 0` |
| `chiTieu` | `int` | Có | `>= 0` |
| `trangThai` | `string` | Có | Chỉ nhận `"OPEN"` hoặc `"CLOSED"` |
| `lichHoc` | `array<object>` | Có | Mảng khung giờ (`thu`: `1..8`, `tietBatDau`: `>= 1`, `tietKetThuc`: `>= tietBatDau`) |

### 1.3. `ho_so_sv.json` — Hồ sơ sinh viên (kèm đăng ký & danh sách chờ)
- Khóa gốc: `"students"` (`array<object>`, bắt buộc).  
- Không có tệp waitlist đầu vào riêng; mọi lượt chờ nằm trong `lopDangCho`.

| Trường | Kiểu | Bắt buộc | Ràng buộc / Ghi chú |
| --- | --- | :---: | --- |
| `mssv` | `string` | Có | Không rỗng |
| `hoTen` | `string` | Có | Cho phép rỗng |
| `maNganh` | `string` | Có | Không rỗng |
| `monDaDat` | `array<string>` | Có | Phần tử không rỗng |
| `lopChinhThuc` | `array<string>` | Có | Phần tử không rỗng |
| `lopDangCho` | `array<object>` | Có | Mỗi phần tử gồm `maLop` (`string`, không rỗng) và `thoiDiemGhiDanh` (`string`, không rỗng, khuyến nghị ISO 8601 như `"2026-12-18T08:00:00"`) |
| `tongTinChi` | `int` | Không | `>= 0`; nếu thiếu sẽ do `BulkLoader` tính lại |
| `gioiHanTinChi` | `int` | Có | `>= 0` |

### 1.4. `quy_dinh_tuong_duong.json` — Cặp học phần tương đương
- Khóa gốc: `"equivalences"` (`array<object>`, bắt buộc).

| Trường | Kiểu | Bắt buộc | Ràng buộc / Ghi chú |
| --- | --- | :---: | --- |
| `maMonA` | `string` | Có | Không rỗng |
| `maMonB` | `string` | Có | Không rỗng |

> **Lưu ý kiểm tra mã hợp lệ (YC5):** Tập `MaMon` hợp lệ được tổng hợp từ `ctdt.json`, `lop_hoc_phan.json` và `monDaDat` trong `ho_so_sv.json` — **không** lấy từ `quy_dinh_tuong_duong.json`.

---

## 2. Năm tệp JSON đầu ra (Output)

*(Không xuất lại `ctdt.json` vì chương trình đào tạo không thay đổi trong phiên.)*

| Tệp | Khóa gốc | Các trường chính |
| --- | --- | --- |
| `lop_hoc_phan_cap_nhat.json` | `"classes"` | Toàn bộ trường lớp như input, bổ sung `waitlistSize` (`int`), `enrolledStudents` (`array<string>`), `waitlist` (`[{ mssv, thoiDiemGhiDanh }]` theo thứ tự FIFO) |
| `ho_so_sv_cap_nhat.json` | `"students"` | Toàn bộ trường hồ sơ như input (luôn xuất đủ `tongTinChi`) |
| `tuong_duong_cap_nhat.json` | `"equivalences"` | Danh sách cặp `{ maMonA, maMonB }` hiện hành (gồm cả cặp mới thêm giữa phiên) |
| `trang_thai_dang_ky.json` | `"registrations"` | Mỗi mục gồm `mssv`, `maLop`, `trangThai` (ví dụ `"ENROLLED"`, `"WAITING"`, `"CANCELLED"`), `thoiDiem` |
| `nhat_ky_thao_tac.json` | `"logs"` | Mỗi mục gồm `actionType`, `relatedId`, `timestamp`, `status`, `detail` (xuất tuần tự từ `OperationLog`) |

---

## 3. Mã lỗi tầng Persistence

- **Loader:** `DIR_NOT_FOUND`, `INVALID_PATH`, `FILE_NOT_FOUND`, `IO_ERROR`, `PARSE_ERROR` (kèm dòng/cột), `SCHEMA_ERROR`.
- **Writer:** `INVALID_PATH`, `NO_DATA`, `INVALID_PAYLOAD`, `IO_ERROR`.
- Khi nạp gặp lỗi ở bất kỳ tệp nào trong 4 tệp đầu vào, `LoadedDataset` được xóa sạch về rỗng.