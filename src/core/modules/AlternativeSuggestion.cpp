#include "core/modules/AlternativeSuggestion.hpp"

// Owner: Nguyễn Xuân Đồng (DON-03, DON-04 — YC4)

namespace dsa {

std::vector<LopHocPhan*> AlternativeSuggestion::suggestAlternatives(
    const HoSoSinhVien& sv,
    const std::string& maLopHienTai) const {
    // TODO(DON-03): Chỉ đọc snapshot, lọc lớp thay thế cùng MaMon khác MaLop và kiểm tra YC2
    (void)sv;
    (void)maLopHienTai;
    return {};
}

}  // namespace dsa
