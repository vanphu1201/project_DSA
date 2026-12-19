#pragma once

// Owner: Trần Văn Phú (PHU-03)
// Doubly Linked List dùng cho Waitlist (YC1), sở hữu và giải phóng các WaitlistNode*.

#include "core/models/Types.h"

#include <cstddef>
#include <string>

namespace dsa {

class DoublyLinkedList {
public:
    DoublyLinkedList();
    ~DoublyLinkedList();

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    DoublyLinkedList(DoublyLinkedList&& other) noexcept;
    DoublyLinkedList& operator=(DoublyLinkedList&& other) noexcept;

    WaitlistNode* pushBack(const std::string& mssv, const std::string& timestamp);
    bool removeNode(WaitlistNode* node);

    WaitlistNode* front() const;
    WaitlistNode* back() const;
    std::size_t size() const;
    bool empty() const;
    void clear();

private:
    WaitlistNode* head_;
    WaitlistNode* tail_;
    std::size_t size_;
};

}  // namespace dsa
