#include "core/repositories/CourseStore.h"

#include <utility>

// Owner: Trần Văn Phú (PHU-02)

namespace dsa {

CourseStore::CourseStore() = default;

CourseStore::~CourseStore() {
    clear();
}

CourseStore::CourseStore(CourseStore&& other) noexcept : index_(std::move(other.index_)) {}

CourseStore& CourseStore::operator=(CourseStore&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    clear();
    index_ = std::move(other.index_);
    return *this;
}

LopHocPhan* CourseStore::findClass(const std::string& maLop) {
    LopHocPhan** ptr = index_.findValue(maLop);
    return ptr != nullptr ? *ptr : nullptr;
}

const LopHocPhan* CourseStore::findClass(const std::string& maLop) const {
    LopHocPhan* const* ptr = index_.findValue(maLop);
    return ptr != nullptr ? *ptr : nullptr;
}

LopHocPhan* CourseStore::insertClass(const LopHocPhan& lop) {
    if (lop.maLop.empty() || index_.contains(lop.maLop)) {
        return nullptr;
    }

    // Cấp phát duy nhất tại đây; các chỉ mục phụ chỉ giữ tham chiếu con trỏ này.
    LopHocPhan* record = new LopHocPhan(lop);
    if (!index_.insert(lop.maLop, record)) {
        delete record;
        return nullptr;
    }
    return record;
}

bool CourseStore::removeClass(const std::string& maLop) {
    LopHocPhan** ptr = index_.findValue(maLop);
    if (ptr == nullptr) {
        return false;
    }

    // Gỡ ánh xạ khỏi HashTable trước khi giải phóng bản ghi gốc.
    LopHocPhan* record = *ptr;
    index_.remove(maLop);
    delete record;
    return true;
}

bool CourseStore::contains(const std::string& maLop) const {
    return index_.contains(maLop);
}

void CourseStore::reserve(std::size_t expectedCount) {
    index_.reserve(expectedCount);
}

void CourseStore::clear() {
    index_.forEach([](const std::string&, LopHocPhan*& record) {
        delete record;
        record = nullptr;
    });
    index_.clear();
}

std::size_t CourseStore::size() const {
    return index_.size();
}

bool CourseStore::empty() const {
    return index_.empty();
}

void CourseStore::forEach(const std::function<void(const std::string&, LopHocPhan*)>& visitor) {
    if (!visitor) {
        return;
    }
    index_.forEach([&visitor](const std::string& key, LopHocPhan*& record) {
        visitor(key, record);
    });
}

void CourseStore::forEach(
    const std::function<void(const std::string&, const LopHocPhan*)>& visitor) const {
    if (!visitor) {
        return;
    }
    index_.forEach([&visitor](const std::string& key, LopHocPhan* const& record) {
        visitor(key, record);
    });
}

}  // namespace dsa
