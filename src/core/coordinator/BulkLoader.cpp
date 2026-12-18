#include "core/coordinator/BulkLoader.hpp"

// Owner: Trần Gia Huy (HUY-05)

namespace dsa {

OperationResult BulkLoader::loadFromDirectory(const std::string& inputDir) {
    // TODO(HUY-05): Điều phối 5 bước Bulk Load (reserve -> CTĐT/DSU -> MC1/MC2a/Trie -> SV -> Waitlist/Floyd Heap)
    (void)inputDir;
    return {false, "NOT_IMPLEMENTED", "BulkLoader::loadFromDirectory chưa cài đặt"};
}

}  // namespace dsa
