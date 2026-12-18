#include "core/structures/IndexedMaxHeap.hpp"

// Owner: Nguyễn Xuân Đồng (DON-01, DON-02)

namespace dsa {

void IndexedMaxHeap::upsert(const std::string& maLop, std::size_t waitlistSize) {
    // TODO(DON-01): Duy trì heap theo waitlistSize giảm dần, đồng hạng MaLop nhỏ hơn, cập nhật idx_ptr O(1)
    (void)maLop;
    (void)waitlistSize;
}

bool IndexedMaxHeap::remove(const std::string& maLop) {
    // TODO(DON-02)
    (void)maLop;
    return false;
}

std::string IndexedMaxHeap::topClass() const {
    // TODO(DON-01)
    return {};
}

bool IndexedMaxHeap::empty() const {
    // TODO(DON-01)
    return true;
}

std::size_t IndexedMaxHeap::size() const {
    // TODO(DON-01)
    return 0;
}

}  // namespace dsa
