#include "core/coordinator/RegistrationSystem.h"
#include "core/models/Types.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string trim(const std::string& raw) {
    std::size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start])) != 0) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1])) != 0) {
        --end;
    }
    return raw.substr(start, end - start);
}

std::string toLowerCopy(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (unsigned char ch : raw) {
        out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
}

std::string toUpperCopy(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (unsigned char ch : raw) {
        out.push_back(static_cast<char>(std::toupper(ch)));
    }
    return out;
}

std::string unescapeField(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 1 < raw.size()) {
            const char next = raw[i + 1];
            if (next == '\\') {
                out.push_back('\\');
                ++i;
                continue;
            }
            if (next == 't') {
                out.push_back('\t');
                ++i;
                continue;
            }
            if (next == 'n') {
                out.push_back('\n');
                ++i;
                continue;
            }
            if (next == 'r') {
                out.push_back('\r');
                ++i;
                continue;
            }
        }
        out.push_back(raw[i]);
    }
    return out;
}

std::vector<std::string> splitTabFields(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = line.find('\t', start);
        if (pos == std::string::npos) {
            fields.push_back(unescapeField(line.substr(start)));
            break;
        }
        fields.push_back(unescapeField(line.substr(start, pos - start)));
        start = pos + 1;
    }
    return fields;
}

std::string jsonEscape(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (unsigned char ch : input) {
        switch (ch) {
            case '\"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\b':
                out += "\\b";
                break;
            case '\f':
                out += "\\f";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (ch < 0x20U) {
                    const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out.push_back(hex[(ch >> 4U) & 0x0FU]);
                    out.push_back(hex[ch & 0x0FU]);
                } else {
                    out.push_back(static_cast<char>(ch));
                }
                break;
        }
    }
    return out;
}

std::string jsonStr(const std::string& s) {
    return "\"" + jsonEscape(s) + "\"";
}

std::string jsonBool(bool b) {
    return b ? "true" : "false";
}

std::string jsonStringArray(const std::vector<std::string>& items) {
    std::ostringstream oss;
    oss << "[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) oss << ",";
        oss << jsonStr(items[i]);
    }
    oss << "]";
    return oss.str();
}

std::string jsonSchedule(const std::vector<dsa::KhungGioHoc>& lichHoc) {
    std::ostringstream oss;
    oss << "[";
    for (std::size_t i = 0; i < lichHoc.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"thu\":" << lichHoc[i].thu
            << ",\"tietBatDau\":" << lichHoc[i].tietBatDau
            << ",\"tietKetThuc\":" << lichHoc[i].tietKetThuc << "}";
    }
    oss << "]";
    return oss.str();
}

std::string statusToString(dsa::ClassStatus status) {
    return status == dsa::ClassStatus::OPEN ? "OPEN" : "CLOSED";
}

std::string jsonClassObject(const dsa::LopHocPhan& lop) {
    std::ostringstream oss;
    oss << "{"
        << "\"maLop\":" << jsonStr(lop.maLop) << ","
        << "\"maMon\":" << jsonStr(lop.maMon) << ","
        << "\"tenMon\":" << jsonStr(lop.tenMon) << ","
        << "\"giangVien\":" << jsonStr(lop.giangVien) << ","
        << "\"maKhoa\":" << jsonStr(lop.maKhoa) << ","
        << "\"tinChi\":" << lop.tinChi << ","
        << "\"siSo\":" << lop.siSo << ","
        << "\"chiTieu\":" << lop.chiTieu << ","
        << "\"waitlistSize\":" << lop.waitlistSize << ","
        << "\"trangThai\":" << jsonStr(statusToString(lop.trangThai)) << ","
        << "\"lichHoc\":" << jsonSchedule(lop.lichHoc)
        << "}";
    return oss.str();
}

std::string jsonClassList(const std::vector<dsa::LopHocPhan*>& classes) {
    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (const dsa::LopHocPhan* lop : classes) {
        if (lop == nullptr) continue;
        if (!first) oss << ",";
        first = false;
        oss << jsonClassObject(*lop);
    }
    oss << "]";
    return oss.str();
}

void emitResponse(bool ok,
                  const std::string& code,
                  const std::string& message,
                  const std::string& dataJson = "null") {
    std::cout << "__JSON__:{"
              << "\"ok\":" << jsonBool(ok) << ","
              << "\"code\":" << jsonStr(code) << ","
              << "\"message\":" << jsonStr(message) << ","
              << "\"data\":" << dataJson
              << "}\n";
    std::cout.flush();
}

bool parseIntStrict(const std::string& raw, int& outVal) {
    const std::string s = trim(raw);
    if (s.empty()) return false;
    try {
        std::size_t idx = 0;
        const int val = std::stoi(s, &idx);
        if (idx != s.size()) return false;
        outVal = val;
        return true;
    } catch (...) {
        return false;
    }
}

bool parseSizeStrict(const std::string& raw, std::size_t& outVal) {
    int tmp = 0;
    if (!parseIntStrict(raw, tmp) || tmp < 0) {
        return false;
    }
    outVal = static_cast<std::size_t>(tmp);
    return true;
}

bool parseScheduleEncoded(const std::string& encoded, std::vector<dsa::KhungGioHoc>& outSlots) {
    outSlots.clear();
    const std::string cleaned = trim(encoded);
    if (cleaned.empty()) {
        return true;
    }

    std::size_t start = 0;
    while (start <= cleaned.size()) {
        const std::size_t sep = cleaned.find(';', start);
        const std::string token = trim(
            sep == std::string::npos ? cleaned.substr(start)
                                     : cleaned.substr(start, sep - start));
        if (!token.empty()) {
            const std::size_t c1 = token.find(':');
            const std::size_t c2 = (c1 == std::string::npos) ? std::string::npos
                                                             : token.find(':', c1 + 1);
            if (c1 == std::string::npos || c2 == std::string::npos) {
                return false;
            }
            int thu = 0;
            int bd = 0;
            int kt = 0;
            if (!parseIntStrict(token.substr(0, c1), thu) ||
                !parseIntStrict(token.substr(c1 + 1, c2 - c1 - 1), bd) ||
                !parseIntStrict(token.substr(c2 + 1), kt)) {
                return false;
            }
            outSlots.push_back(dsa::KhungGioHoc{thu, bd, kt});
        }
        if (sep == std::string::npos) break;
        start = sep + 1;
    }
    return true;
}

bool parseClassCommand(const std::vector<std::string>& fields,
                       dsa::LopHocPhan& outLop,
                       std::string& outErr) {
    if (fields.size() < 10) {
        outErr = "Thieu tham so lop hoc phan";
        return false;
    }

    outLop = dsa::LopHocPhan{};
    outLop.maLop = trim(fields[1]);
    outLop.maMon = trim(fields[2]);
    outLop.tenMon = trim(fields[3]);
    outLop.giangVien = trim(fields[4]);
    outLop.maKhoa = trim(fields[5]);

    if (!parseIntStrict(fields[6], outLop.tinChi)) {
        outErr = "So tin chi khong phai so nguyen hop le";
        return false;
    }
    if (!parseIntStrict(fields[7], outLop.chiTieu)) {
        outErr = "Chi tieu khong phai so nguyen hop le";
        return false;
    }

    const std::string statusUpper = toUpperCopy(trim(fields[8]));
    if (statusUpper.empty() || statusUpper == "OPEN") {
        outLop.trangThai = dsa::ClassStatus::OPEN;
    } else if (statusUpper == "CLOSED") {
        outLop.trangThai = dsa::ClassStatus::CLOSED;
    } else {
        outErr = "Trang thai lop phai la OPEN hoac CLOSED";
        return false;
    }

    if (!parseScheduleEncoded(fields[9], outLop.lichHoc)) {
        outErr = "Dinh dang lich hoc khong hop le (dung thu:bd:kt;...)";
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    const std::string inputDir = (argc >= 2) ? argv[1] : "data/fixtures";
    const std::string outputDir = (argc >= 3) ? argv[2] : "data/output";

    dsa::RegistrationSystem sys;
    const dsa::OperationResult loadRes = sys.loadFromDirectory(inputDir);

    std::string line;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }

        const std::vector<std::string> fields = splitTabFields(line);
        const std::string cmd = toUpperCopy(trim(fields[0]));

        if (cmd == "QUIT") {
            emitResponse(true, "OK", "Bridge exiting", "null");
            break;
        }

        if (cmd == "META") {
            std::ostringstream data;
            data << "{"
                 << "\"sourceDir\":" << jsonStr(inputDir) << ","
                 << "\"outputDir\":" << jsonStr(outputDir) << ","
                 << "\"classCount\":" << sys.courseStore().size() << ","
                 << "\"studentCount\":" << sys.studentStore().size() << ","
                 << "\"validCourseCount\":" << sys.equivalenceManager().validCourseCount() << ","
                 << "\"equivGroupCount\":" << sys.equivalenceManager().getGroupCount() << ","
                 << "\"loadOk\":" << jsonBool(loadRes.ok) << ","
                 << "\"loadCode\":" << jsonStr(loadRes.code) << ","
                 << "\"loadMessage\":" << jsonStr(loadRes.message)
                 << "}";
            emitResponse(true, "OK", "OK", data.str());
            continue;
        }

        if (cmd == "LIST_STUDENTS") {
            std::vector<const dsa::HoSoSinhVien*> students;
            students.reserve(sys.studentStore().size());
            sys.studentStore().forEach(
                [&students](const std::string&, const dsa::HoSoSinhVien* sv) {
                    if (sv != nullptr) students.push_back(sv);
                });
            std::sort(students.begin(), students.end(),
                      [](const dsa::HoSoSinhVien* a, const dsa::HoSoSinhVien* b) {
                          return a->mssv < b->mssv;
                      });

            std::ostringstream data;
            data << "[";
            for (std::size_t i = 0; i < students.size(); ++i) {
                const dsa::HoSoSinhVien* sv = students[i];
                if (i > 0) data << ",";
                data << "{"
                     << "\"mssv\":" << jsonStr(sv->mssv) << ","
                     << "\"hoTen\":" << jsonStr(sv->hoTen) << ","
                     << "\"maNganh\":" << jsonStr(sv->maNganh) << ","
                     << "\"tongTinChi\":" << sv->tongTinChi << ","
                     << "\"gioiHanTinChi\":" << sv->gioiHanTinChi
                     << "}";
            }
            data << "]";
            emitResponse(true, "OK", "OK", data.str());
            continue;
        }

        if (cmd == "GET_STUDENT") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV");
                continue;
            }
            const std::string mssv = trim(fields[1]);
            const dsa::HoSoSinhVien* sv = sys.studentStore().findStudent(mssv);
            if (sv == nullptr) {
                emitResponse(false, "STUDENT_NOT_FOUND", "Khong tim thay ho so sinh vien: " + mssv);
                continue;
            }

            const std::vector<std::string>* ctdt = sys.curriculumStore().getCurriculum(sv->maNganh);
            const std::vector<std::string> ctdtList = (ctdt != nullptr) ? *ctdt : std::vector<std::string>{};

            std::ostringstream enrolledJson;
            enrolledJson << "[";
            for (std::size_t i = 0; i < sv->lopChinhThuc.size(); ++i) {
                if (i > 0) enrolledJson << ",";
                const std::string& maLop = sv->lopChinhThuc[i];
                const dsa::LopHocPhan* lop = sys.courseStore().findClass(maLop);
                if (lop != nullptr) {
                    enrolledJson << jsonClassObject(*lop);
                } else {
                    enrolledJson << "{\"maLop\":" << jsonStr(maLop)
                                 << ",\"maMon\":\"\",\"tenMon\":\"\",\"giangVien\":\"\",\"maKhoa\":\"\","
                                 << "\"tinChi\":0,\"siSo\":0,\"chiTieu\":0,\"waitlistSize\":0,"
                                 << "\"trangThai\":\"CLOSED\",\"lichHoc\":[]}";
                }
            }
            enrolledJson << "]";

            std::ostringstream waitlistJson;
            waitlistJson << "[";
            for (std::size_t i = 0; i < sv->lopDangCho.size(); ++i) {
                if (i > 0) waitlistJson << ",";
                const dsa::WaitlistRegistration& reg = sv->lopDangCho[i];
                const dsa::LopHocPhan* lop = sys.courseStore().findClass(reg.maLop);
                int fifoPos = 0;
                if (lop != nullptr && lop->waitlist != nullptr) {
                    const auto waiting = lop->waitlist->getWaitingStudents();
                    for (std::size_t idx = 0; idx < waiting.size(); ++idx) {
                        if (waiting[idx].mssv == sv->mssv) {
                            fifoPos = static_cast<int>(idx + 1);
                            break;
                        }
                    }
                }
                waitlistJson << "{"
                             << "\"maLop\":" << jsonStr(reg.maLop) << ","
                             << "\"thoiDiemGhiDanh\":" << jsonStr(reg.thoiDiemGhiDanh) << ","
                             << "\"fifoPosition\":" << fifoPos << ","
                             << "\"classInfo\":" << (lop != nullptr ? jsonClassObject(*lop) : "null")
                             << "}";
            }
            waitlistJson << "]";

            std::ostringstream data;
            data << "{"
                 << "\"mssv\":" << jsonStr(sv->mssv) << ","
                 << "\"hoTen\":" << jsonStr(sv->hoTen) << ","
                 << "\"maNganh\":" << jsonStr(sv->maNganh) << ","
                 << "\"tongTinChi\":" << sv->tongTinChi << ","
                 << "\"gioiHanTinChi\":" << sv->gioiHanTinChi << ","
                 << "\"monDaDat\":" << jsonStringArray(sv->monDaDat) << ","
                 << "\"ctdtMonList\":" << jsonStringArray(ctdtList) << ","
                 << "\"lopChinhThuc\":" << enrolledJson.str() << ","
                 << "\"lopDangCho\":" << waitlistJson.str()
                 << "}";
            emitResponse(true, "OK", "OK", data.str());
            continue;
        }

        if (cmd == "LIST_CLASSES") {
            std::vector<dsa::LopHocPhan*> classes;
            classes.reserve(sys.courseStore().size());
            sys.courseStore().forEach([&classes](const std::string&, dsa::LopHocPhan* lop) {
                if (lop != nullptr) classes.push_back(lop);
            });
            std::sort(classes.begin(), classes.end(),
                      [](const dsa::LopHocPhan* a, const dsa::LopHocPhan* b) {
                          return a->maLop < b->maLop;
                      });
            emitResponse(true, "OK", "OK", jsonClassList(classes));
            continue;
        }

        if (cmd == "FIND_CLASS") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maLop");
                continue;
            }
            const std::string maLop = trim(fields[1]);
            const dsa::LopHocPhan* lop = sys.courseStore().findClass(maLop);
            if (lop == nullptr) {
                emitResponse(false, "CLASS_NOT_FOUND", "Khong tim thay lop hoc phan: " + maLop);
                continue;
            }
            emitResponse(true, "OK", "Tim thay lop " + lop->maLop, jsonClassObject(*lop));
            continue;
        }

        if (cmd == "RANGE_QUERY") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu startCode hoac endCode");
                continue;
            }
            const std::string startCode = trim(fields[1]);
            const std::string endCode = trim(fields[2]);
            const auto found = sys.rangeIndex().rangeQuery(startCode, endCode);
            emitResponse(true, "OK",
                         "Tim thay " + std::to_string(found.size()) + " lop trong khoang [" +
                             startCode + ", " + endCode + "]",
                         jsonClassList(found));
            continue;
        }

        if (cmd == "PREFIX_SEARCH") {
            if (fields.size() < 2) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu prefix");
                continue;
            }
            const std::string prefix = trim(fields[1]);
            std::size_t limit = 10;
            if (fields.size() >= 3 && !trim(fields[2]).empty()) {
                if (!parseSizeStrict(fields[2], limit) || limit == 0) {
                    emitResponse(false, "INVALID_ARGUMENT", "Gioi han K phai > 0");
                    continue;
                }
            }
            const auto found = sys.prefixSearch().searchPrefix(prefix, limit);
            emitResponse(true, "OK",
                         "Tim thay " + std::to_string(found.size()) + " lop OPEN con cho theo tien to '" +
                             prefix + "'",
                         jsonClassList(found));
            continue;
        }

        if (cmd == "FILTER_ELIGIBLE") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV");
                continue;
            }
            const std::string mssv = trim(fields[1]);
            const dsa::HoSoSinhVien* sv = sys.studentStore().findStudent(mssv);
            if (sv == nullptr) {
                emitResponse(false, "STUDENT_NOT_FOUND", "Khong tim thay sinh vien: " + mssv);
                continue;
            }
            const auto eligible = sys.eligibilityChecker().filterEligibleClassesForStudent(*sv);
            emitResponse(true, "OK",
                         "Co " + std::to_string(eligible.size()) + " lop du dieu kien cho " + mssv,
                         jsonClassList(eligible));
            continue;
        }

        if (cmd == "CHECK_ELIGIBILITY") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV hoac maLop");
                continue;
            }
            const std::string mssv = trim(fields[1]);
            const std::string maLop = trim(fields[2]);
            const dsa::HoSoSinhVien* sv = sys.studentStore().findStudent(mssv);
            if (sv == nullptr) {
                emitResponse(false, "STUDENT_NOT_FOUND", "Khong tim thay sinh vien: " + mssv);
                continue;
            }
            const dsa::LopHocPhan* lop = sys.courseStore().findClass(maLop);
            if (lop == nullptr) {
                emitResponse(false, "CLASS_NOT_FOUND", "Khong tim thay lop: " + maLop);
                continue;
            }
            const dsa::OperationResult res =
                sys.eligibilityChecker().checkEligibility(*sv, *lop, true);
            emitResponse(res.ok, res.code, res.message,
                         "{\"mssv\":" + jsonStr(mssv) + ",\"maLop\":" + jsonStr(maLop) + "}");
            continue;
        }

        if (cmd == "EQUIV_GROUP") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maMon");
                continue;
            }
            const std::string maMon = trim(fields[1]);
            const bool valid = sys.equivalenceManager().isValidCourse(maMon);
            const std::string root = sys.equivalenceManager().findRoot(maMon);
            const auto group = sys.equivalenceManager().getEquivalentGroup(maMon);
            std::ostringstream data;
            data << "{"
                 << "\"maMon\":" << jsonStr(maMon) << ","
                 << "\"isValidCourse\":" << jsonBool(valid) << ","
                 << "\"root\":" << jsonStr(root) << ","
                 << "\"group\":" << jsonStringArray(group)
                 << "}";
            emitResponse(true, "OK",
                         valid ? ("Nhom tuong duong cua " + maMon + " co " +
                                  std::to_string(group.size()) + " mon")
                               : ("Ma mon " + maMon + " chua co trong danh muc hop le"),
                         data.str());
            continue;
        }

        if (cmd == "IS_EQUIV") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maMonA hoac maMonB");
                continue;
            }
            const std::string a = trim(fields[1]);
            const std::string b = trim(fields[2]);
            const bool eq = sys.equivalenceManager().isEquivalent(a, b);
            std::ostringstream data;
            data << "{"
                 << "\"maMonA\":" << jsonStr(a) << ","
                 << "\"maMonB\":" << jsonStr(b) << ","
                 << "\"equivalent\":" << jsonBool(eq)
                 << "}";
            emitResponse(true, "OK",
                         eq ? (a + " va " + b + " TUONG DUONG")
                            : (a + " va " + b + " KHONG tuong duong"),
                         data.str());
            continue;
        }

        if (cmd == "ADD_EQUIV") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maMonA hoac maMonB");
                continue;
            }
            const std::string a = trim(fields[1]);
            const std::string b = trim(fields[2]);
            const dsa::EquivalenceUpdateResult upd =
                sys.equivalenceManager().addEquivalenceDetailed(a, b);
            sys.operationLog().append(dsa::OperationLogEntry{
                "ADD_EQUIV",
                a + "<->" + b,
                "",
                upd.result.ok ? "OK" : "FAIL",
                upd.result.message,
            });
            const auto newGroup = sys.equivalenceManager().getEquivalentGroup(a);
            std::ostringstream data;
            data << "{"
                 << "\"merged\":" << jsonBool(upd.merged) << ","
                 << "\"group\":" << jsonStringArray(newGroup)
                 << "}";
            emitResponse(upd.result.ok, upd.result.code, upd.result.message, data.str());
            continue;
        }

        if (cmd == "REGISTER") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV hoac maLop");
                continue;
            }
            const dsa::OperationResult res = sys.registerCourse(trim(fields[1]), trim(fields[2]));
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "CANCEL_REG") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV hoac maLop");
                continue;
            }
            const dsa::OperationResult res =
                sys.cancelRegistration(trim(fields[1]), trim(fields[2]));
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "JOIN_WAITLIST") {
            if (fields.size() < 4) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV, maLop hoac timestamp");
                continue;
            }
            const dsa::OperationResult res =
                sys.joinWaitlist(trim(fields[1]), trim(fields[2]), trim(fields[3]));
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "LEAVE_WAITLIST") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV hoac maLop");
                continue;
            }
            const dsa::OperationResult res = sys.leaveWaitlist(trim(fields[1]), trim(fields[2]));
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "PROMOTE_WAITLIST") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maLop");
                continue;
            }
            const std::string maLop = trim(fields[1]);
            const int promoted = sys.promoteWaitlistForClass(maLop);
            emitResponse(true, "OK",
                         "Da xet don FIFO cho " + maLop + ": " + std::to_string(promoted) + " sinh vien",
                         "{\"maLop\":" + jsonStr(maLop) + ",\"promoted\":" + std::to_string(promoted) + "}");
            continue;
        }

        if (cmd == "CLASS_WAITLIST") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maLop");
                continue;
            }
            const std::string maLop = trim(fields[1]);
            const dsa::LopHocPhan* lop = sys.courseStore().findClass(maLop);
            if (lop == nullptr) {
                emitResponse(false, "CLASS_NOT_FOUND", "Khong tim thay lop: " + maLop);
                continue;
            }

            std::vector<dsa::WaitlistNode> waiting;
            if (lop->waitlist != nullptr) {
                waiting = lop->waitlist->getWaitingStudents();
            }

            std::ostringstream listJson;
            std::ostringstream mapJson;
            listJson << "[";
            mapJson << "[";
            for (std::size_t i = 0; i < waiting.size(); ++i) {
                const std::string nodeId = "N" + std::to_string(i + 1);
                if (i > 0) {
                    listJson << ",";
                    mapJson << ",";
                }
                listJson << "{"
                         << "\"nodeId\":" << jsonStr(nodeId) << ","
                         << "\"mssv\":" << jsonStr(waiting[i].mssv) << ","
                         << "\"time\":" << jsonStr(waiting[i].thoiDiemGhiDanh)
                         << "}";
                mapJson << "{"
                        << "\"mssv\":" << jsonStr(waiting[i].mssv) << ","
                        << "\"nodeId\":" << jsonStr(nodeId)
                        << "}";
            }
            listJson << "]";
            mapJson << "]";

            std::ostringstream data;
            data << "{"
                 << "\"maLop\":" << jsonStr(lop->maLop) << ","
                 << "\"trangThai\":" << jsonStr(statusToString(lop->trangThai)) << ","
                 << "\"waitlist\":" << listJson.str() << ","
                 << "\"waitlistMap\":" << mapJson.str()
                 << "}";
            emitResponse(true, "OK", "OK", data.str());
            continue;
        }

        if (cmd == "MOST_OVERLOADED") {
            const std::string most = sys.overloadManager().getMostOverloaded();
            const auto snap = sys.overloadManager().getHeapSnapshot();

            std::ostringstream heapJson;
            std::ostringstream mapJson;
            heapJson << "[";
            mapJson << "[";
            for (std::size_t i = 0; i < snap.size(); ++i) {
                if (i > 0) {
                    heapJson << ",";
                    mapJson << ",";
                }
                heapJson << "{"
                         << "\"index\":" << snap[i].index << ","
                         << "\"maLop\":" << jsonStr(snap[i].maLop) << ","
                         << "\"waitlistSize\":" << snap[i].waitlistSize << ","
                         << "\"mappedIndex\":" << snap[i].mappedIndex
                         << "}";
                mapJson << "{"
                        << "\"maLop\":" << jsonStr(snap[i].maLop) << ","
                        << "\"index\":" << snap[i].mappedIndex
                        << "}";
            }
            heapJson << "]";
            mapJson << "]";

            std::ostringstream data;
            data << "{"
                 << "\"mostOverloaded\":" << jsonStr(most) << ","
                 << "\"heap\":" << heapJson.str() << ","
                 << "\"heapMap\":" << mapJson.str()
                 << "}";
            emitResponse(true, "OK", "OK", data.str());
            continue;
        }

        if (cmd == "SUGGEST_ALTERNATIVES") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV hoac maLopHienTai");
                continue;
            }
            const std::string mssv = trim(fields[1]);
            const std::string maLop = trim(fields[2]);
            const auto alts = sys.suggestAlternatives(mssv, maLop);
            emitResponse(true, "OK",
                         "Tim thay " + std::to_string(alts.size()) + " lop thay the cho " + mssv +
                             " (dang cho " + maLop + ")",
                         jsonClassList(alts));
            continue;
        }

        if (cmd == "REVIEW_ALL_ALTERNATIVES") {
            const auto snap = sys.overloadManager().getHeapSnapshot();
            std::ostringstream data;
            data << "[";
            bool first = true;
            for (const dsa::HeapSnapshotEntry& entry : snap) {
                const dsa::LopHocPhan* lop = sys.courseStore().findClass(entry.maLop);
                if (lop == nullptr || lop->waitlist == nullptr) continue;
                const auto waiting = lop->waitlist->getWaitingStudents();
                for (const dsa::WaitlistNode& node : waiting) {
                    const auto alts = sys.suggestAlternatives(node.mssv, lop->maLop);
                    if (!first) data << ",";
                    first = false;
                    data << "{"
                         << "\"waitingClass\":" << jsonStr(lop->maLop) << ","
                         << "\"maMon\":" << jsonStr(lop->maMon) << ","
                         << "\"mssv\":" << jsonStr(node.mssv) << ","
                         << "\"thoiDiemGhiDanh\":" << jsonStr(node.thoiDiemGhiDanh) << ","
                         << "\"alternatives\":" << jsonClassList(alts)
                         << "}";
                }
            }
            data << "]";
            emitResponse(true, "OK", "Da ra soat goi y lop thay the cho cac lop OPEN co cho",
                         data.str());
            continue;
        }

        if (cmd == "CONFIRM_ALT") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu MSSV hoac maLopThayThe");
                continue;
            }
            const dsa::OperationResult res =
                sys.confirmAlternativeRegistration(trim(fields[1]), trim(fields[2]));
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "OPEN_CLASS" || cmd == "UPDATE_CLASS") {
            dsa::LopHocPhan lop;
            std::string err;
            if (!parseClassCommand(fields, lop, err)) {
                emitResponse(false, "INVALID_ARGUMENT", err);
                continue;
            }
            const dsa::OperationResult res =
                (cmd == "OPEN_CLASS") ? sys.openClass(lop) : sys.updateClass(lop);
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "CLOSE_CLASS") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maLop");
                continue;
            }
            const dsa::OperationResult res = sys.closeClass(trim(fields[1]));
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "CANCEL_CLASS") {
            if (fields.size() < 2 || trim(fields[1]).empty()) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maLop");
                continue;
            }
            const dsa::OperationResult res = sys.cancelClass(trim(fields[1]));
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "INCREASE_CAPACITY") {
            if (fields.size() < 3) {
                emitResponse(false, "INVALID_ARGUMENT", "Thieu maLop hoac newCap");
                continue;
            }
            int newCap = 0;
            if (!parseIntStrict(fields[2], newCap)) {
                emitResponse(false, "INVALID_ARGUMENT", "Chi tieu moi khong phai so nguyen hop le");
                continue;
            }
            const dsa::OperationResult res = sys.increaseCapacity(trim(fields[1]), newCap);
            emitResponse(res.ok, res.code, res.message);
            continue;
        }

        if (cmd == "GET_LOGS") {
            const std::string keyword =
                (fields.size() >= 2) ? toLowerCopy(trim(fields[1])) : std::string();
            const auto& entries = sys.operationLog().entries();
            std::ostringstream data;
            data << "[";
            bool first = true;
            for (std::size_t idx = entries.size(); idx > 0; --idx) {
                const dsa::OperationLogEntry& e = entries[idx - 1];
                if (!keyword.empty()) {
                    const bool match =
                        toLowerCopy(e.actionType).find(keyword) != std::string::npos ||
                        toLowerCopy(e.relatedId).find(keyword) != std::string::npos ||
                        toLowerCopy(e.status).find(keyword) != std::string::npos ||
                        toLowerCopy(e.detail).find(keyword) != std::string::npos;
                    if (!match) continue;
                }
                if (!first) data << ",";
                first = false;
                data << "{"
                     << "\"actionType\":" << jsonStr(e.actionType) << ","
                     << "\"relatedId\":" << jsonStr(e.relatedId) << ","
                     << "\"timestamp\":" << jsonStr(e.timestamp) << ","
                     << "\"status\":" << jsonStr(e.status) << ","
                     << "\"detail\":" << jsonStr(e.detail)
                     << "}";
            }
            data << "]";
            emitResponse(true, "OK", "OK", data.str());
            continue;
        }

        if (cmd == "SAVE") {
            const dsa::OperationResult res = sys.saveToDirectory(outputDir);
            emitResponse(res.ok, res.code, res.message,
                         "{\"outputDir\":" + jsonStr(outputDir) + "}");
            continue;
        }

        emitResponse(false, "UNKNOWN_COMMAND", "Lenh khong ho tro: " + cmd);
    }

    return 0;
}
