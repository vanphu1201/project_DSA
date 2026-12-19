#include "core/modules/AlternativeSuggestion.h"

#include <algorithm>
#include <unordered_set>
#include <utility>

// Owner: Nguyễn Xuân Đồng (DON-03, DON-04 — YC4)

namespace dsa {

void AlternativeSuggestion::setDependencies(AlternativeSuggestionDeps deps) {
    deps_ = std::move(deps);
}

std::vector<LopHocPhan*> AlternativeSuggestion::suggestAlternatives(
    const HoSoSinhVien& sv,
    const std::string& maLopHienTai) const {
    if (maLopHienTai.empty() || !deps_.findClass || !deps_.getClassesByMaMon ||
        !deps_.readClassView || !deps_.isEligible) {
        return {};
    }

    LopHocPhan* current = deps_.findClass(maLopHienTai);
    if (current == nullptr) {
        return {};
    }

    AlternativeClassView currentView;
    if (!deps_.readClassView(current, currentView) || !currentView.isOpen ||
        currentView.maMon.empty()) {
        return {};
    }

    // Chỉ đọc snapshot các lớp cùng MaMon từ chỉ mục; không sửa Heap/Waitlist/MC1.
    const std::vector<LopHocPhan*> sameSubjectClasses =
        deps_.getClassesByMaMon(currentView.maMon);

    std::vector<std::pair<std::string, LopHocPhan*>> ranked;
    std::unordered_set<std::string> seenMaLop;

    for (LopHocPhan* candidate : sameSubjectClasses) {
        if (candidate == nullptr || candidate == current) {
            continue;
        }

        AlternativeClassView candidateView;
        if (!deps_.readClassView(candidate, candidateView)) {
            continue;
        }

        // Ràng buộc D2: cùng MaMon, khác MaLop, đang OPEN và còn chỗ.
        if (candidateView.maLop.empty() || candidateView.maLop == currentView.maLop ||
            candidateView.maMon != currentView.maMon ||
            !candidateView.isOpen || !candidateView.hasAvailableSeat) {
            continue;
        }

        if (!seenMaLop.insert(candidateView.maLop).second) {
            continue;
        }

        // Tái sử dụng hoàn toàn bộ kiểm tra điều kiện YC2 (CTĐT, tín chỉ, TKB, môn trùng).
        if (!deps_.isEligible(sv, candidate)) {
            continue;
        }

        ranked.emplace_back(candidateView.maLop, candidate);
    }

    std::sort(ranked.begin(), ranked.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<LopHocPhan*> result;
    result.reserve(ranked.size());
    for (auto& entry : ranked) {
        result.push_back(entry.second);
    }

    return result;
}

}  // namespace dsa