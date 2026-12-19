#pragma once

// Owner: Trần Văn Phú (PHU-03 — YC1)
// Kết hợp DoublyLinkedList (giữ thứ tự FIFO, tháo nút O(1)) và HashTable<WaitlistNode*>
// (định vị theo MSSV và chặn trùng O(1)). Không tự điều phối chéo giữa các lớp.

#include "core/models/Types.h"
#include "core/structures/DoublyLinkedList.h"
#include "core/structures/HashTable.h"

#include <cstddef>
#include <string>
#include <vector>

namespace dsa {

class Waitlist {
public:
    Waitlist();
    ~Waitlist();

    Waitlist(const Waitlist&) = delete;
    Waitlist& operator=(const Waitlist&) = delete;
    Waitlist(Waitlist&& other) noexcept;
    Waitlist& operator=(Waitlist&& other) noexcept;

    bool enqueue(const std::string& mssv, const std::string& timestamp);
    bool remove(const std::string& mssv);
    bool popFront(WaitlistNode& outNode);

    const WaitlistNode* front() const;
    bool contains(const std::string& mssv) const;
    std::size_t size() const;
    bool empty() const;
    void clear();

    // Trả về bản sao theo thứ tự FIFO; xóa prev/next để không lộ con trỏ thô ra ngoài Core.
    std::vector<WaitlistNode> getWaitingStudents() const;

private:
    DoublyLinkedList list_;
    HashTable<WaitlistNode*> locator_;
};

}  // namespace dsa
