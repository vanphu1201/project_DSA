#pragma once

// Owner: Trần Gia Huy (HUY-04)
// Chỉ đọc 4 tệp JSON và kiểm tra cú pháp/trường bắt buộc; không tự xử lý nghiệp vụ.

#include "core/models/Types.hpp"

#include <string>

namespace dsa {

class JsonLoader {
public:
    JsonLoader() = default;
    ~JsonLoader() = default;

    OperationResult validateInputDirectory(const std::string& inputDir) const;
};

}  // namespace dsa
