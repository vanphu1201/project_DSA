# Hệ thống Quản lý Đăng ký Học phần (DSA)

Repository chuẩn C++17 (CMake & MinGW-W64 g++) cho đồ án Cấu trúc dữ liệu & Giải thuật theo tài liệu phân công và đặc tả D2/D3.

## 1. Thành viên và Phạm vi sở hữu

| Thành viên | Module chính | Phạm vi tệp sở hữu |
| :--- | :--- | :--- |
| **Trần Văn Phú** | MC1, YC1 & Core | `structures/HashTable.{h,cpp}`, `structures/DoublyLinkedList.{h,cpp}`, `repositories/CourseStore.*`, `modules/CourseLookup.*`, `modules/Waitlist.*`, `coordinator/RegistrationSystem.h`, `coordinator/Registration.cpp`, `models/Types.h`, `CMakeLists.txt` |
| **Cao Chí Tường** | MC2a, YC2 & Hồ sơ/CTĐT | `repositories/StudentStore.*`, `repositories/CurriculumStore.*`, `modules/CourseRangeIndex.*`, `modules/CourseGroupIndex.*`, `modules/EligibilityChecker.*`, `modules/ScheduleBitmask.*`, `coordinator/CourseAdministration.cpp` |
| **Nguyễn Xuân Đồng** | MC2b, YC4 & Chỉ tiêu | `structures/IndexedMaxHeap.*`, `modules/OverloadManager.*`, `modules/AlternativeSuggestion.*`, `coordinator/CapacityManagement.cpp` |
| **Trần Thành Công** | YC3, Presentation & Web | `structures/Trie.*`, `modules/PrefixSearch.*`, `src/presentation/*`, `web/*`, `benchmark/*` |
| **Trần Gia Huy** | YC5, Persistence & Bulk Load | `structures/UnionFind.*`, `modules/EquivalenceManager.*`, `modules/OperationLog.*`, `src/persistence/*`, `coordinator/BulkLoader.*`, `docs/DATA_SCHEMA.md` |

## 2. Cấu trúc thư mục

```text
project_DSA/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── Phan_cong_va_quy_chuan_trien_khai_DSA.pdf
├── docs/
│   ├── DEVELOPMENT_GUIDE.md     # Quy chuẩn kiến trúc & Git 1 nhánh main
│   ├── TASK_ASSIGNMENT.md       # Bảng đầu việc PHU/TUO/DON/CON/HUY & M0-M4
│   ├── DATA_SCHEMA.md           # Schema bản ghi, JSON 4 in / 5 out, Bulk Load
│   └── API_CONTRACT.md          # Hợp đồng giao diện public giữa các module
├── include/                     # Toàn bộ tệp khai báo (.h)
│   ├── core/
│   │   ├── models/Types.h       # Bản ghi dùng chung
│   │   ├── structures/          # HashTable.h, DoublyLinkedList.h, IndexedMaxHeap.h, Trie.h, UnionFind.h
│   │   ├── repositories/        # CourseStore.h, StudentStore.h, CurriculumStore.h
│   │   ├── modules/             # MC1, MC2a/b, YC1-5, OperationLog (.h)
│   │   └── coordinator/         # RegistrationSystem.h, BulkLoader.h
│   ├── persistence/             # JsonLoader.h, JsonWriter.h
│   └── presentation/            # CliApp.h
├── src/                         # Toàn bộ tệp cài đặt (.cpp)
│   ├── main.cpp                 # Điểm khởi chạy CLI
│   ├── core/
│   │   ├── structures/          # HashTable.cpp, DoublyLinkedList.cpp, IndexedMaxHeap.cpp, Trie.cpp, UnionFind.cpp
│   │   ├── repositories/        # CourseStore.cpp, StudentStore.cpp, CurriculumStore.cpp
│   │   ├── modules/             # MC1, MC2a/b, YC1-5, OperationLog (.cpp)
│   │   └── coordinator/         # Registration.cpp, CourseAdministration.cpp, CapacityManagement.cpp, BulkLoader.cpp
│   ├── persistence/             # JsonLoader.cpp, JsonWriter.cpp
│   └── presentation/            # CliApp.cpp
├── web/                         # Giao diện trực quan hóa & biểu đồ (Công)
├── data/
│   ├── input/                   # 4 JSON đầu vào
│   ├── output/                  # 5 JSON đầu ra (không commit file sinh ra)
│   └── fixtures/                # Bộ dữ liệu mẫu nhỏ dùng chung
├── tests/
│   ├── unit/                    # Unit test từng DSA/module
│   └── integration/             # Integration test các luồng phối hợp
└── benchmark/                   # Harness đo hiệu năng C++ (steady_clock)
```

## 3. Hướng dẫn Build & Test

Yêu cầu: Trình biên dịch hỗ trợ **C++17** (`g++` MinGW-W64 >= 12.x hoặc MSVC/Clang) và **CMake >= 3.16** (khuyến nghị).

### Cách 1: Dùng CMake (nếu máy đã cài CMake)

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
.\build\course_registration.exe
```

### Cách 2: Biên dịch trực tiếp bằng `g++` (MinGW-W64)

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$coreSources = @(
  "src/core/structures/HashTable.cpp",
  "src/core/structures/DoublyLinkedList.cpp",
  "src/core/structures/IndexedMaxHeap.cpp",
  "src/core/structures/Trie.cpp",
  "src/core/structures/UnionFind.cpp",
  "src/core/repositories/CourseStore.cpp",
  "src/core/repositories/StudentStore.cpp",
  "src/core/repositories/CurriculumStore.cpp",
  "src/core/modules/CourseLookup.cpp",
  "src/core/modules/Waitlist.cpp",
  "src/core/modules/CourseRangeIndex.cpp",
  "src/core/modules/CourseGroupIndex.cpp",
  "src/core/modules/EligibilityChecker.cpp",
  "src/core/modules/ScheduleBitmask.cpp",
  "src/core/modules/OverloadManager.cpp",
  "src/core/modules/AlternativeSuggestion.cpp",
  "src/core/modules/PrefixSearch.cpp",
  "src/core/modules/EquivalenceManager.cpp",
  "src/core/modules/OperationLog.cpp",
  "src/core/coordinator/Registration.cpp",
  "src/core/coordinator/CourseAdministration.cpp",
  "src/core/coordinator/CapacityManagement.cpp",
  "src/core/coordinator/BulkLoader.cpp",
  "src/persistence/JsonLoader.cpp",
  "src/persistence/JsonWriter.cpp",
  "src/presentation/CliApp.cpp"
)

g++ -std=c++17 -Wall -Wextra -Iinclude $coreSources src/main.cpp -o build/course_registration.exe
g++ -std=c++17 -Wall -Wextra -Iinclude $coreSources tests/unit/test_smoke.cpp -o build/test_unit_smoke.exe
g++ -std=c++17 -Wall -Wextra -Iinclude $coreSources tests/integration/test_integration_smoke.cpp -o build/test_integration_smoke.exe
g++ -std=c++17 -Wall -Wextra -Iinclude $coreSources benchmark/benchmark_main.cpp -o build/course_registration_bench.exe

.\build\test_unit_smoke.exe
.\build\test_integration_smoke.exe
.\build\course_registration.exe
```

## 4. Quy trình làm việc Git (1 nhánh duy nhất `main`)

Nhóm thống nhất dùng **1 nhánh duy nhất `main`** để đơn giản hóa đồng bộ cho dự án nhỏ. Để tránh xung đột khi cả 5 người cùng push lên `main`:

1. **Luôn kéo code mới nhất trước khi code và trước khi push:**
   ```powershell
   git pull --rebase origin main
   ```
2. **Chỉ sửa tệp thuộc phạm vi sở hữu của mình** (xem bảng ở mục 1).
3. **Các tệp dùng chung** (`include/core/models/Types.h`, `include/core/coordinator/RegistrationSystem.h`, `CMakeLists.txt`, `docs/DATA_SCHEMA.md`, `docs/API_CONTRACT.md`): trao đổi với người quản lý (Phú/Huy) và cả nhóm trước khi sửa.
4. **Build và chạy test xanh** trước khi commit.
5. **Commit theo quy ước rõ mục tiêu:**
   ```powershell
   git add <cac-tep-thuoc-pham-vi>
   git commit -m "feat(mc1): implement HashTable separate chaining"
   git pull --rebase origin main
   git push origin main
   ```

## 5. Tài liệu chi tiết

- [docs/DEVELOPMENT_GUIDE.md](docs/DEVELOPMENT_GUIDE.md)
- [docs/TASK_ASSIGNMENT.md](docs/TASK_ASSIGNMENT.md)
- [docs/DATA_SCHEMA.md](docs/DATA_SCHEMA.md)
- [docs/API_CONTRACT.md](docs/API_CONTRACT.md)
