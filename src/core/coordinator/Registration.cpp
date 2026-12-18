#include "core/coordinator/RegistrationSystem.hpp"

// Owner: Trần Văn Phú (PHU-04, PHU-05)

namespace dsa {

OperationResult RegistrationSystem::registerCourse(const std::string& mssv,
                                                   const std::string& maLop) {
    // TODO(PHU-04): YC2/YC5 kiểm tra -> cập nhật MC1/hồ sơ -> YC1 xóa dây chuyền -> MC2b & YC3 -> log
    (void)mssv;
    (void)maLop;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::registerCourse chưa cài đặt"};
}

OperationResult RegistrationSystem::joinWaitlist(const std::string& mssv,
                                                 const std::string& maLop,
                                                 const std::string& timestamp) {
    // TODO(PHU-04): Kiểm tra trạng thái OPEN & điều kiện -> YC1 + hồ sơ + waitlistSize -> MC2b -> log
    (void)mssv;
    (void)maLop;
    (void)timestamp;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::joinWaitlist chưa cài đặt"};
}

OperationResult RegistrationSystem::leaveWaitlist(const std::string& mssv,
                                                  const std::string& maLop) {
    // TODO(PHU-04): Từ chối nếu lớp CLOSED; cập nhật YC1, hồ sơ, MC2b -> log
    (void)mssv;
    (void)maLop;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::leaveWaitlist chưa cài đặt"};
}

OperationResult RegistrationSystem::cancelRegistration(const std::string& mssv,
                                                        const std::string& maLop) {
    // TODO(PHU-04): Cập nhật sĩ số/tín chỉ/TKB -> xét đôn FIFO -> xóa dây chuyền -> đồng bộ MC2b/YC3 -> log
    (void)mssv;
    (void)maLop;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::cancelRegistration chưa cài đặt"};
}

OperationResult RegistrationSystem::cancelClass(const std::string& maLop) {
    // TODO(PHU-05): Gỡ tham chiếu MC2a/MC2b/YC3/nhóm MaMon -> dọn Waitlist/hồ sơ -> MC1 giải phóng cuối cùng
    (void)maLop;
    return {false, "NOT_IMPLEMENTED", "RegistrationSystem::cancelClass chưa cài đặt"};
}

}  // namespace dsa
