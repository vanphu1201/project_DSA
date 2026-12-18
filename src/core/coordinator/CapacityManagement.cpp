#include "core/coordinator/RegistrationSystem.hpp"

// Owner: Nguyễn Xuân Đồng (DON-04, DON-05)

namespace dsa {

OperationResult RegistrationSystem::closeClass(const std::string& maLop) {
    // TODO(DON-05): Chuyển CLOSED, gỡ MC2b, cập nhật khả dụng YC3; giữ hàng chờ theo quy tắc CLOSED
    (void)maLop;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::closeClass chưa cài đặt"};
}

OperationResult RegistrationSystem::increaseCapacity(const std::string& maLop, int newCapacity) {
    // TODO(DON-05): Tăng chỉ tiêu -> gọi luồng xét đôn FIFO của Phú -> đồng bộ MC2b/YC3 -> log
    (void)maLop;
    (void)newCapacity;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::increaseCapacity chưa cài đặt"};
}

OperationResult RegistrationSystem::confirmAlternativeRegistration(
    const std::string& mssv,
    const std::string& maLopThayThe) {
    // TODO(DON-04): Tái kiểm tra và gọi lại luồng registerCourse chung; không sao chép nghiệp vụ
    (void)mssv;
    (void)maLopThayThe;
    return {false, "NOT_IMPLEMENTED",
            "RegistrationSystem::confirmAlternativeRegistration chưa cài đặt"};
}

}  // namespace dsa
