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
    HashTable() = default;
    ~HashTable() = default;

    bool insert(const std::string& key, const V& value) {
        // TODO(PHU-01): Cài đặt Separate Chaining HashTable
        (void)key;
        (void)value;
        return false;
    }

    V* findValue(const std::string& key) {
        // TODO(PHU-01): Trả về địa chỉ trường value trong nút hoặc nullptr nếu không tồn tại
        (void)key;
        return nullptr;
    }

    const V* findValue(const std::string& key) const {
        // TODO(PHU-01)
        (void)key;
        return nullptr;
    }

    bool remove(const std::string& key) {
        // TODO(PHU-01)
        (void)key;
        return false;
    }

    bool contains(const std::string& key) const {
        // TODO(PHU-01)
        (void)key;
        return false;
    }

    void reserve(std::size_t expectedCount) {
        // TODO(PHU-01): Cấp phát trước bucket và rehash nút tại chỗ
        (void)expectedCount;
    }

    std::size_t size() const {
        // TODO(PHU-01)
        return size_;
    }

private:
    std::size_t size_ = 0;
};

}  // namespace dsa
