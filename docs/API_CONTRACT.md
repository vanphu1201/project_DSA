# Hợp đồng giao diện công khai (API Contract)

> **Lưu ý:** Đây là khung giao diện tối thiểu trích từ tài liệu M0. Khi cần thay đổi chữ ký hàm, kiểu tham số hoặc điều kiện trước/sau, phải thông báo người quản lý module và các bên phụ thuộc rồi cập nhật tệp này.

## 1. Cấu trúc dữ liệu nền tảng: `HashTable<V>` (Phú)

Khai báo tại `include/core/structures/HashTable.h`, cài đặt tại `src/core/structures/HashTable.cpp` (explicit template instantiation cho các kiểu dùng trong dự án).

```cpp
template <typename V>
class HashTable {
public:
    bool insert(const std::string& key, const V& value);
    V* findValue(const std::string& key); // nullptr nếu không tồn tại
    bool remove(const std::string& key);
    bool contains(const std::string& key) const;
    void reserve(std::size_t expectedCount);
    std::size_t size() const;
};
```

- **Bất biến con trỏ**: `findValue(key)` trả về địa chỉ của trường `V` nằm trong nút băm. Rehash chỉ nối lại nút, **không** làm mất hiệu lực con trỏ `V*` của các nút còn tồn tại. Con trỏ chỉ mất hiệu lực khi khóa đó bị `remove`.
- **Cần chốt**: Hành vi của `insert` khi trùng khóa (từ chối trả `false` hay ghi đè).

## 2. Giao diện các Module nghiệp vụ

| Thành phần | Chủ sở hữu | Hàm public tối thiểu | Phạm vi & Ghi chú |
| :--- | :--- | :--- | :--- |
| **MC1** (`CourseLookup`) | Phú | `findClass`, `insertClass`, `removeClass` | Tra cứu theo `MaLop`, quản lý vòng đời bản ghi `LopHocPhan`. |
| **MC2a** (`CourseRangeIndex`) | Tường | `insert`, `remove`, `rangeQuery` | Truy vấn đoạn đóng `[start_code, end_code]` bằng `std::map<(MaMon, MaLop), LopHocPhan*>`. |
| **MC2b** (`OverloadManager`) | Đồng | `getMostOverloaded`, `upsertOrUpdate`, `removeClass`, `getActiveWaitlistClasses` | Duy trì Heap lớp `OPEN` có chờ và xuất snapshot phục vụ YC4/Web. |
| **YC1** (`Waitlist`) | Phú | `enqueue`, `remove`, `front`, `size`, `getWaitingStudents` | Danh sách chờ FIFO từng lớp; không tự điều phối chéo. |
| **YC2** (`EligibilityChecker`) | Tường | `checkEligibility`, `filterEligibleClasses` | Kiểm tra CTĐT, môn đã đạt/đang học, tín chỉ, trạng thái, chỗ, TKB (cùng `ScheduleBitmask`: `addSchedule`, `removeSchedule`). |
| **YC3** (`PrefixSearch`) | Công | `insert`, `remove`, `searchPrefix`, `updateAvailability` | Trie theo tiền tố và bộ đếm lớp `OPEN` còn chỗ. |
| **YC4** (`AlternativeSuggestion`) | Đồng | `suggestAlternatives` | Chỉ đọc snapshot; việc xác nhận gọi lại luồng đăng ký chính thức chung ở `RegistrationSystem`. |
| **YC5** (`EquivalenceManager`) | Huy | `findRoot`, `isEquivalent`, `getEquivalentGroup`, `addEquivalence` | Truy vấn và cập nhật nhóm môn tương đương. |

## 3. Bộ điều phối `RegistrationSystem` (`include/core/coordinator/RegistrationSystem.h`)

Điểm vào duy nhất cho `Presentation` (`CliApp`) và Integration Test:

- **Nhóm hàm do Phú cài đặt (`Registration.cpp`):**
  - `registerCourse(mssv, maLop)` — Đăng ký chính thức hoặc hướng dẫn/xử lý theo luồng Core.
  - `joinWaitlist(mssv, maLop, timestamp)` — Ghi danh vào danh sách chờ.
  - `leaveWaitlist(mssv, maLop)` — Rút tên khỏi danh sách chờ (từ chối nếu lớp `CLOSED`).
  - `cancelRegistration(mssv, maLop)` — Hủy đăng ký chính thức và xét đôn FIFO.
  - `cancelClass(maLop)` — Hủy lớp (gỡ hết tham chiếu phụ trước khi MC1 giải phóng).
- **Nhóm hàm do Tường cài đặt (`CourseAdministration.cpp`):**
  - `openClass(lop)` — Mở lớp mới qua MC1 -> MC2a, nhóm `MaMon`, YC3.
  - `updateClass(lop)` — Cập nhật thông tin/lịch lớp (tuân thủ điều kiện D2).
- **Nhóm hàm do Đồng cài đặt (`CapacityManagement.cpp`):**
  - `closeClass(maLop)` — Chuyển `CLOSED`, gỡ khỏi `MC2b`, cập nhật `YC3`, giữ hàng chờ theo quy tắc `CLOSED`.
  - `increaseCapacity(maLop, newCapacity)` — Tăng chỉ tiêu và gọi luồng xét đôn FIFO.
  - `confirmAlternativeRegistration(mssv, maLopThayThe)` — Tái kiểm tra và gọi lại luồng đăng ký chính thức chung.
