#include "core/modules/CourseLookup.h"

// Owner: Trần Văn Phú (PHU-02 — MC1)

namespace dsa {

CourseLookup::CourseLookup() : ownedStore_(), store_(&ownedStore_) {}

CourseLookup::CourseLookup(CourseStore& externalStore) : ownedStore_(), store_(&externalStore) {}

CourseLookup::~CourseLookup() = default;

LopHocPhan* CourseLookup::findClass(const std::string& maLop) {
    return store_->findClass(maLop);
}

const LopHocPhan* CourseLookup::findClass(const std::string& maLop) const {
    return store_->findClass(maLop);
}

bool CourseLookup::insertClass(const LopHocPhan& lop) {
    return store_->insertClass(lop) != nullptr;
}

bool CourseLookup::removeClass(const std::string& maLop) {
    return store_->removeClass(maLop);
}

bool CourseLookup::contains(const std::string& maLop) const {
    return store_->contains(maLop);
}

void CourseLookup::reserve(std::size_t expectedCount) {
    store_->reserve(expectedCount);
}

std::size_t CourseLookup::size() const {
    return store_->size();
}

}  // namespace dsa
