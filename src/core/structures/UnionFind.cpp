#include "core/structures/UnionFind.h"

#include <algorithm>
#include <utility>

// Owner: Trần Gia Huy (HUY-01)

namespace dsa {

    std::string UnionFind::findRoot(const std::string& maMon) {
        if (maMon.empty()) {
            return {};
        }
        const int* idPtr = courseToId_.findValue(maMon);
        if (idPtr == nullptr) {
            return {};
        }
        const int root = findRootId(*idPtr);
        return (root >= 0) ? idToCourse_[root] : std::string{};
    }

    bool UnionFind::isEquivalent(const std::string& maMonA, const std::string& maMonB) {
        if (maMonA.empty() || maMonB.empty()) {
            return false;
        }
        const int* idA = courseToId_.findValue(maMonA);
        const int* idB = courseToId_.findValue(maMonB);
        if (idA == nullptr || idB == nullptr) {
            return false;
        }
        const int rootA = findRootId(*idA);
        const int rootB = findRootId(*idB);
        return rootA >= 0 && rootA == rootB;
    }

    std::vector<std::string> UnionFind::getEquivalentGroup(const std::string& maMon) {
        if (bulkInProgress_ || maMon.empty()) {
            return {};
        }
        const int* idPtr = courseToId_.findValue(maMon);
        if (idPtr == nullptr) {
            return {};
        }
        const int root = findRootId(*idPtr);
        return (root >= 0) ? members_[root] : std::vector<std::string>{};
    }

    bool UnionFind::addEquivalence(const std::string& maMonA, const std::string& maMonB) {
        if (bulkInProgress_ || maMonA.empty() || maMonB.empty() || maMonA == maMonB) {
            return false;
        }
        const int idA = ensureNode(maMonA);
        const int idB = ensureNode(maMonB);
        if (idA < 0 || idB < 0) {
            return false;
        }
        return uniteById(idA, idB, nullptr);
    }

    bool UnionFind::addEquivalenceWithSnapshot(const std::string& maMonA,
        const std::string& maMonB,
        MergeSnapshot& outSnapshot) {
        if (bulkInProgress_ || maMonA.empty() || maMonB.empty() || maMonA == maMonB) {
            return false;
        }
        const int idA = ensureNode(maMonA);
        const int idB = ensureNode(maMonB);
        if (idA < 0 || idB < 0) {
            return false;
        }
        return uniteById(idA, idB, &outSnapshot);
    }

    bool UnionFind::registerCourse(const std::string& maMon) {
        if (bulkInProgress_ || maMon.empty()) {
            return false;
        }
        if (courseToId_.contains(maMon)) {
            return false;
        }
        return ensureNode(maMon) >= 0;
    }

    bool UnionFind::contains(const std::string& maMon) const {
        return courseToId_.contains(maMon);
    }

    void UnionFind::reserve(std::size_t expectedCount) {
        courseToId_.reserve(expectedCount);
        idToCourse_.reserve(expectedCount);
        parent_.reserve(expectedCount);
        size_.reserve(expectedCount);
        members_.reserve(expectedCount);
    }

    void UnionFind::clear() {
        courseToId_.clear();
        idToCourse_.clear();
        parent_.clear();
        size_.clear();
        members_.clear();
        groupCount_ = 0;
        bulkInProgress_ = false;
    }

    void UnionFind::initBulk(const std::vector<std::string>& validCourses) {
        clear();
        courseToId_.reserve(validCourses.size());
        idToCourse_.reserve(validCourses.size());

        for (const std::string& maMon : validCourses) {
            if (maMon.empty()) {
                continue;
            }
            const int nextId = static_cast<int>(idToCourse_.size());
            if (courseToId_.insert(maMon, nextId)) {
                idToCourse_.push_back(maMon);
            }
        }

        const std::size_t n = idToCourse_.size();
        parent_.resize(n);
        size_.assign(n, 1);
        for (std::size_t i = 0; i < n; ++i) {
            parent_[i] = static_cast<int>(i);
        }
        groupCount_ = static_cast<int>(n);
        bulkInProgress_ = true;
    }

    bool UnionFind::uniteRaw(const std::string& maMonA, const std::string& maMonB) {
        if (!bulkInProgress_ || maMonA.empty() || maMonB.empty() || maMonA == maMonB) {
            return false;
        }
        const int* idA = courseToId_.findValue(maMonA);
        const int* idB = courseToId_.findValue(maMonB);
        if (idA == nullptr || idB == nullptr) {
            return false;
        }
        return uniteById(*idA, *idB, nullptr);
    }

    bool UnionFind::finalizeBulk() {
        if (!bulkInProgress_) {
            return false;
        }
        const std::size_t n = idToCourse_.size();
        members_.assign(n, {});
        for (std::size_t i = 0; i < n; ++i) {
            const int root = findRootId(static_cast<int>(i));
            if (root >= 0) {
                members_[root].push_back(idToCourse_[i]);
            }
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (members_[i].size() > 1) {
                std::sort(members_[i].begin(), members_[i].end());
            }
        }
        bulkInProgress_ = false;
        return true;
    }

    int UnionFind::getGroupCount() const {
        return groupCount_;
    }

    std::size_t UnionFind::nodeCount() const {
        return idToCourse_.size();
    }

    bool UnionFind::isBulkInProgress() const {
        return bulkInProgress_;
    }

    int UnionFind::ensureNode(const std::string& maMon) {
        int* existing = courseToId_.findValue(maMon);
        if (existing != nullptr) {
            return *existing;
        }
        const int newId = static_cast<int>(idToCourse_.size());
        if (!courseToId_.insert(maMon, newId)) {
            return -1;
        }
        idToCourse_.push_back(maMon);
        parent_.push_back(newId);
        size_.push_back(1);
        members_.push_back({ maMon });
        ++groupCount_;
        return newId;
    }

    int UnionFind::findRootId(int x) {
        if (x < 0 || static_cast<std::size_t>(x) >= parent_.size()) {
            return -1;
        }
        // Lượt 1: tìm nút gốc (gốc có parent_[root] == root)
        int root = x;
        while (parent_[root] != root) {
            root = parent_[root];
        }
        // Lượt 2 (Path Compression): nối thẳng mọi nút dọc đường đi về root
        while (parent_[x] != root) {
            const int nextParent = parent_[x];
            parent_[x] = root;
            x = nextParent;
        }
        return root;
    }

    bool UnionFind::uniteById(int idA, int idB, MergeSnapshot* outSnapshot) {
        int rootA = findRootId(idA);
        int rootB = findRootId(idB);
        if (rootA < 0 || rootB < 0 || rootA == rootB) {
            return false;
        }
        // Union by size: luôn gắn nhóm nhỏ hơn vào dưới nhóm lớn hơn
        if (size_[rootA] < size_[rootB]) {
            std::swap(rootA, rootB);
        }

        if (!bulkInProgress_) {
            if (outSnapshot != nullptr) {
                outSnapshot->groupA = members_[rootA];
                outSnapshot->groupB = members_[rootB];
                outSnapshot->newRoot = idToCourse_[rootA];
                outSnapshot->oldRoot = idToCourse_[rootB];
            }
            std::vector<std::string> merged = mergeSorted(members_[rootA], members_[rootB]);
            members_[rootA] = std::move(merged);
            // Thu hồi vùng nhớ thật của gốc cũ (clear() không nhả capacity)
            std::vector<std::string>().swap(members_[rootB]);
        }

        parent_[rootB] = rootA;
        size_[rootA] += size_[rootB];
        size_[rootB] = 0;
        --groupCount_;
        return true;
    }

    std::vector<std::string> UnionFind::mergeSorted(
        const std::vector<std::string>& a,
        const std::vector<std::string>& b) {
        std::vector<std::string> result;
        result.reserve(a.size() + b.size());
        std::size_t i = 0;
        std::size_t j = 0;

        while (i < a.size() && j < b.size()) {
            if (a[i] < b[j]) {
                result.push_back(a[i++]);
            }
            else if (b[j] < a[i]) {
                result.push_back(b[j++]);
            }
            else {
                result.push_back(a[i]);
                ++i;
                ++j;
            }
        }
        while (i < a.size()) result.push_back(a[i++]);
        while (j < b.size()) result.push_back(b[j++]);
        return result;
    }

}  // namespace dsa