#pragma once

// Owner: Nguyễn Xuân Đồng (DON-03, DON-04 — YC4)

#include "core/models/Types.h"

#include <functional>
#include <string>
#include <vector>

namespace dsa {

struct AlternativeClassView {
    std::string maLop;
    std::string maMon;
    bool isOpen = false;
    bool hasAvailableSeat = false;
};

struct AlternativeSuggestionDeps {
    // Tra lớp gốc từ MC1 (chỉ đọc, không sở hữu, không delete).
    std::function<LopHocPhan*(const std::string& maLop)> findClass;

    // Lấy bản sao danh sách lớp cùng MaMon từ CourseGroupIndex (Tường).
    std::function<std::vector<LopHocPhan*>(const std::string& maMon)> getClassesByMaMon;

    // Đọc thông tin tối thiểu từ LopHocPhan* (cô lập tên trường trong Types.h).
    std::function<bool(const LopHocPhan* cls, AlternativeClassView& out)> readClassView;

    // Kiểm tra điều kiện đăng ký chính thức qua YC2 (EligibilityChecker — Tường).
    std::function<bool(const HoSoSinhVien& sv, const LopHocPhan* candidate)> isEligible;
};

class AlternativeSuggestion {
public:
    AlternativeSuggestion() = default;
    ~AlternativeSuggestion() = default;

    void setDependencies(AlternativeSuggestionDeps deps);

    std::vector<LopHocPhan*> suggestAlternatives(const HoSoSinhVien& sv,
                                                 const std::string& maLopHienTai) const;

private:
    AlternativeSuggestionDeps deps_;
};

}  // namespace dsa