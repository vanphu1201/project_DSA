#pragma once

// Owner: Trần Văn Phú (PHU-01)
// Separate Chaining HashTable với quy tắc:
// - Rehash chỉ thay mảng bucket và nối lại các nút cũ tại chỗ.
// - Địa chỉ trường V* trả về từ findValue() giữ nguyên qua rehash (chỉ mất hiệu lực khi remove).

#include <cstddef>
#include <string>

namespace dsa {

template <typename V>
class HashTable {
public:
    HashTable();
    ~HashTable();

    bool insert(const std::string& key, const V& value);
    V* findValue(const std::string& key);
    const V* findValue(const std::string& key) const;
    bool remove(const std::string& key);
    bool contains(const std::string& key) const;
    void reserve(std::size_t expectedCount);
    std::size_t size() const;

private:
    std::size_t size_ = 0;
};

}  // namespace dsa
