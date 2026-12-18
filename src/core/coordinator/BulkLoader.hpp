#pragma once

// Owner: Trần Gia Huy (HUY-05)
// Điều phối 5 bước Bulk Load trong Core; gọi hàm init của từng module.

#include "core/models/Types.hpp"

#include <string>

namespace dsa {

class BulkLoader {
public:
    BulkLoader() = default;
    ~BulkLoader() = default;

    OperationResult loadFromDirectory(const std::string& inputDir);
};

}  // namespace dsa
