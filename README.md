# Hệ thống Đăng ký Học phần & Điều tiết Danh sách chờ (DSA)

Đồ án nhóm học phần **Cấu trúc Dữ liệu và Giải thuật (`DASA230179`)** — Giảng viên hướng dẫn: **Bao Vu Dinh (T-Bao)** — **Nhóm 502**.

Hệ thống được xây dựng bằng **C++17** theo **kiến trúc 3 tầng** (Presentation / DSA Core / Persistence), vận hành toàn bộ nghiệp vụ và truy vấn trực tiếp trên RAM, kiểm chứng hiệu năng ở quy mô **10.000 – 100.000 bản ghi** lớp học phần.

---

## 1. Thành viên Nhóm 502 & Phân công sở hữu

| Thành viên | MSSV | Yêu cầu phụ trách | Phạm vi tệp sở hữu chính |
| :--- | :--- | :--- | :--- |
| **Trần Văn Phú** | `25110299` | **MC1, YC1** & điều phối Core | `structures/HashTable.{h,cpp}`, `structures/DoublyLinkedList.{h,cpp}`, `repositories/CourseStore.*`, `modules/CourseLookup.*`, `modules/Waitlist.*`, `coordinator/RegistrationSystem.h`, `coordinator/Registration.cpp`, `models/Types.h`, `CMakeLists.txt`, `data/fixtures/ho_so_sv.json`, `tools/validate_fixtures.py` |
| **Cao Chí Tường** | `25110392` | **MC2a, YC2** & quản trị lớp | `repositories/StudentStore.*`, `repositories/CurriculumStore.*`, `modules/CourseRangeIndex.*`, `modules/CourseGroupIndex.*`, `modules/EligibilityChecker.*`, `modules/ScheduleBitmask.*`, `coordinator/CourseAdministration.cpp`, `tools/web_bridge.cpp`, `web/*`, `data/fixtures/ctdt.json` |
| **Nguyễn Xuân Đồng** | `25110185` | **MC2b, YC4** & điều tiết chỉ tiêu | `structures/IndexedMaxHeap.*`, `modules/OverloadManager.*`, `modules/AlternativeSuggestion.*`, `coordinator/CapacityManagement.cpp` |
| **Trần Thành Công** | `25110155` | **YC3**, CLI & tổng hợp benchmark | `structures/Trie.*`, `modules/PrefixSearch.*`, `src/presentation/CliApp.cpp`, `data/fixtures/lop_hoc_phan.json`, `benchmark/benchmark_trie.cpp`, `benchmark/summary_5_members.csv` |
| **Trần Gia Huy** | `25110218` | **YC5**, Persistence & Bulk Load | `structures/UnionFind.*`, `modules/EquivalenceManager.*`, `modules/OperationLog.*`, `src/persistence/*`, `coordinator/BulkLoader.*`, `docs/DATA_SCHEMA.md`, `data/fixtures/quy_dinh_tuong_duong.json` |

---

## 2. Kiến trúc 3 tầng & Các cấu trúc dữ liệu trọng tâm

### 2.1. Phân tầng kiến trúc

- **Presentation (`src/presentation/`, `web/`, `tools/web_bridge.cpp`):** Giao diện dòng lệnh (CLI) và giao diện web tối giản (HTML/CSS/JS thuần + Python bridge server). Chỉ nhận input và hiển thị output, không chứa logic DSA.
- **DSA Core (`include/core/`, `src/core/`):** Chứa toàn bộ cấu trúc dữ liệu, kho bản ghi gốc trên RAM và thực thi mọi yêu cầu `MC1`, `MC2a`, `MC2b`, `YC1–YC5` cùng `OperationLog`.
- **Persistence (`include/persistence/`, `src/persistence/`):** Chỉ đọc **4 tệp JSON đầu vào** khi khởi động (`ctdt.json`, `lop_hoc_phan.json`, `ho_so_sv.json`, `quy_dinh_tuong_duong.json`) và ghi **5 tệp JSON đầu ra** khi lưu/kết thúc (`lop_hoc_phan_cap_nhat.json`, `ho_so_sv_cap_nhat.json`, `tuong_duong_cap_nhat.json`, `trang_thai_dang_ky.json`, `nhat_ky_thao_tac.json`). Không dùng SQL/chỉ mục ngoài để trả lời truy vấn.

### 2.2. Ánh xạ yêu cầu → cấu trúc dữ liệu

| Yêu cầu | Mô tả ngắn | Cấu trúc dữ liệu & cơ chế chính | Độ phức tạp chính |
| :--- | :--- | :--- | :--- |
| **MC1** | Tra cứu chính xác lớp học phần theo `MaLop` | `HashTable<LopHocPhan*>` tự cài đặt (Separate Chaining, **FNV-1a 64-bit**, `kMaxLoadFactor = 0.75`, `rehash()` nối nút tại chỗ giữ ổn định địa chỉ `V*`) | `O(1)` TB (`O(N)` worst) |
| **MC2a** | Truy vấn lớp theo khoảng mã môn `[start, end]` | Balanced BST (`std::map`) khóa tổ hợp `(MaMon, MaLop)` | `O(log N + K)` |
| **MC2b** | Lấy lặp lại lớp `OPEN` quá tải nhất | `IndexedMaxHeap` tự cài đặt + `HashTable<int>` (`MaLop → index`, giữ `int* idx_ptr` ổn định qua `rehash()`) | Đỉnh `O(1)`, cập nhật `O(log M)` TB |
| **YC1** | Danh sách chờ FIFO & rút tên bất kỳ theo `MSSV` | `DoublyLinkedList` + `HashTable<WaitlistNode*>` tự cài đặt (chính sách lớp `CLOSED`: đóng băng vào/rút thủ công, ghi log `CASCADE_REMOVE_WAITLIST` trước khi xóa dây chuyền) | Thêm/xóa/đôn `O(1)` TB |
| **YC2** | Lọc lớp đủ điều kiện theo CTĐT, tín chỉ & TKB | Tái sử dụng `HashTable<V>` + `ScheduleBitmask` (`uint16_t tkb[7]`, kiểm tra trùng tiết bằng bitwise `&`) | Kiểm tra lịch `O(1)` mỗi buổi |
| **YC3** | Gợi ý nhanh lớp học phần theo tiền tố mã | `Trie` tự cài đặt (37 ký tự chuẩn ASCII + bộ đếm nhánh khả dụng `soLopKhaDung`, dừng sớm theo `K`) | `O(P + K·L)` |
| **YC4** | Gợi ý lớp thay thế cùng `MaMon` cuối đợt | Kết hợp bản sao danh sách `OPEN` từ `MC2b`, duyệt FIFO `YC1`, kiểm tra `YC2` & `YC5` | Chỉ đọc khi gợi ý |
| **YC5** | Nhóm học phần tương đương & chặn đăng ký trùng | `UnionFind` (DSU) tự cài đặt (path compression + union by size) + `members[]` xếp sẵn A–Z | `O(α(V)) ≈ O(1)` TB |

---

## 3. Cấu trúc thư mục

```text
project_DSA/
├── CMakeLists.txt                   # Build C++17 static core, 17 bài CTest & 6 benchmark target
├── README.md
├── .gitignore
├── Phan_cong_va_quy_chuan_trien_khai_DSA.pdf
├── docs/
│   ├── DEVELOPMENT_GUIDE.md         # Quy chuẩn kiến trúc & Git 1 nhánh main
│   ├── TASK_ASSIGNMENT.md           # Phân công đầu việc chi tiết (PHU/TUO/DON/CON/HUY)
│   ├── DATA_SCHEMA.md               # Schema JSON (4 đầu vào / 5 đầu ra) & Bulk Load
│   └── API_CONTRACT.md              # Hợp đồng giao diện giữa các module
├── include/                         # Toàn bộ tệp khai báo (.h, không dùng .hpp)
│   ├── core/
│   │   ├── models/Types.h           # Bản ghi dùng chung (LopHocPhan, HoSoSinhVien, ...)
│   │   ├── structures/              # HashTable, DoublyLinkedList, IndexedMaxHeap, Trie, UnionFind
│   │   ├── repositories/            # CourseStore, StudentStore, CurriculumStore
│   │   ├── modules/                 # MC1, MC2a, MC2b, YC1–YC5, OperationLog
│   │   └── coordinator/             # RegistrationSystem.h, BulkLoader.h
│   ├── persistence/                 # JsonLoader.h, JsonWriter.h
│   └── presentation/                # CliApp.h
├── src/                             # Toàn bộ tệp cài đặt (.cpp)
│   ├── main.cpp                     # Điểm khởi chạy CLI
│   ├── core/                        # structures/, repositories/, modules/, coordinator/
│   ├── persistence/                 # JsonLoader.cpp, JsonWriter.cpp
│   └── presentation/                # CliApp.cpp
├── tools/
│   ├── web_bridge.cpp               # Cầu nối C++ Core cho giao diện web
│   └── validate_fixtures.py         # Script kiểm tra chéo 4 file JSON trong data/fixtures/
├── web/                             # Giao diện web ĐKHP & trực quan hóa (HTML/CSS/JS + server.py)
│   └── README.md
├── data/
│   ├── fixtures/                    # 4 JSON mẫu (ctdt, lop_hoc_phan, ho_so_sv, quy_dinh_tuong_duong)
│   ├── input/                       # Thư mục dữ liệu đầu vào
│   └── output/                      # Thư mục xuất 5 file JSON đầu ra
├── tests/
│   ├── unit/                        # 14 file unit test
│   └── integration/                 # 3 file integration test
└── benchmark/                       # 6 mã nguồn benchmark + 5 CSV gốc + summary_5_members.csv
```

---

## 4. Hướng dẫn Build & Kiểm thử

Yêu cầu: Trình biên dịch hỗ trợ **C++17** (`g++` MinGW-W64 ≥ 12.x, MSYS2, MSVC hoặc Clang) và **CMake ≥ 3.16** (nếu dùng CTest). Chạy `web/server.py` và `validate_fixtures.py` cần **Python 3**.

### 4.1. Build & chạy toàn bộ 17 bài CTest (khuyến nghị)

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Danh sách 17 test target trong `CMakeLists.txt`:
`UnitSmokeTest`, `HashTableUnitTest`, `CourseStoreUnitTest`, `WaitlistUnitTest`, `IntegrationSmokeTest`, `CoreRegistrationIntegrationTest`, `IndexedMaxHeapUnitTest`, `OverloadManagerUnitTest`, `AlternativeSuggestionUnitTest`, `CapacityManagementIntegrationTest`, `UnionFindUnitTest`, `EquivalenceManagerUnitTest`, `JsonIoUnitTest`, `BulkLoaderUnitTest`, `PersistenceRoundtripIntegrationTest`, `TuongModulesUnitTest`, `TrieUnitTest`.

### 4.2. Biên dịch nhanh bằng `g++` (không cần CMake)

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$lib = (Get-ChildItem src/core/structures, src/core/repositories, src/core/modules, src/core/coordinator, src/persistence -Filter *.cpp | ForEach-Object { $_.FullName })

# Chạy CLI
g++ -std=c++17 -Wall -Wextra -Iinclude $lib src/presentation/CliApp.cpp src/main.cpp -o build/course_registration.exe
.\build\course_registration.exe

# Kiểm tra chéo dữ liệu mẫu JSON
python tools/validate_fixtures.py data/fixtures
```

---

## 5. Hướng dẫn chạy Giao diện Web ĐKHP

Chi tiết xem tại [web/README.md](web/README.md). Tóm tắt 2 bước trên Windows PowerShell:

```powershell
# Bước 1: Biên dịch web_bridge.exe
$srcs = @("tools/web_bridge.cpp") +
  (Get-ChildItem src/core/structures, src/core/repositories, src/core/modules, src/core/coordinator, src/persistence -Filter *.cpp | ForEach-Object { $_.FullName })
g++ -std=c++17 -Wall -Wextra -Iinclude $srcs -o build/web_bridge.exe

# Bước 2: Chạy server cục bộ (mặc định đọc data/fixtures -> xuất data/output)
python web/server.py
```

Mở trình duyệt tại `http://127.0.0.1:8080`. Giao diện hỗ trợ đầy đủ tab **Sinh viên**, **Phòng Đào tạo** (xem live `IndexedMaxHeap` + `Waitlist` FIFO), **Nhật ký thao tác** và **Benchmark (CSV)**.

---

## 6. Tóm tắt kết quả Benchmark thực tế (`N = 10.000` & `N = 100.000`)

Số liệu trích trực tiếp từ **5 tệp CSV gốc** trong thư mục `benchmark/` (không tính I/O trong vòng lặp đo):

| Module | Tệp CSV gốc | `N` | Baseline / Linear | Cấu trúc đã chọn | Ghi chú tăng tốc / kết quả |
| :--- | :--- | :---: | :---: | :---: | :--- |
| **MC1** (`HashTable`) | `benchmark/mc1_results.csv` | `10.000` | `74.175 ms` (`7417.460 ns`/op) | `0.374 ms` (`37.420 ns`/op) | **`198.222x`** (10.000 ops, `8017` hits) |
| **MC1** (`HashTable`) | `benchmark/mc1_results.csv` | `100.000` | `3938.967 ms` (`393896.720 ns`/op) | `1.339 ms` (`133.870 ns`/op) | **`2942.382x`** (`reserve`: `26.082 ms` vs `31.754 ms`) |
| **MC2a** (`std::map` — `TOTAL_800`) | `benchmark/mc2a_results.csv` | `10.000` | `144.532 ms` | `4.631 ms` (`5.789 µs`/op) | **`31.208x`** (800 truy vấn, 4 nhóm khoảng) |
| **MC2a** (`std::map` — `TOTAL_800`) | `benchmark/mc2a_results.csv` | `100.000` | `2218.513 ms` | `81.530 ms` (`101.912 µs`/op) | **`27.211x`** (nhóm rỗng đạt `2908.853x`) |
| **MC2b** (`IndexedMaxHeap`) | `benchmark/mc2b_results.csv` | `10.000` | `84.278 ms` (`8427.770 ns`/op) | `1.065 ms` (`106.510 ns`/op) | **`79.127x`** (10.000 ops hỗn hợp) |
| **MC2b** (`IndexedMaxHeap`) | `benchmark/mc2b_results.csv` | `100.000` | `855.880 ms` (`85587.960 ns`/op) | `3.054 ms` (`305.370 ns`/op) | **`280.276x`** (build `28.178 ms`) |
| **YC3** (`Trie` — `K = 10`) | `benchmark/yc3_results.csv` | `10.000` | `448.316 ms` | `11.088 ms` | **`40.43x`** (`37.981` hits, build `16.174 ms`) |
| **YC3** (`Trie` — `K = 10`) | `benchmark/yc3_results.csv` | `100.000` | `6026.645 ms` | `33.117 ms` | **`181.98x`** (`58.382` hits, build `203.989 ms`) |
| **YC5** (`UnionFind` DSU) | `benchmark/yc5_results.csv` | `10.000` | — | `12.844 ms` (`128.443 ns`/op) | 100.000 `isEquivalent`, `E = 7.500`, build `3.704 ms` |
| **YC5** (`UnionFind` DSU) | `benchmark/yc5_results.csv` | `100.000` | — | `12.911 ms` (`129.109 ns`/op) | Thời gian truy vấn gần như phẳng khi `V` tăng 10x |

---

## 7. Quy trình làm việc Git & Tài liệu chi tiết

Nhóm làm việc trên **1 nhánh duy nhất `main`**, chỉ sửa tệp thuộc phạm vi sở hữu và luôn `git pull --rebase origin main` trước khi push.

- [docs/DEVELOPMENT_GUIDE.md](docs/DEVELOPMENT_GUIDE.md)
- [docs/TASK_ASSIGNMENT.md](docs/TASK_ASSIGNMENT.md)
- [docs/DATA_SCHEMA.md](docs/DATA_SCHEMA.md)
- [docs/API_CONTRACT.md](docs/API_CONTRACT.md)
- [web/README.md](web/README.md)
