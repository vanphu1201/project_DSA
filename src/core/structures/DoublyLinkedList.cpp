#include "core/structures/DoublyLinkedList.h"

// Owner: Trần Văn Phú (PHU-03)

namespace dsa {

DoublyLinkedList::DoublyLinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

DoublyLinkedList::~DoublyLinkedList() {
    clear();
}

DoublyLinkedList::DoublyLinkedList(DoublyLinkedList&& other) noexcept
    : head_(other.head_), tail_(other.tail_), size_(other.size_) {
    other.head_ = nullptr;
    other.tail_ = nullptr;
    other.size_ = 0;
}

DoublyLinkedList& DoublyLinkedList::operator=(DoublyLinkedList&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    clear();
    head_ = other.head_;
    tail_ = other.tail_;
    size_ = other.size_;
    other.head_ = nullptr;
    other.tail_ = nullptr;
    other.size_ = 0;
    return *this;
}

WaitlistNode* DoublyLinkedList::pushBack(const std::string& mssv, const std::string& timestamp) {
    WaitlistNode* node = new WaitlistNode{mssv, timestamp, tail_, nullptr};
    if (tail_ != nullptr) {
        tail_->next = node;
    } else {
        head_ = node;
    }
    tail_ = node;
    ++size_;
    return node;
}

bool DoublyLinkedList::removeNode(WaitlistNode* node) {
    if (node == nullptr) {
        return false;
    }

    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        head_ = node->next;
    }

    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        tail_ = node->prev;
    }

    delete node;
    --size_;
    return true;
}

WaitlistNode* DoublyLinkedList::front() const {
    return head_;
}

WaitlistNode* DoublyLinkedList::back() const {
    return tail_;
}

std::size_t DoublyLinkedList::size() const {
    return size_;
}

bool DoublyLinkedList::empty() const {
    return size_ == 0;
}

void DoublyLinkedList::clear() {
    WaitlistNode* curr = head_;
    while (curr != nullptr) {
        WaitlistNode* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

}  // namespace dsa
