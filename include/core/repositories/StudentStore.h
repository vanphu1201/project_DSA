#pragma once

// Owner: Cao Chí Tường (TUO-02)

#include "core/models/Types.h"
#include "core/structures/HashTable.h"

#include <cstddef>
#include <functional>
#include <string>

namespace dsa {

class StudentStore {
public:
    StudentStore();
    ~StudentStore();

    StudentStore(const StudentStore&) = delete;
    StudentStore& operator=(const StudentStore&) = delete;
    StudentStore(StudentStore&& other) noexcept;
    StudentStore& operator=(StudentStore&& other) noexcept;

    HoSoSinhVien* findStudent(const std::string& mssv);
    const HoSoSinhVien* findStudent(const std::string& mssv) const;
    bool upsertStudent(const HoSoSinhVien& sv);
    bool removeStudent(const std::string& mssv);
    bool contains(const std::string& mssv) const;

    void reserve(std::size_t expectedCount);
    void clear();

    std::size_t size() const;
    bool empty() const;

    void forEach(const std::function<void(const std::string&, HoSoSinhVien*)>& visitor);
    void forEach(const std::function<void(const std::string&, const HoSoSinhVien*)>& visitor) const;

private:
    HashTable<HoSoSinhVien*> index_;
};

}  // namespace dsa
