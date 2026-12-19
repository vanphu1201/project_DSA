#include "persistence/JsonWriter.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// Owner: Trần Gia Huy (HUY-04)

namespace dsa {
    namespace {

        namespace fs = std::filesystem;

        constexpr const char* kOutClassesFile = "lop_hoc_phan_cap_nhat.json";
        constexpr const char* kOutStudentsFile = "ho_so_sv_cap_nhat.json";
        constexpr const char* kOutEquivalencesFile = "tuong_duong_cap_nhat.json";
        constexpr const char* kOutRegistrationsFile = "trang_thai_dang_ky.json";
        constexpr const char* kOutLogsFile = "nhat_ky_thao_tac.json";

        void writeJsonString(std::ostream& out, const std::string& value) {
            static constexpr char kHex[] = "0123456789abcdef";
            out.put('"');
            for (char raw : value) {
                const unsigned char c = static_cast<unsigned char>(raw);
                switch (c) {
                case '"':  out << "\\\""; break;
                case '\\': out << "\\\\"; break;
                case '\b': out << "\\b";  break;
                case '\f': out << "\\f";  break;
                case '\n': out << "\\n";  break;
                case '\r': out << "\\r";  break;
                case '\t': out << "\\t";  break;
                default:
                    if (c < 0x20) {
                        out << "\\u00" << kHex[(c >> 4) & 0x0F] << kHex[c & 0x0F];
                    }
                    else {
                        out.put(raw);
                    }
                    break;
                }
            }
            out.put('"');
        }

        void writeStringArray(std::ostream& out, const std::vector<std::string>& items) {
            out.put('[');
            for (std::size_t i = 0; i < items.size(); ++i) {
                if (i > 0) out << ", ";
                writeJsonString(out, items[i]);
            }
            out.put(']');
        }

        OperationResult writeStringToFile(const fs::path& filePath, const std::string& content) {
            std::ofstream out(filePath, std::ios::binary | std::ios::trunc);
            if (!out.is_open()) {
                return { false, "IO_ERROR", "Cannot open output file for writing: " + filePath.string() };
            }
            out.write(content.data(), static_cast<std::streamsize>(content.size()));
            out.flush();
            if (!out.good()) {
                return { false, "IO_ERROR", "I/O error while writing file: " + filePath.string() };
            }
            return { true, "OK", "" };
        }

        OperationResult writeClassesFile(const fs::path& filePath,
            const std::vector<ExportClassRecord>* classes) {
            std::ostringstream out;
            out << "{\n  \"classes\": [";
            if (classes != nullptr && !classes->empty()) {
                out << '\n';
                for (std::size_t i = 0; i < classes->size(); ++i) {
                    const ExportClassRecord& rec = (*classes)[i];
                    if (rec.lop == nullptr) {
                        return { false, "INVALID_PAYLOAD",
                                "Null LopHocPhan pointer at classes[" + std::to_string(i) + "]" };
                    }
                    const LopHocPhan& lop = *rec.lop;
                    out << "    {\n";
                    out << "      \"maLop\": "; writeJsonString(out, lop.maLop); out << ",\n";
                    out << "      \"maMon\": "; writeJsonString(out, lop.maMon); out << ",\n";
                    out << "      \"tenMon\": "; writeJsonString(out, lop.tenMon); out << ",\n";
                    out << "      \"giangVien\": "; writeJsonString(out, lop.giangVien); out << ",\n";
                    out << "      \"maKhoa\": "; writeJsonString(out, lop.maKhoa); out << ",\n";
                    out << "      \"tinChi\": " << lop.tinChi << ",\n";
                    out << "      \"siSo\": " << lop.siSo << ",\n";
                    out << "      \"chiTieu\": " << lop.chiTieu << ",\n";
                    out << "      \"trangThai\": ";
                    writeJsonString(out, lop.trangThai == ClassStatus::OPEN ? "OPEN" : "CLOSED");
                    out << ",\n";

                    out << "      \"lichHoc\": [";
                    for (std::size_t j = 0; j < lop.lichHoc.size(); ++j) {
                        const KhungGioHoc& slot = lop.lichHoc[j];
                        if (j > 0) out << ", ";
                        out << "{ \"thu\": " << slot.thu
                            << ", \"tietBatDau\": " << slot.tietBatDau
                            << ", \"tietKetThuc\": " << slot.tietKetThuc << " }";
                    }
                    out << "],\n";

                    out << "      \"waitlistSize\": " << lop.waitlistSize << ",\n";
                    out << "      \"enrolledStudents\": ";
                    writeStringArray(out, lop.enrolledStudents);
                    out << ",\n";

                    out << "      \"waitlist\": [";
                    for (std::size_t j = 0; j < rec.waitlist.size(); ++j) {
                        const WaitlistSnapshotItem& w = rec.waitlist[j];
                        if (j > 0) out << ", ";
                        out << "{ \"mssv\": ";
                        writeJsonString(out, w.mssv);
                        out << ", \"thoiDiemGhiDanh\": ";
                        writeJsonString(out, w.thoiDiemGhiDanh);
                        out << " }";
                    }
                    out << "]\n";

                    out << "    }" << (i + 1 < classes->size() ? "," : "") << '\n';
                }
                out << "  ";
            }
            out << "]\n}\n";
            return writeStringToFile(filePath, out.str());
        }

        OperationResult writeStudentsFile(const fs::path& filePath,
            const std::vector<const HoSoSinhVien*>* students) {
            std::ostringstream out;
            out << "{\n  \"students\": [";
            if (students != nullptr && !students->empty()) {
                out << '\n';
                for (std::size_t i = 0; i < students->size(); ++i) {
                    const HoSoSinhVien* svPtr = (*students)[i];
                    if (svPtr == nullptr) {
                        return { false, "INVALID_PAYLOAD",
                                "Null HoSoSinhVien pointer at students[" + std::to_string(i) + "]" };
                    }
                    const HoSoSinhVien& sv = *svPtr;
                    out << "    {\n";
                    out << "      \"mssv\": "; writeJsonString(out, sv.mssv); out << ",\n";
                    out << "      \"hoTen\": "; writeJsonString(out, sv.hoTen); out << ",\n";
                    out << "      \"maNganh\": "; writeJsonString(out, sv.maNganh); out << ",\n";
                    out << "      \"monDaDat\": "; writeStringArray(out, sv.monDaDat); out << ",\n";
                    out << "      \"lopChinhThuc\": "; writeStringArray(out, sv.lopChinhThuc); out << ",\n";
                    out << "      \"lopDangCho\": [";
                    for (std::size_t j = 0; j < sv.lopDangCho.size(); ++j) {
                        const WaitlistRegistration& wr = sv.lopDangCho[j];
                        if (j > 0) out << ", ";
                        out << "{ \"maLop\": ";
                        writeJsonString(out, wr.maLop);
                        out << ", \"thoiDiemGhiDanh\": ";
                        writeJsonString(out, wr.thoiDiemGhiDanh);
                        out << " }";
                    }
                    out << "],\n";
                    out << "      \"tongTinChi\": " << sv.tongTinChi << ",\n";
                    out << "      \"gioiHanTinChi\": " << sv.gioiHanTinChi << '\n';
                    out << "    }" << (i + 1 < students->size() ? "," : "") << '\n';
                }
                out << "  ";
            }
            out << "]\n}\n";
            return writeStringToFile(filePath, out.str());
        }

        OperationResult writeEquivalencesFile(const fs::path& filePath,
            const std::vector<QuyDinhTuongDuong>* rules) {
            std::ostringstream out;
            out << "{\n  \"equivalences\": [";
            if (rules != nullptr && !rules->empty()) {
                out << '\n';
                for (std::size_t i = 0; i < rules->size(); ++i) {
                    const QuyDinhTuongDuong& r = (*rules)[i];
                    out << "    { \"maMonA\": ";
                    writeJsonString(out, r.maMonA);
                    out << ", \"maMonB\": ";
                    writeJsonString(out, r.maMonB);
                    out << " }" << (i + 1 < rules->size() ? "," : "") << '\n';
                }
                out << "  ";
            }
            out << "]\n}\n";
            return writeStringToFile(filePath, out.str());
        }

        OperationResult writeRegistrationsFile(const fs::path& filePath,
            const std::vector<RegistrationStatusRecord>* regs) {
            std::ostringstream out;
            out << "{\n  \"registrations\": [";
            if (regs != nullptr && !regs->empty()) {
                out << '\n';
                for (std::size_t i = 0; i < regs->size(); ++i) {
                    const RegistrationStatusRecord& r = (*regs)[i];
                    out << "    {\n";
                    out << "      \"mssv\": "; writeJsonString(out, r.mssv); out << ",\n";
                    out << "      \"maLop\": "; writeJsonString(out, r.maLop); out << ",\n";
                    out << "      \"trangThai\": "; writeJsonString(out, r.trangThai); out << ",\n";
                    out << "      \"thoiDiem\": "; writeJsonString(out, r.thoiDiem); out << '\n';
                    out << "    }" << (i + 1 < regs->size() ? "," : "") << '\n';
                }
                out << "  ";
            }
            out << "]\n}\n";
            return writeStringToFile(filePath, out.str());
        }

        OperationResult writeLogsFile(const fs::path& filePath,
            const std::vector<OperationLogEntry>* logs) {
            std::ostringstream out;
            out << "{\n  \"logs\": [";
            if (logs != nullptr && !logs->empty()) {
                out << '\n';
                for (std::size_t i = 0; i < logs->size(); ++i) {
                    const OperationLogEntry& e = (*logs)[i];
                    out << "    {\n";
                    out << "      \"actionType\": "; writeJsonString(out, e.actionType); out << ",\n";
                    out << "      \"relatedId\": "; writeJsonString(out, e.relatedId); out << ",\n";
                    out << "      \"timestamp\": "; writeJsonString(out, e.timestamp); out << ",\n";
                    out << "      \"status\": "; writeJsonString(out, e.status); out << ",\n";
                    out << "      \"detail\": "; writeJsonString(out, e.detail); out << '\n';
                    out << "    }" << (i + 1 < logs->size() ? "," : "") << '\n';
                }
                out << "  ";
            }
            out << "]\n}\n";
            return writeStringToFile(filePath, out.str());
        }

    }  // namespace

    OperationResult JsonWriter::exportOutputDirectory(const std::string& outputDir) const {
        (void)outputDir;
        return { false, "NO_DATA",
                "Call exportOutputDirectory(outputDir, payload) with session data to export." };
    }

    OperationResult JsonWriter::exportOutputDirectory(const std::string& outputDir,
        const ExportPayload& payload) const {
        if (outputDir.empty()) {
            return { false, "INVALID_PATH", "Output directory path must not be empty." };
        }

        std::error_code ec;
        const fs::path dirPath(outputDir);
        if (!fs::exists(dirPath, ec)) {
            if (!fs::create_directories(dirPath, ec) && ec) {
                return { false, "IO_ERROR", "Cannot create output directory: " + outputDir };
            }
        }
        else if (!fs::is_directory(dirPath, ec)) {
            return { false, "INVALID_PATH", "Output path exists and is not a directory: " + outputDir };
        }

        OperationResult res = writeClassesFile(dirPath / kOutClassesFile, payload.classes);
        if (!res.ok) return res;

        res = writeStudentsFile(dirPath / kOutStudentsFile, payload.students);
        if (!res.ok) return res;

        res = writeEquivalencesFile(dirPath / kOutEquivalencesFile, payload.equivalences);
        if (!res.ok) return res;

        res = writeRegistrationsFile(dirPath / kOutRegistrationsFile, payload.registrations);
        if (!res.ok) return res;

        res = writeLogsFile(dirPath / kOutLogsFile, payload.logs);
        if (!res.ok) return res;

        return { true, "OK", "Exported all 5 JSON output files successfully." };
    }

}  // namespace dsa