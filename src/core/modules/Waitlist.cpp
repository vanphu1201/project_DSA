#include "core/modules/Waitlist.h"

#include <utility>

// Owner: Trần Văn Phú (PHU-03 — YC1)

namespace dsa {

Waitlist::Waitlist() = default;

Waitlist::~Waitlist() {
    clear();
}

Waitlist::Waitlist(Waitlist&& other) noexcept
    : list_(std::move(other.list_)), locator_(std::move(other.locator_)) {}

Waitlist& Waitlist::operator=(Waitlist&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    clear();
    list_ = std::move(other.list_);
    locator_ = std::move(other.locator_);
    return *this;
}

bool Waitlist::enqueue(const std::string& mssv, const std::string& timestamp) {
    if (mssv.empty() || locator_.contains(mssv)) {
        return false;
    }

    WaitlistNode* node = list_.pushBack(mssv, timestamp);
    if (!locator_.insert(mssv, node)) {
        list_.removeNode(node);
        return false;
    }
    return true;
}

bool Waitlist::remove(const std::string& mssv) {
    WaitlistNode** ptr = locator_.findValue(mssv);
    if (ptr == nullptr) {
        return false;
    }

    // Gỡ ánh xạ khỏi HashTable trước rồi mới giải phóng nút trong DoublyLinkedList.
    WaitlistNode* node = *ptr;
    locator_.remove(mssv);
    list_.removeNode(node);
    return true;
}

bool Waitlist::popFront(WaitlistNode& outNode) {
    const WaitlistNode* head = list_.front();
    if (head == nullptr) {
        return false;
    }

    outNode.mssv = head->mssv;
    outNode.thoiDiemGhiDanh = head->thoiDiemGhiDanh;
    outNode.prev = nullptr;
    outNode.next = nullptr;
    return remove(outNode.mssv);
}

const WaitlistNode* Waitlist::front() const {
    return list_.front();
}

bool Waitlist::contains(const std::string& mssv) const {
    return locator_.contains(mssv);
}

std::size_t Waitlist::size() const {
    return list_.size();
}

bool Waitlist::empty() const {
    return list_.empty();
}

void Waitlist::clear() {
    locator_.clear();
    list_.clear();
}

std::vector<WaitlistNode> Waitlist::getWaitingStudents() const {
    std::vector<WaitlistNode> snapshot;
    snapshot.reserve(list_.size());
    for (const WaitlistNode* curr = list_.front(); curr != nullptr; curr = curr->next) {
        snapshot.push_back(WaitlistNode{curr->mssv, curr->thoiDiemGhiDanh, nullptr, nullptr});
    }
    return snapshot;
}

}  // namespace dsa
