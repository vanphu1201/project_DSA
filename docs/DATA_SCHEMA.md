# Schema Dữ liệu & Chuẩn JSON (Data Schema)

> **Người tổng hợp:** Trần Gia Huy (phối hợp Trần Văn Phú, Cao Chí Tường và chủ sở hữu từng module).  
> Bản ghi dùng chung được khai báo tại [include/core/models/Types.h](../include/core/models/Types.h).

## 1. Bản ghi nghiệp vụ trong RAM

| Bản ghi | Trường tối thiểu / kiểu dự kiến | Quyền sở hữu |
| :--- | :--- | :--- |
| `LopHocPhan` | `maLop`, `maMon`, `tenMon`, `giangVien`, `maKhoa` (`string`); `tinChi`, `siSo`, `chiTieu` (`int`); `lichHoc` (`vector<KhungGioHoc>`); `trangThai` (`OPEN`/`CLOSED`); `waitlistSize` (`size_t`); `waitlist` (`Waitlist*`); `enrolledStudents` (`vector<string>`). | Cấp phát & giải phóng duy nhất bởi MC1 (`CourseStore`). |
| `HoSoSinhVien` | `mssv`, `hoTen`, `maNganh` (`string`); `monDaDat`, `lopChinhThuc` (`vector<string>`); `lopDangCho` (`vector<WaitlistRegistration>`); `tongTinChi`, `gioiHanTinChi` (`int`); `tkb` (`std::array<std::uint16_t, 7>`). | Quản lý bởi `StudentStore` (Tường). |
| `KhungGioHoc` | `thu` (`int`), `tietBatDau` (`int`), `tietKetThuc` (`int`). | Dùng chung; chờ chốt miền thứ/tiết & quy ước bit 16-bit. |
| `WaitlistNode` | `mssv` (`string`), `thoiDiemGhiDanh` (`string`), `prev`, `next` (`WaitlistNode*`). | Do `Waitlist` (YC1 - Phú) sở hữu. |
| `QuyDinhTuongDuong` | `maMonA`, `maMonB` (`string`). | Giữ cặp quy định gốc để xuất JSON (Huy). |
| `OperationResult` / `OperationLogEntry` | Kết quả (`ok`, `code`, `message`) và nhật ký (`actionType`, `relatedId`, `timestamp`, `status`, `detail`). | `OperationLog` (Huy). |

## 2. Quy chuẩn tệp JSON nhập và xuất (Mục 7.5.2 D3)

JSON **không** lưu con trỏ, node DLL, cấu trúc Heap hay Trie; khi nạp lại, toàn bộ chỉ mục phụ được dựng lại từ dữ liệu gốc.

| Chiều | Tên tệp | Nội dung |
| :--- | :--- | :--- |
| Input | `data/input/ctdt.json` | `MaNganh` và danh sách `MaMon` trong CTĐT. |
| Input | `data/input/lop_hoc_phan.json` | Danh mục lớp, chỉ tiêu, sĩ số, lịch, trạng thái. |
| Input | `data/input/ho_so_sv.json` | Hồ sơ sinh viên, lớp chính thức, lớp chờ kèm thời điểm. |
| Input | `data/input/quy_dinh_tuong_duong.json` | Các cặp `MaMon` tương đương. |
| Output | `data/output/lop_hoc_phan_cap_nhat.json` | Danh mục lớp trạng thái cuối phiên. |
| Output | `data/output/ho_so_sv_cap_nhat.json` | Hồ sơ sinh viên cập nhật. |
| Output | `data/output/tuong_duong_cap_nhat.json` | Cặp quy định tương đương hiện hành. |
| Output | `data/output/trang_thai_dang_ky.json` | Đăng ký chính thức, chờ và hủy phát sinh. |
| Output | `data/output/nhat_ky_thao_tac.json` | Nhật ký giao dịch theo thứ tự thực hiện. |

## 3. Năm bước Bulk Load trong Core (Huy điều phối)

1. Ước lượng `N`, `V`, số hồ sơ, lượt chờ; gọi `reserve` các `HashTable` (Phú / Huy).
2. Nạp CTĐT, tập mã môn hợp lệ, quy định tương đương, khởi tạo DSU (Tường / Huy).
3. Nạp lớp gốc vào MC1 (`CourseStore`); gắn chỉ mục MC2a, nhóm `MaMon`, khung Trie (Phú / Tường / Công).
4. Nạp hồ sơ sinh viên, chốt danh sách chính thức / sĩ số / tín chỉ / TKB; cập nhật khả dụng Trie (Phú / Tường / Công).
5. Gom lượt chờ theo `MaLop`, sắp FIFO theo thời điểm và quy tắc đồng hạng; dựng Waitlist, sau đó dựng Heap bằng **Floyd Build-Heap** (Phú / Đồng).

## 4. Danh sách quyết định cần cả nhóm chốt (Không tự ý đặt thêm)

Trước khi viết logic xử lý liên module, cả nhóm cần thống nhất rõ các điểm sau:
- [ ] Miền giá trị ngày/tiết của `KhungGioHoc` và quy ước ánh xạ bitmask 16-bit (`uint16_t tkb[7]`).
- [ ] Giới hạn tín chỉ mặc định (`gioiHanTinChi`), danh sách trường JSON bắt buộc và cách xử lý dữ liệu lỗi.
- [ ] Liên kết đăng ký chính thức hai chiều (`LopHocPhan <-> HoSoSinhVien`), nguồn sĩ số chuẩn khi `si_so` khai báo trong JSON không khớp danh sách đăng ký chính thức.
- [ ] Quy tắc đồng hạng FIFO khi hai lượt chờ có cùng `thoi_diem_ghi_danh` lúc Bulk Load.
- [ ] Nguồn mã `MaMon` hợp lệ (CTĐT / danh mục môn), cơ chế phát hiện và ghi log xung đột lịch sử khi thêm quy định tương đương mới giữa phiên, quy chuẩn lưu cặp quy định gốc.
- [ ] Thống nhất giữ phạm vi `YC4` cùng `MaMon` theo D2 (dọn các mô tả mở rộng còn sót trong D3 nếu chưa sửa).
- [ ] Chốt thư viện JSON (hoặc tự viết parser tối giản), cách kết nối dữ liệu từ C++ ra `web/`, và tên/kiểu chính xác của từng hàm trong `API_CONTRACT.md`.
