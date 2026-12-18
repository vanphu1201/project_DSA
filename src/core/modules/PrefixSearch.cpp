#include "core/modules/PrefixSearch.hpp"

// Owner: Trần Thành Công (CON-01, CON-02, CON-03 — YC3)

namespace dsa {

bool PrefixSearch::insert(LopHocPhan* lop) {
    // TODO(CON-01)
    (void)lop;
    return false;
}

bool PrefixSearch::remove(const std::string& maLop) {
    // TODO(CON-01)
    (void)maLop;
    return false;
}

std::vector<LopHocPhan*> PrefixSearch::searchPrefix(const std::string& prefix,
                                                    std::size_t limit) const {
    // TODO(CON-02)
    (void)prefix;
    (void)limit;
    return {};
}

void PrefixSearch::updateAvailability(const std::string& maLop) {
    // TODO(CON-03)
    (void)maLop;
}

}  // namespace dsa
