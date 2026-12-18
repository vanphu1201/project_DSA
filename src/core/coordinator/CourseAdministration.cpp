#include "core/coordinator/RegistrationSystem.hpp"

// Owner: Cao Chí Tường (TUO-05)

namespace dsa {

OperationResult RegistrationSystem::openClass(const LopHocPhan& lop) {
    // TODO(TUO-05): Tạo bản ghi qua MC1 -> gắn MC2a, nhóm MaMon, YC3 -> log
    (void)lop;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::openClass chưa cài đặt"};
}

OperationResult RegistrationSystem::updateClass(const LopHocPhan& lop) {
    // TODO(TUO-05): Chỉ sửa lịch khi điều kiện D2 cho phép; đồng bộ các chỉ mục
    (void)lop;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::updateClass chưa cài đặt"};
}

}  // namespace dsa
