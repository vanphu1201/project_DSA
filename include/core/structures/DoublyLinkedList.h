#pragma once

// Owner: Trần Văn Phú (PHU-03)
// Doubly Linked List dùng cho Waitlist (YC1), sở hữu các WaitlistNode*.

#include "core/models/Types.h"

#include <cstddef>
#include <string>

namespace dsa {

class DoublyLinkedList {
public:
    DoublyLinkedList();
    ~DoublyLinkedList();

    WaitlistNode* pushBack(const std::string& mssv, const std::string& timestamp);
    bool removeNode(WaitlistNode* node);
    WaitlistNode* front() const;
    std::size_t size() const;

private:
    WaitlistNode* head_ = nullptr;
    WaitlistNode* tail_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace dsa
