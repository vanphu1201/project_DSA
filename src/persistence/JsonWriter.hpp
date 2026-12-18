#pragma once

// Owner: Trần Gia Huy (HUY-04)
// Xuất 5 tệp JSON cuối phiên và xử lý lỗi I/O; không tự xử lý nghiệp vụ.

#include "core/models/Types.hpp"

#include <string>

namespace dsa {

class JsonWriter {
public:
    JsonWriter() = default;
    ~JsonWriter() = default;

    OperationResult exportOutputDirectory(const std::string& outputDir) const;
};

}  // namespace dsa
