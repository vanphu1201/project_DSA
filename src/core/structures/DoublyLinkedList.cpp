#include "core/structures/DoublyLinkedList.h"

// Owner: Trần Văn Phú (PHU-03)

namespace dsa {

DoublyLinkedList::DoublyLinkedList() = default;

DoublyLinkedList::~DoublyLinkedList() = default;

WaitlistNode* DoublyLinkedList::pushBack(const std::string& mssv, const std::string& timestamp) {
    // TODO(PHU-03)
    (void)mssv;
    (void)timestamp;
    return nullptr;
}

bool DoublyLinkedList::removeNode(WaitlistNode* node) {
    // TODO(PHU-03)
    (void)node;
    return false;
}

WaitlistNode* DoublyLinkedList::front() const {
    return head_;
}

std::size_t DoublyLinkedList::size() const {
    return size_;
}

}  // namespace dsa
