#include "persistence/JsonWriter.hpp"

// Owner: Trần Gia Huy (HUY-04)

namespace dsa {

OperationResult JsonWriter::exportOutputDirectory(const std::string& outputDir) const {
    // TODO(HUY-04): Xuất 5 tệp JSON chuẩn theo Mục 7.5.2 D3
    (void)outputDir;
    return {false, "NOT_IMPLEMENTED", "JsonWriter::exportOutputDirectory chưa cài đặt"};
}

}  // namespace dsa
