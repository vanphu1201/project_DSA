#include "core/structures/HashTable.h"

#include "core/models/Types.h"

#include <vector>

// Owner: Trần Văn Phú (PHU-01)

namespace dsa {

template <typename V>
HashTable<V>::HashTable() = default;

template <typename V>
HashTable<V>::~HashTable() = default;

template <typename V>
bool HashTable<V>::insert(const std::string& key, const V& value) {
    // TODO(PHU-01): Cài đặt Separate Chaining HashTable
    (void)key;
    (void)value;
    return false;
}

template <typename V>
V* HashTable<V>::findValue(const std::string& key) {
    // TODO(PHU-01): Trả về địa chỉ trường value trong nút hoặc nullptr nếu không tồn tại
    (void)key;
    return nullptr;
}

template <typename V>
const V* HashTable<V>::findValue(const std::string& key) const {
    // TODO(PHU-01)
    (void)key;
    return nullptr;
}

template <typename V>
bool HashTable<V>::remove(const std::string& key) {
    // TODO(PHU-01)
    (void)key;
    return false;
}

template <typename V>
bool HashTable<V>::contains(const std::string& key) const {
    // TODO(PHU-01)
    (void)key;
    return false;
}

template <typename V>
void HashTable<V>::reserve(std::size_t expectedCount) {
    // TODO(PHU-01): Cấp phát trước bucket và rehash nút tại chỗ
    (void)expectedCount;
}

template <typename V>
std::size_t HashTable<V>::size() const {
    // TODO(PHU-01)
    return size_;
}

// Explicit template instantiations for all value types used across the project.
template class HashTable<LopHocPhan*>;
template class HashTable<WaitlistNode*>;
template class HashTable<HoSoSinhVien*>;
template class HashTable<int>;
template class HashTable<std::string>;
template class HashTable<std::vector<LopHocPhan*>>;
template class HashTable<std::vector<std::string>>;

}  // namespace dsa
