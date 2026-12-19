#pragma once

// Owner: Trần Văn Phú (PHU-01)
// Separate Chaining HashTable với quy tắc:
// - Rehash chỉ thay mảng bucket và nối lại các nút cũ tại chỗ.
// - Địa chỉ trường V* trả về từ findValue() giữ nguyên qua rehash (chỉ mất hiệu lực khi remove).

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace dsa {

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
    V* findValue(const std::string& key);
    const V* findValue(const std::string& key) const;
    bool remove(const std::string& key);
    bool contains(const std::string& key) const;
    void reserve(std::size_t expectedCount);
    void clear();

    std::size_t size() const;
    bool empty() const;
    std::size_t bucketCount() const;

    void forEach(const std::function<void(const std::string&, V&)>& visitor);
    void forEach(const std::function<void(const std::string&, const V&)>& visitor) const;

private:
    struct Node {
        std::string key;
        V value;
        Node* next;
    };

    static constexpr std::size_t kDefaultBuckets = 16;
    static constexpr double kMaxLoadFactor = 0.75;

    static std::uint64_t hashKey(const std::string& key);
    static std::size_t nextPowerOfTwo(std::size_t n);
    void rehash(std::size_t newBucketCount);

    std::vector<Node*> buckets_;
    std::size_t size_;
};

}  // namespace dsa
