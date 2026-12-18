#include "core/modules/EquivalenceManager.hpp"

// Owner: Trần Gia Huy (HUY-01, HUY-02, HUY-03 — YC5)

namespace dsa {

std::string EquivalenceManager::findRoot(const std::string& maMon) {
    // TODO(HUY-02)
    (void)maMon;
    return {};
}

bool EquivalenceManager::isEquivalent(const std::string& maMonA, const std::string& maMonB) {
    // TODO(HUY-02)
    (void)maMonA;
    (void)maMonB;
    return false;
}

std::vector<std::string> EquivalenceManager::getEquivalentGroup(const std::string& maMon) {
    // TODO(HUY-02)
    (void)maMon;
    return {};
}

bool EquivalenceManager::addEquivalence(const std::string& maMonA, const std::string& maMonB) {
    // TODO(HUY-02): Kiểm tra mã môn hợp lệ từ bộ điều phối trước khi cấp ID; giữ cặp quy định gốc
    (void)maMonA;
    (void)maMonB;
    return false;
}

const std::vector<QuyDinhTuongDuong>& EquivalenceManager::getOriginalRules() const {
    return originalRules_;
}

}  // namespace dsa
