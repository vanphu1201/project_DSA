#include "core/structures/HashTable.h"

#include "core/models/Types.h"

#include <limits>
#include <utility>
#include <vector>

// Owner: Trần Văn Phú (PHU-01)

namespace dsa {

template <typename V>
HashTable<V>::HashTable() : buckets_(kDefaultBuckets, nullptr), size_(0) {}

template <typename V>
HashTable<V>::HashTable(std::size_t initialBuckets)
    : buckets_(nextPowerOfTwo(initialBuckets < kDefaultBuckets ? kDefaultBuckets : initialBuckets),
               nullptr),
      size_(0) {}

template <typename V>
HashTable<V>::~HashTable() {
    clear();
}

template <typename V>
HashTable<V>::HashTable(HashTable&& other) noexcept
    : buckets_(std::move(other.buckets_)), size_(other.size_) {
    other.buckets_.clear();
    other.size_ = 0;
}

template <typename V>
HashTable<V>& HashTable<V>::operator=(HashTable&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    clear();
    buckets_ = std::move(other.buckets_);
    size_ = other.size_;
    other.buckets_.clear();
    other.size_ = 0;
    return *this;
}

template <typename V>
std::uint64_t HashTable<V>::hashKey(const std::string& key) {
    // FNV-1a 64-bit: phân tán bit tốt cho mã lớp/mã sinh viên có chung tiền tố.
    constexpr std::uint64_t kFnvOffset = 14695981039346656037ULL;
    constexpr std::uint64_t kFnvPrime = 1099511628211ULL;
    std::uint64_t hash = kFnvOffset;
    for (unsigned char c : key) {
        hash ^= static_cast<std::uint64_t>(c);
        hash *= kFnvPrime;
    }
    return hash;
}

template <typename V>
std::size_t HashTable<V>::nextPowerOfTwo(std::size_t n) {
    std::size_t p = kDefaultBuckets;
    while (p < n && p <= std::numeric_limits<std::size_t>::max() / 2) {
        p *= 2;
    }
    return p;
}

template <typename V>
void HashTable<V>::rehash(std::size_t newBucketCount) {
    if (newBucketCount <= buckets_.size()) {
        return;
    }

    std::vector<Node*> newBuckets(newBucketCount, nullptr);
    for (Node* head : buckets_) {
        Node* curr = head;
        while (curr != nullptr) {
            // Tách node cũ và nối trực tiếp vào bucket mới (không new/delete/copy node).
            Node* nextNode = curr->next;
            const std::size_t idx = static_cast<std::size_t>(hashKey(curr->key) % newBucketCount);
            curr->next = newBuckets[idx];
            newBuckets[idx] = curr;
            curr = nextNode;
        }
    }
    buckets_.swap(newBuckets);
}

template <typename V>
bool HashTable<V>::insert(const std::string& key, const V& value) {
    if (buckets_.empty()) {
        buckets_.assign(kDefaultBuckets, nullptr);
    }

    const std::size_t initialIdx = static_cast<std::size_t>(hashKey(key) % buckets_.size());
    for (Node* curr = buckets_[initialIdx]; curr != nullptr; curr = curr->next) {
        if (curr->key == key) {
            // Từ chối khóa trùng, giữ nguyên giá trị cũ.
            return false;
        }
    }

    if (static_cast<double>(size_ + 1) > static_cast<double>(buckets_.size()) * kMaxLoadFactor) {
        rehash(nextPowerOfTwo(buckets_.size() * 2));
    }

    const std::size_t idx = static_cast<std::size_t>(hashKey(key) % buckets_.size());
    Node* node = new Node{key, value, buckets_[idx]};
    buckets_[idx] = node;
    ++size_;
    return true;
}

template <typename V>
V* HashTable<V>::findValue(const std::string& key) {
    if (buckets_.empty()) {
        return nullptr;
    }

    const std::size_t idx = static_cast<std::size_t>(hashKey(key) % buckets_.size());
    for (Node* curr = buckets_[idx]; curr != nullptr; curr = curr->next) {
        if (curr->key == key) {
            return &curr->value;
        }
    }
    return nullptr;
}

template <typename V>
const V* HashTable<V>::findValue(const std::string& key) const {
    if (buckets_.empty()) {
        return nullptr;
    }

    const std::size_t idx = static_cast<std::size_t>(hashKey(key) % buckets_.size());
    for (const Node* curr = buckets_[idx]; curr != nullptr; curr = curr->next) {
        if (curr->key == key) {
            return &curr->value;
        }
    }
    return nullptr;
}

template <typename V>
bool HashTable<V>::remove(const std::string& key) {
    if (buckets_.empty()) {
        return false;
    }

    const std::size_t idx = static_cast<std::size_t>(hashKey(key) % buckets_.size());
    Node* prev = nullptr;
    Node* curr = buckets_[idx];
    while (curr != nullptr) {
        if (curr->key == key) {
            if (prev == nullptr) {
                buckets_[idx] = curr->next;
            } else {
                prev->next = curr->next;
            }
            delete curr;
            --size_;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

template <typename V>
bool HashTable<V>::contains(const std::string& key) const {
    return findValue(key) != nullptr;
}

template <typename V>
void HashTable<V>::reserve(std::size_t expectedCount) {
    if (expectedCount == 0) {
        return;
    }

    const std::size_t needed =
        static_cast<std::size_t>(static_cast<double>(expectedCount) / kMaxLoadFactor) + 1;
    const std::size_t target = nextPowerOfTwo(needed < kDefaultBuckets ? kDefaultBuckets : needed);
    if (buckets_.empty()) {
        buckets_.assign(target, nullptr);
    } else {
        rehash(target);
    }
}

template <typename V>
void HashTable<V>::clear() {
    for (Node*& head : buckets_) {
        Node* curr = head;
        while (curr != nullptr) {
            Node* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        head = nullptr;
    }
    size_ = 0;
}

template <typename V>
std::size_t HashTable<V>::size() const {
    return size_;
}

template <typename V>
bool HashTable<V>::empty() const {
    return size_ == 0;
}

template <typename V>
std::size_t HashTable<V>::bucketCount() const {
    return buckets_.size();
}

template <typename V>
void HashTable<V>::forEach(const std::function<void(const std::string&, V&)>& visitor) {
    if (!visitor) {
        return;
    }
    for (Node* head : buckets_) {
        for (Node* curr = head; curr != nullptr; curr = curr->next) {
            visitor(curr->key, curr->value);
        }
    }
}

template <typename V>
void HashTable<V>::forEach(const std::function<void(const std::string&, const V&)>& visitor) const {
    if (!visitor) {
        return;
    }
    for (const Node* head : buckets_) {
        for (const Node* curr = head; curr != nullptr; curr = curr->next) {
            visitor(curr->key, curr->value);
        }
    }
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
