#pragma once

// Owner: Trần Văn Phú (PHU-03)
// Doubly Linked List dùng cho Waitlist (YC1), sở hữu các WaitlistNode*.

#include "core/models/Types.hpp"

#include <cstddef>
#include <string>

namespace dsa {

class DoublyLinkedList {
public:
    DoublyLinkedList() = default;
    ~DoublyLinkedList() = default;

    WaitlistNode* pushBack(const std::string& mssv, const std::string& timestamp) {
        // TODO(PHU-03)
        (void)mssv;
        (void)timestamp;
        return nullptr;
    }

    bool removeNode(WaitlistNode* node) {
        // TODO(PHU-03)
        (void)node;
        return false;
    }

    WaitlistNode* front() const { return head_; }
    std::size_t size() const { return size_; }

private:
    WaitlistNode* head_ = nullptr;
    WaitlistNode* tail_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace dsa
