# Hợp đồng giao diện công khai (API Contract)

> **Lưu ý:** Đây là khung giao diện tối thiểu trích từ tài liệu M0. Khi cần thay đổi chữ ký hàm, kiểu tham số hoặc điều kiện trước/sau, phải thông báo người quản lý module và các bên phụ thuộc rồi cập nhật tệp này.

## 1. Cấu trúc dữ liệu nền tảng: `HashTable<V>` (Phú)

Khai báo tại `include/core/structures/HashTable.h`, cài đặt tại `src/core/structures/HashTable.cpp` (explicit template instantiation cho `LopHocPhan*`, `WaitlistNode*`, `HoSoSinhVien*`, `int`, `std::string`, `std::vector<LopHocPhan*>`, `std::vector<std::string>`).

```cpp
template <typename V>
class HashTable {
public:
    HashTable();
    explicit HashTable(std::size_t initialBuckets);
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    HashTable(HashTable&& other) noexcept;
    HashTable& operator=(HashTable&& other) noexcept;

    bool insert(const std::string& key, const V& value);
    V* findValue(const std::string& key);             // nullptr nếu không tồn tại
    const V* findValue(const std::string& key) const; // nullptr nếu không tồn tại
    bool remove(const std::string& key);
    bool contains(const std::string& key) const;
    void reserve(std::size_t expectedCount);
    void clear();

    std::size_t size() const;
    bool empty() const;
    std::size_t bucketCount() const;

    void forEach(const std::function<void(const std::string&, V&)>& visitor);
    void forEach(const std::function<void(const std::string&, const V&)>& visitor) const;
};
```

- **Bất biến con trỏ**: `findValue(key)` trả về địa chỉ của trường `V` nằm trong nút băm. Rehash chỉ thay mảng bucket và nối lại `Node*` cũ tại chỗ (không `new`/`delete`/copy node), nên con trỏ `V*` của các nút còn tồn tại **không bao giờ đổi địa chỉ** qua `rehash()` hay `reserve()`. Con trỏ chỉ mất hiệu lực khi khóa đó bị `remove()` hoặc `clear()`.
- **Quy ước `insert` đã chốt**: Khi khóa đã tồn tại, `insert(key, value)` **từ chối ghi đè**, trả về `false` và giữ nguyên giá trị cũ. Muốn cập nhật giá trị, gọi `V* p = findValue(key)` rồi gán `*p = newValue` trong O(1).
- **Quyền sở hữu bộ nhớ**: `~HashTable()` và `clear()` chỉ giải phóng vỏ `Node`, **không** tự `delete` đối tượng mà `V` trỏ tới khi `V` là kiểu con trỏ. Copy bị cấm (`= delete`) để tránh double-free và lệch con trỏ `V*`; move được hỗ trợ (`noexcept`).

### Ví dụ gọi nhanh `HashTable<V>` và `CourseStore` (dành cho cả nhóm)

```cpp
// 1. Dùng HashTable<int> cho IndexedMaxHeap (MC2b - Đồng):
dsa::HashTable<int> posMap;
posMap.reserve(10000);           // Bulk Load: cấp phát trước, tránh rehash lặp
posMap.insert("IT001.O11", 0);   // false nếu trùng khóa
int* idxPtr = posMap.findValue("IT001.O11"); // địa chỉ ổn định qua rehash
if (idxPtr != nullptr) {
    *idxPtr = 3;                 // cập nhật O(1) sau mỗi lần swap Heap
}

// 2. Dùng CourseStore (MC1 - Phú) để lưu bản ghi gốc & chia sẻ tham chiếu:
dsa::CourseStore store;
store.reserve(10000);
dsa::LopHocPhan* lop = store.insertClass(newLop); // cấp phát duy nhất tại đây
dsa::LopHocPhan* found = store.findClass("IT001.O11");
// Các chỉ mục phụ (MC2a/MC2b/YC3) chỉ lưu con trỏ `found`, TUYỆT ĐỐI không delete.
```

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
