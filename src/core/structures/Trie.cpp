#include "core/structures/Trie.h"

#include <cctype>

// Owner: Trần Thành Công (CON-01)

namespace dsa {

Trie::Trie() : root_(new TrieNode()) {}

Trie::~Trie() {
    clearNode(root_);
    root_ = nullptr;
    maLopToKey_.clear();
}

std::string Trie::normalizeKey(const std::string& raw) {
    std::size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start]))) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1]))) {
        --end;
    }

    std::string result;
    result.reserve(end - start);
    for (std::size_t i = start; i < end; ++i) {
        result.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(raw[i]))));
    }
    return result;
}

bool Trie::isAvailable(const LopHocPhan* lop) {
    if (lop == nullptr) {
        return false;
    }
    return lop->trangThai == ClassStatus::OPEN && lop->siSo < lop->chiTieu;
}

void Trie::clearNode(TrieNode* node) {
    if (node == nullptr) {
        return;
    }
    for (auto& kv : node->children) {
        clearNode(kv.second);
    }
    // Chỉ giải phóng nút TrieNode, tuyệt đối KHÔNG delete con trỏ LopHocPhan*
    delete node;
}

void Trie::updatePathCounter(const std::string& normKey, int delta) {
    if (delta == 0 || root_ == nullptr) {
        return;
    }
    TrieNode* curr = root_;
    curr->soLopKhaDung += delta;
    for (char ch : normKey) {
        auto it = curr->children.find(ch);
        if (it == curr->children.end()) {
            return;
        }
        curr = it->second;
        curr->soLopKhaDung += delta;
    }
}

bool Trie::insert(const std::string& key, LopHocPhan* lop) {
    if (lop == nullptr) {
        return false;
    }

    const std::string normKey = normalizeKey(key);
    const std::string normMaLop = normalizeKey(lop->maLop);
    if (normKey.empty() || normMaLop.empty()) {
        return false;
    }

    // Từ chối chèn trùng mã lớp đã tồn tại
    if (maLopToKey_.find(normMaLop) != maLopToKey_.end()) {
        return false;
    }

    TrieNode* curr = root_;
    for (char ch : normKey) {
        auto it = curr->children.find(ch);
        if (it == curr->children.end()) {
            TrieNode* next = new TrieNode();
            curr->children.emplace(ch, next);
            curr = next;
        } else {
            curr = it->second;
        }
    }

    const bool avail = isAvailable(lop);
    curr->entries[normMaLop] = TrieEntry{lop, avail};
    maLopToKey_[normMaLop] = normKey;

    if (avail) {
        updatePathCounter(normKey, +1);
    }
    return true;
}

bool Trie::removeRecursive(TrieNode* node,
                           const std::string& normKey,
                           std::size_t depth,
                           const std::string& normMaLop,
                           bool& removed,
                           bool& wasAvail) {
    if (node == nullptr) {
        return false;
    }

    if (depth == normKey.size()) {
        auto entryIt = node->entries.find(normMaLop);
        if (entryIt != node->entries.end()) {
            wasAvail = entryIt->second.wasAvailable;
            node->entries.erase(entryIt);
            removed = true;
            if (wasAvail) {
                --node->soLopKhaDung;
            }
        }
        return node->entries.empty() && node->children.empty();
    }

    char ch = normKey[depth];
    auto childIt = node->children.find(ch);
    if (childIt == node->children.end()) {
        return false;
    }

    const bool shouldDeleteChild =
        removeRecursive(childIt->second, normKey, depth + 1, normMaLop, removed, wasAvail);

    if (shouldDeleteChild) {
        delete childIt->second;
        node->children.erase(childIt);
    }

    if (removed && wasAvail) {
        --node->soLopKhaDung;
    }

    return node->entries.empty() && node->children.empty();
}

bool Trie::remove(const std::string& maLop) {
    const std::string normMaLop = normalizeKey(maLop);
    auto mapIt = maLopToKey_.find(normMaLop);
    if (mapIt == maLopToKey_.end()) {
        return false;
    }

    const std::string normKey = mapIt->second;
    bool removed = false;
    bool wasAvail = false;

    removeRecursive(root_, normKey, 0, normMaLop, removed, wasAvail);
    if (removed) {
        maLopToKey_.erase(mapIt);
    }
    return removed;
}

void Trie::collectPrefix(const TrieNode* node,
                         std::size_t limit,
                         std::vector<LopHocPhan*>& results) const {
    if (node == nullptr || results.size() >= limit || node->soLopKhaDung <= 0) {
        return;
    }

    for (const auto& kv : node->entries) {
        if (results.size() >= limit) {
            return;
        }
        if (isAvailable(kv.second.lop)) {
            results.push_back(kv.second.lop);
        }
    }

    for (const auto& kv : node->children) {
        if (results.size() >= limit) {
            return;
        }
        if (kv.second->soLopKhaDung > 0) {
            collectPrefix(kv.second, limit, results);
        }
    }
}

std::vector<LopHocPhan*> Trie::searchPrefix(const std::string& prefix,
                                            std::size_t limit) const {
    std::vector<LopHocPhan*> results;
    if (limit == 0 || root_ == nullptr) {
        return results;
    }

    const std::string normPrefix = normalizeKey(prefix);
    if (normPrefix.empty()) {
        return results;
    }

    // Bước định vị tiền tố: O(P)
    const TrieNode* curr = root_;
    for (char ch : normPrefix) {
        auto it = curr->children.find(ch);
        if (it == curr->children.end()) {
            return results;
        }
        curr = it->second;
        if (curr->soLopKhaDung <= 0) {
            return results;
        }
    }

    results.reserve(limit);
    collectPrefix(curr, limit, results);
    return results;
}

void Trie::updateAvailability(const std::string& maLop) {
    const std::string normMaLop = normalizeKey(maLop);
    auto mapIt = maLopToKey_.find(normMaLop);
    if (mapIt == maLopToKey_.end()) {
        return;
    }

    const std::string normKey = mapIt->second;
    TrieNode* curr = root_;
    for (char ch : normKey) {
        auto it = curr->children.find(ch);
        if (it == curr->children.end()) {
            return;
        }
        curr = it->second;
    }

    auto entryIt = curr->entries.find(normMaLop);
    if (entryIt == curr->entries.end()) {
        return;
    }

    const bool oldAvail = entryIt->second.wasAvailable;
    const bool newAvail = isAvailable(entryIt->second.lop);
    if (oldAvail == newAvail) {
        return;
    }

    entryIt->second.wasAvailable = newAvail;
    const int delta = newAvail ? +1 : -1;
    updatePathCounter(normKey, delta);
}

}  // namespace dsa