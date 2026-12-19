# Phân công công việc & Mốc triển khai (Task Assignment)

## 1. Bảng đầu việc chi tiết theo thành viên

### Trần Văn Phú — MC1, YC1 & Tích hợp Core
**Tệp sở hữu:** `include/core/structures/HashTable.h`, `src/core/structures/HashTable.cpp`, `include/core/structures/DoublyLinkedList.h`, `src/core/structures/DoublyLinkedList.cpp`, `repositories/CourseStore.*`, `modules/CourseLookup.*`, `modules/Waitlist.*`, `include/core/coordinator/RegistrationSystem.h`, `src/core/coordinator/Registration.cpp`, `include/core/models/Types.h`, `CMakeLists.txt`.

| Mã việc | Nội dung công việc & Đầu ra |
| :--- | :--- |
| `PHU-01` | `HashTable<V>` tự cài đặt Separate Chaining, `reserve`, rehash nút tại chỗ; cấp API `.h` cho cả nhóm trước (`include/core/structures/HashTable.h` + `src/core/structures/HashTable.cpp`). |
| `PHU-02` | `MC1`: tra cứu `MaLop`, kiểm tra khóa trùng, tạo và xóa bản ghi gốc; giữ địa chỉ lớp ổn định cho các chỉ mục. |
| `PHU-03` | `YC1`: Waitlist = DLL + `HashTable<Node*>`, FIFO, `enqueue`, `front`, `remove` theo MSSV, bảo toàn thứ tự. |
| `PHU-04` | Đăng ký/chờ, rút chờ, hủy đăng ký, xét đôn đúng điều kiện, xóa dây chuyền; gọi YC2, YC5, MC2b, YC3 và log. |
| `PHU-05` | Hủy lớp logic ở Core; gỡ tham chiếu và dọn mọi đăng ký/chờ trước khi `CourseStore` giải phóng lớp. |
| `PHU-06` | Sở hữu giao diện `RegistrationSystem`, phối hợp build; benchmark MC1 so với quét tuyến tính. |

### Cao Chí Tường — MC2a, YC2 & Kho hồ sơ / CTĐT
**Tệp sở hữu:** `repositories/StudentStore.*`, `repositories/CurriculumStore.*`, `modules/CourseRangeIndex.*`, `modules/CourseGroupIndex.*`, `modules/EligibilityChecker.*`, `modules/ScheduleBitmask.*`, `coordinator/CourseAdministration.cpp`.

| Mã việc | Nội dung công việc & Đầu ra |
| :--- | :--- |
| `TUO-01` | `MC2a`: `std::map` khóa `(MaMon, MaLop)`, truy vấn đoạn đóng `[start_code, end_code]`, không mất lớp cùng mã môn; gồm cả OPEN và CLOSED. |
| `TUO-02` | `StudentStore`, `CurriculumStore` và nhóm `MaMon -> danh sách LopHocPhan*`; chỉ lưu tham chiếu lớp. |
| `TUO-03` | `YC2`: kiểm tra CTĐT, môn đã đạt/đang học cùng nhóm, tín chỉ, trạng thái, chỗ và trùng lịch. Dùng lại trong YC1/YC4. |
| `TUO-04` | Bitmask theo 7 ngày, kiểm tra giao tiết, `addSchedule`/`removeSchedule`, quản lý dữ liệu hồ sơ và tín chỉ khi cập nhật. |
| `TUO-05` | Điều phối mở lớp và cập nhật thông tin/lịch; gọi MC1, MC2a, chỉ mục `MaMon`, YC3. Không giải phóng lớp độc lập. |
| `TUO-06` | Benchmark MC2a so với quét + sort kết quả; cung cấp hàm nạp hồ sơ, CTĐT và chỉ mục cho `BulkLoader`. |

### Nguyễn Xuân Đồng — MC2b, YC4 & Điều tiết chỉ tiêu
**Tệp sở hữu:** `structures/IndexedMaxHeap.*`, `modules/OverloadManager.*`, `modules/AlternativeSuggestion.*`, `coordinator/CapacityManagement.cpp`.

| Mã việc | Nội dung công việc & Đầu ra |
| :--- | :--- |
| `DON-01` | `IndexedMaxHeap`: Heap + `HashTable<int>`; khóa ưu tiên `waitlist_size` giảm dần, đồng hạng `MaLop` nhỏ hơn. |
| `DON-02` | `upsertOrUpdate` / `removeClass` / `getMostOverloaded`; mỗi swap cập nhật `idx_ptr` O(1), không tra lại HashTable hay làm mới con trỏ sau rehash. |
| `DON-03` | Cung cấp bản sao danh sách M lớp OPEN có chờ; YC4 duyệt snapshot, lọc lớp thay thế cùng `MaMon` khác `MaLop` theo D2 và kiểm tra YC2. |
| `DON-04` | Xác nhận lớp thay thế: tái kiểm tra tại thời điểm chốt, gọi luồng đăng ký chung; không tự sao chép logic cập nhật/xóa dây chuyền. |
| `DON-05` | Đóng lớp (ra Heap, giữ quy tắc CLOSED), tăng chỉ tiêu và gọi hàm xét đôn Phú cung cấp; cập nhật khả dụng YC3. |
| `DON-06` | Benchmark chuỗi truy vấn max + cập nhật xen kẽ; xuất snapshot Heap (`index`, `MaLop`, số người chờ, ánh xạ) và sự kiện sift cho Công. |

### Trần Thành Công — YC3, Presentation & Trực quan hóa
**Tệp sở hữu:** `structures/Trie.*`, `modules/PrefixSearch.*`, `src/presentation/*`, `web/*`, `benchmark/*`.

| Mã việc | Nội dung công việc & Đầu ra |
| :--- | :--- |
| `CON-01` | `Trie` tự cài đặt, nút nhánh theo đặc tả D3; cấp phát/thu hồi nút; tham chiếu `LopHocPhan*` không sở hữu. |
| `CON-02` | `searchPrefix` tối đa K theo thứ tự từ điển; kiểm tra prefix rỗng/không tồn tại; chuẩn hóa đầu vào theo D2. |
| `CON-03` | `insert` / `remove` / `updateAvailability`, đếm lớp OPEN còn chỗ; cập nhật sau khi sĩ số thực tế và trạng thái lớp đổi. |
| `CON-04` | CLI và adapter gọi API `RegistrationSystem`; phân biệt lệnh sinh viên / Phòng Đào tạo; hiển thị lỗi và kết quả. |
| `CON-05` | Web tối giản: hiển thị snapshot Heap + `MaLop`/`index`, DLL + `MSSV`/node id; thể hiện sift/FIFO/xóa dây chuyền theo trace Core. |
| `CON-06` | Đo YC3 theo D2; tổng hợp biểu đồ MC1/MC2a/MC2b từ số liệu chủ module đo; hỗ trợ kịch bản demo. |

### Trần Gia Huy — YC5, Persistence & Bulk Load
**Tệp sở hữu:** `structures/UnionFind.*`, `modules/EquivalenceManager.*`, `modules/OperationLog.*`, `src/persistence/JsonLoader.*`, `src/persistence/JsonWriter.*`, `coordinator/BulkLoader.*`, `docs/DATA_SCHEMA.md`.

| Mã việc | Nội dung công việc & Đầu ra |
| :--- | :--- |
| `HUY-01` | `UnionFind` tự cài đặt (path compression + union by size), ánh xạ `MaMon -> id` bằng `HashTable` và `members` tại root xếp A-Z. |
| `HUY-02` | `isEquivalent` / `findRoot` / `getEquivalentGroup` / `addEquivalence`; kiểm tra mã hợp lệ trước khi cấp ID, giữ cặp quy định gốc. |
| `HUY-03` | Xử lý quy định mới giữa phiên theo D2; không hủy suất chính thức lịch sử; phối hợp nhóm chốt cơ chế phát hiện/ghi log xung đột. |
| `HUY-04` | `JsonLoader` / `JsonWriter`: đọc 4 tệp, kiểm tra cú pháp/trường bắt buộc; xuất 5 tệp, xử lý lỗi I/O, không tự xử lý nghiệp vụ. |
| `HUY-05` | `BulkLoader` nằm trong Core: điều phối 5 bước nạp; gọi hàm init của mỗi module; không làm thay việc tự cài đặt DSA của người khác. |
| `HUY-06` | `OperationLog` trong RAM và serialize khi lưu; fixture chung, kiểm thử lưu/nạp lại và kiểm chứng hiệu năng YC5 theo D2. |

---

## 2. Các mốc triển khai (Milestones)

| Mốc | Việc cần hoàn thành | Điều kiện chuyển mốc |
| :--- | :--- | :--- |
| **M0** | Phú tạo starter, repo; cả nhóm chốt `Types.h`, `DATA_SCHEMA.md`, `API_CONTRACT.md`, fixture nhỏ. | Clone/build được; chủ sở hữu rõ ràng. |
| **M1** | Phú bàn giao `HashTable`; cả nhóm triển khai module độc lập dùng mock/fixture. | Header compile sạch; Unit Test căn bản pass. |
| **M2** | Hoàn thiện MC/YC, tích hợp luồng đăng ký, hủy, tăng chỉ tiêu, đóng/hủy lớp, gợi ý. | Integration Test các bất biến pass. |
| **M3** | Huy tích hợp Bulk Load và 5 output; Công tích hợp CLI/web và trace. | Thao tác trên dữ liệu thực, xuất file đúng. |
| **M4** | Benchmark, kiểm thử hồi quy, demo và cập nhật D3 theo code thực tế. | Code sạch, test pass, báo cáo đo thật đầy đủ. |
