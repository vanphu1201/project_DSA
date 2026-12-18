#include "core/modules/CourseRangeIndex.hpp"

// Owner: Cao Chí Tường (TUO-01 — MC2a)

namespace dsa {

bool CourseRangeIndex::insert(LopHocPhan* lop) {
    // TODO(TUO-01)
    (void)lop;
    return false;
}

bool CourseRangeIndex::remove(const std::string& maMon, const std::string& maLop) {
    // TODO(TUO-01)
    (void)maMon;
    (void)maLop;
    return false;
}

std::vector<LopHocPhan*> CourseRangeIndex::rangeQuery(const std::string& startCode,
                                                      const std::string& endCode) const {
    // TODO(TUO-01): Truy vấn đoạn đóng [startCode, endCode], gồm cả lớp OPEN và CLOSED
    (void)startCode;
    (void)endCode;
    return {};
}

}  // namespace dsa
