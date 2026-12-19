#include "core/repositories/StudentStore.h"

#include <utility>

// Owner: Cao Chí Tường (TUO-02)

namespace dsa {

StudentStore::StudentStore() = default;

StudentStore::~StudentStore() {
    clear();
}

StudentStore::StudentStore(StudentStore&& other) noexcept : index_(std::move(other.index_)) {}

StudentStore& StudentStore::operator=(StudentStore&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    clear();
    index_ = std::move(other.index_);
    return *this;
}

HoSoSinhVien* StudentStore::findStudent(const std::string& mssv) {
    if (mssv.empty()) {
        return nullptr;
    }
    HoSoSinhVien** ptr = index_.findValue(mssv);
    return ptr != nullptr ? *ptr : nullptr;
}

const HoSoSinhVien* StudentStore::findStudent(const std::string& mssv) const {
    if (mssv.empty()) {
        return nullptr;
    }
    HoSoSinhVien* const* ptr = index_.findValue(mssv);
    return ptr != nullptr ? *ptr : nullptr;
}

bool StudentStore::upsertStudent(const HoSoSinhVien& sv) {
    if (sv.mssv.empty()) {
        return false;
    }

    HoSoSinhVien** existing = index_.findValue(sv.mssv);
    if (existing != nullptr) {
        if (*existing != nullptr) {
            **existing = sv;
        } else {
            *existing = new HoSoSinhVien(sv);
        }
        return true;
    }

    HoSoSinhVien* record = new HoSoSinhVien(sv);
    if (!index_.insert(sv.mssv, record)) {
        delete record;
        return false;
    }
    return true;
}

bool StudentStore::removeStudent(const std::string& mssv) {
    if (mssv.empty()) {
        return false;
    }
    HoSoSinhVien** ptr = index_.findValue(mssv);
    if (ptr == nullptr) {
        return false;
    }

    HoSoSinhVien* record = *ptr;
    index_.remove(mssv);
    delete record;
    return true;
}

bool StudentStore::contains(const std::string& mssv) const {
    if (mssv.empty()) {
        return false;
    }
    return index_.contains(mssv);
}

void StudentStore::reserve(std::size_t expectedCount) {
    index_.reserve(expectedCount);
}

void StudentStore::clear() {
    index_.forEach([](const std::string&, HoSoSinhVien*& record) {
        delete record;
        record = nullptr;
    });
    index_.clear();
}

std::size_t StudentStore::size() const {
    return index_.size();
}

bool StudentStore::empty() const {
    return index_.empty();
}

void StudentStore::forEach(const std::function<void(const std::string&, HoSoSinhVien*)>& visitor) {
    if (!visitor) {
        return;
    }
    index_.forEach([&visitor](const std::string& key, HoSoSinhVien*& record) {
        visitor(key, record);
    });
}

void StudentStore::forEach(
    const std::function<void(const std::string&, const HoSoSinhVien*)>& visitor) const {
    if (!visitor) {
        return;
    }
    index_.forEach([&visitor](const std::string& key, HoSoSinhVien* const& record) {
        visitor(key, record);
    });
}

}  // namespace dsa
