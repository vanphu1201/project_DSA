#include "core/repositories/CourseStore.hpp"

// Owner: Trần Văn Phú (PHU-02)

namespace dsa {

LopHocPhan* CourseStore::findClass(const std::string& maLop) {
    // TODO(PHU-02)
    (void)maLop;
    return nullptr;
}

const LopHocPhan* CourseStore::findClass(const std::string& maLop) const {
    // TODO(PHU-02)
    (void)maLop;
    return nullptr;
}

LopHocPhan* CourseStore::insertClass(const LopHocPhan& lop) {
    // TODO(PHU-02): Cấp phát duy nhất tại đây và lưu con trỏ trong HashTable<LopHocPhan*>
    (void)lop;
    return nullptr;
}

bool CourseStore::removeClass(const std::string& maLop) {
    // TODO(PHU-02): Chỉ gọi sau khi Core đã gỡ hết tham chiếu ở các chỉ mục phụ
    (void)maLop;
    return false;
}

}  // namespace dsa
