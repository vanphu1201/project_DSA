#include "core/modules/PrefixSearch.h"

// Owner: Trần Thành Công (CON-01, CON-02, CON-03 — YC3)

namespace dsa {

bool PrefixSearch::insert(LopHocPhan* lop) {
    if (lop == nullptr) {
        return false;
    }
    return trie_.insert(lop->maLop, lop);
}

bool PrefixSearch::remove(const std::string& maLop) {
    return trie_.remove(maLop);
}

std::vector<LopHocPhan*> PrefixSearch::searchPrefix(const std::string& prefix,
                                                    std::size_t limit) const {
    return trie_.searchPrefix(prefix, limit);
}

void PrefixSearch::updateAvailability(const std::string& maLop) {
    trie_.updateAvailability(maLop);
}

}  // namespace dsa