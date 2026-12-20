#include "core/coordinator/RegistrationSystem.h"

#include <cctype>
#include <cstddef>

// Owner: Cao Chí Tường (TUO-05)

namespace dsa {

namespace {

bool isBlank(const std::string& text) {
    for (char ch : text) {
        if (std::isspace(static_cast<unsigned char>(ch)) == 0) {
            return false;
        }
    }
    return true;
}

bool isSameSchedule(const std::vector<KhungGioHoc>& a, const std::vector<KhungGioHoc>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].thu != b[i].thu || a[i].tietBatDau != b[i].tietBatDau ||
            a[i].tietKetThuc != b[i].tietKetThuc) {
            return false;
        }
    }
    return true;
}

}  // namespace

OperationResult RegistrationSystem::openClass(const LopHocPhan& lop) {
    if (isBlank(lop.maLop) || isBlank(lop.maMon)) {
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "INVALID_CLASS");
        return {false, "INVALID_CLASS", "Ma lop va ma mon khong duoc rong"};
    }
    if (lop.tinChi < 0) {
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "INVALID_CREDITS");
        return {false, "INVALID_CREDITS", "So tin chi phai >= 0"};
    }
    if (lop.chiTieu <= 0) {
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "INVALID_CAPACITY");
        return {false, "INVALID_CAPACITY", "Chi tieu phai > 0"};
    }
    if (!ScheduleBitmask::isValidSchedule(lop.lichHoc)) {
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "INVALID_SCHEDULE");
        return {false, "INVALID_SCHEDULE", "Lich hoc cua lop khong hop le"};
    }

    // Tạo bản sao sạch, reset trạng thái vận hành trước khi chèn vào CourseStore (MC1).
    LopHocPhan cleanClass = lop;
    cleanClass.siSo = 0;
    cleanClass.waitlistSize = 0;
    cleanClass.waitlist = nullptr;
    cleanClass.enrolledStudents.clear();

    LopHocPhan* created = courseStore_.insertClass(cleanClass);
    if (created == nullptr) {
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "DUPLICATE_CLASS");
        return {false, "DUPLICATE_CLASS", "Ma lop da ton tai"};
    }

    if (!rangeIndex_.insert(created)) {
        // Rollback MC1 qua CourseStore (tuyệt đối không tự delete LopHocPhan*).
        courseStore_.removeClass(created->maLop);
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "RANGE_INDEX_INSERT_FAILED");
        return {false, "RANGE_INDEX_INSERT_FAILED", "Khong the gan lop vao chi muc MC2a"};
    }

    if (!groupIndex_.addClass(created)) {
        // Rollback theo thứ tự ngược lại trước khi gỡ bản ghi gốc ở MC1.
        rangeIndex_.remove(created->maMon, created->maLop);
        courseStore_.removeClass(created->maLop);
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "GROUP_INDEX_INSERT_FAILED");
        return {false, "GROUP_INDEX_INSERT_FAILED", "Khong the gan lop vao nhom ma mon"};
    }

    if (!prefixSearch_.insert(created)) {
        // Rollback toàn bộ chỉ mục phụ theo thứ tự ngược lại trước khi gỡ bản ghi gốc ở MC1.
        groupIndex_.removeClass(created->maMon, created->maLop);
        rangeIndex_.remove(created->maMon, created->maLop);
        courseStore_.removeClass(created->maLop);
        logOperation("OPEN_CLASS", lop.maLop, "FAIL", "PREFIX_INDEX_INSERT_FAILED");
        return {false, "PREFIX_INDEX_INSERT_FAILED", "Khong the gan lop vao chi muc YC3"};
    }

    logOperation("OPEN_CLASS", created->maLop, "OK", "Mo lop hoc phan thanh cong");
    return {true, "OK", "Mo lop hoc phan thanh cong"};
}

OperationResult RegistrationSystem::updateClass(const LopHocPhan& lop) {
    if (isBlank(lop.maLop)) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "INVALID_CLASS");
        return {false, "INVALID_CLASS", "Ma lop khong duoc rong"};
    }

    LopHocPhan* existing = courseStore_.findClass(lop.maLop);
    if (existing == nullptr) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "CLASS_NOT_FOUND");
        return {false, "CLASS_NOT_FOUND", "Khong tim thay lop hoc phan"};
    }

    if (lop.maMon != existing->maMon) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "CANNOT_CHANGE_COURSE_CODE");
        return {false, "CANNOT_CHANGE_COURSE_CODE", "Khong duoc phep doi ma mon cua lop"};
    }

    if (lop.chiTieu <= 0 || lop.chiTieu < existing->siSo) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "INVALID_CAPACITY");
        return {false, "INVALID_CAPACITY", "Chi tieu moi khong hop le hoac nho hon si so hien tai"};
    }

    if (lop.tinChi < 0) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "INVALID_CREDITS");
        return {false, "INVALID_CREDITS", "So tin chi phai >= 0"};
    }

    if (!ScheduleBitmask::isValidSchedule(lop.lichHoc)) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "INVALID_SCHEDULE");
        return {false, "INVALID_SCHEDULE", "Lich hoc moi khong hop le"};
    }

    const bool hasEnrolled = (existing->siSo > 0 || !existing->enrolledStudents.empty());
    if (hasEnrolled && !isSameSchedule(existing->lichHoc, lop.lichHoc)) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "SCHEDULE_LOCKED_HAS_STUDENTS");
        return {false, "SCHEDULE_LOCKED_HAS_STUDENTS",
                "Khong duoc doi lich hoc khi lop da co sinh vien dang ky"};
    }

    // Giả định tạm: khóa đổi tinChi khi lớp đã có sinh viên đăng ký để tránh lệch tongTinChi.
    if (hasEnrolled && lop.tinChi != existing->tinChi) {
        logOperation("UPDATE_CLASS", lop.maLop, "FAIL", "CREDITS_LOCKED_HAS_STUDENTS");
        return {false, "CREDITS_LOCKED_HAS_STUDENTS",
                "Khong duoc doi so tin chi khi lop da co sinh vien dang ky"};
    }

    existing->tenMon = lop.tenMon;
    existing->giangVien = lop.giangVien;
    existing->maKhoa = lop.maKhoa;
    existing->tinChi = lop.tinChi;
    existing->chiTieu = lop.chiTieu;
    existing->lichHoc = lop.lichHoc;

    notifyAvailability(existing->maLop);
    logOperation("UPDATE_CLASS", existing->maLop, "OK", "Cap nhat lop hoc phan thanh cong");
    return {true, "OK", "Cap nhat lop hoc phan thanh cong"};
}

}  // namespace dsa
