#include "persistence/JsonLoader.hpp"

// Owner: Trần Gia Huy (HUY-04)

namespace dsa {

OperationResult JsonLoader::validateInputDirectory(const std::string& inputDir) const {
    // TODO(HUY-04): Đọc ctdt.json, lop_hoc_phan.json, ho_so_sv.json, quy_dinh_tuong_duong.json
    (void)inputDir;
    return {false, "NOT_IMPLEMENTED", "JsonLoader::validateInputDirectory chưa cài đặt"};
}

}  // namespace dsa
