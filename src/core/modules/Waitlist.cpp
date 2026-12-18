#include "core/modules/Waitlist.hpp"

// Owner: Trần Văn Phú (PHU-03 — YC1)

namespace dsa {

bool Waitlist::enqueue(const std::string& mssv, const std::string& timestamp) {
    // TODO(PHU-03): DLL + HashTable<WaitlistNode*> bảo đảm FIFO và không trùng MSSV
    (void)mssv;
    (void)timestamp;
    return false;
}

bool Waitlist::remove(const std::string& mssv) {
    // TODO(PHU-03)
    (void)mssv;
    return false;
}

const WaitlistNode* Waitlist::front() const {
    // TODO(PHU-03)
    return nullptr;
}

std::size_t Waitlist::size() const {
    // TODO(PHU-03)
    return 0;
}

std::vector<WaitlistNode> Waitlist::getWaitingStudents() const {
    // TODO(PHU-03)
    return {};
}

}  // namespace dsa
