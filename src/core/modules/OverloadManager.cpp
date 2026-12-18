#include "core/modules/OverloadManager.hpp"

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02, DON-03 — MC2b)

namespace dsa {

std::string OverloadManager::getMostOverloaded() const {
    // TODO(DON-02)
    return {};
}

void OverloadManager::upsertOrUpdate(const std::string& maLop, std::size_t waitlistSize) {
    // TODO(DON-02)
    (void)maLop;
    (void)waitlistSize;
}

bool OverloadManager::removeClass(const std::string& maLop) {
    // TODO(DON-02)
    (void)maLop;
    return false;
}

std::vector<std::pair<std::string, std::size_t>> OverloadManager::getActiveWaitlistClasses(
    std::size_t limit) const {
    // TODO(DON-03): Trả về snapshot các lớp OPEN đang có chờ
    (void)limit;
    return {};
}

}  // namespace dsa
