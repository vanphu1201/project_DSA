# Giao diện trực quan hóa & Biểu đồ (CON-05, CON-06)

- **Chủ sở hữu:** Trần Thành Công
- **Phạm vi:**
  - Hiển thị snapshot `IndexedMaxHeap` (`index`, `MaLop`, `waitlist_size`, ánh xạ) và `Waitlist` DLL (`MSSV`, node id).
  - Thể hiện sự kiện `sift`, `FIFO`, xóa dây chuyền theo trace xuất từ Core C++.
  - Tổng hợp biểu đồ Benchmark cho MC1, MC2a, MC2b, YC3 từ số liệu đo C++ của từng chủ module.
- **Lưu ý:** Trình duyệt không tự cài đặt Heap, Trie, HashTable hay tính lại điều kiện đăng ký; trực quan hóa chỉ dùng fixture nhỏ (`5-15` phần tử).
