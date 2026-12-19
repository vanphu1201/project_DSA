#pragma once

// Owner: Trần Văn Phú (PHU-02 — MC1)

#include "core/models/Types.h"
#include "core/repositories/CourseStore.h"

#include <cstddef>
#include <string>

namespace dsa {

class CourseLookup {
public:
    CourseLookup();
    explicit CourseLookup(CourseStore& externalStore);
    ~CourseLookup();

    CourseLookup(const CourseLookup&) = delete;
    CourseLookup& operator=(const CourseLookup&) = delete;

    LopHocPhan* findClass(const std::string& maLop);
    const LopHocPhan* findClass(const std::string& maLop) const;
    bool insertClass(const LopHocPhan& lop);
    bool removeClass(const std::string& maLop);
    bool contains(const std::string& maLop) const;

    void reserve(std::size_t expectedCount);
    std::size_t size() const;

private:
    CourseStore ownedStore_;
    CourseStore* store_;
};

}  // namespace dsa
