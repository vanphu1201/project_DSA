#include "core/modules/CourseGroupIndex.hpp"

// Owner: Cao Chí Tường (TUO-02)

namespace dsa {

bool CourseGroupIndex::addClass(LopHocPhan* lop) {
    // TODO(TUO-02)
    (void)lop;
    return false;
}

bool CourseGroupIndex::removeClass(const std::string& maMon, const std::string& maLop) {
    // TODO(TUO-02)
    (void)maMon;
    (void)maLop;
    return false;
}

std::vector<LopHocPhan*> CourseGroupIndex::getClassesByCourse(const std::string& maMon) const {
    // TODO(TUO-02)
    (void)maMon;
    return {};
}

}  // namespace dsa
