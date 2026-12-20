#include "presentation/CliApp.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <iostream>
#include <string>
#include <vector>

// Owner: Trần Thành Công (CON-04 — Giao diện CLI đầy đủ kiểm thử toàn hệ thống)

namespace dsa {

namespace {

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "";
    }
    return line;
}

std::string readLineDefault(const std::string& prompt, const std::string& defaultVal) {
    std::string line = readLine(prompt);
    return line.empty() ? defaultVal : line;
}

bool readInt(const std::string& prompt, int& outValue) {
    while (true) {
        std::string raw = readLine(prompt);
        if (std::cin.eof()) {
            return false;
        }
        if (raw.empty()) {
            std::cout << "[Loi] Vui long nhap mot so nguyen.\n";
            continue;
        }
        try {
            std::size_t pos = 0;
            int val = std::stoi(raw, &pos);
            if (pos != raw.size()) {
                std::cout << "[Loi] Gia tri khong hop le, vui long nhap lai.\n";
                continue;
            }
            outValue = val;
            return true;
        } catch (...) {
            std::cout << "[Loi] Gia tri khong hop le, vui long nhap lai.\n";
        }
    }
}

void printResult(const OperationResult& res) {
    std::cout << (res.ok ? "[THANH CONG] " : "[THAT BAI] ");
    if (!res.code.empty()) {
        std::cout << "(" << res.code << ") ";
    }
    std::cout << res.message << "\n";
}

void printSchedule(const std::vector<KhungGioHoc>& lichHoc) {
    if (lichHoc.empty()) {
        std::cout << "Chua co lich hoc";
        return;
    }
    for (std::size_t i = 0; i < lichHoc.size(); ++i) {
        if (i > 0) std::cout << "; ";
        std::cout << "Thu " << lichHoc[i].thu
                  << " (" << lichHoc[i].tietBatDau << "-" << lichHoc[i].tietKetThuc << ")";
    }
}

void printClassDetail(const LopHocPhan* lop) {
    if (lop == nullptr) {
        std::cout << "[Khong tim thay lop hoc phan]\n";
        return;
    }
    std::cout << "  - Ma lop: " << lop->maLop
              << " | Ma mon: " << lop->maMon
              << " | Ten mon: " << lop->tenMon << "\n"
              << "    GV: " << lop->giangVien
              << " | Khoa: " << lop->maKhoa
              << " | Tin chi: " << lop->tinChi << "\n"
              << "    Si so: " << lop->siSo << "/" << lop->chiTieu
              << " | Trang thai: " << (lop->trangThai == ClassStatus::OPEN ? "OPEN" : "CLOSED")
              << " | Waitlist: " << lop->waitlistSize << "\n"
              << "    Lich hoc: ";
    printSchedule(lop->lichHoc);
    std::cout << "\n";
}

void printStudentDetail(const HoSoSinhVien* sv) {
    if (sv == nullptr) {
        std::cout << "[Khong tim thay sinh vien]\n";
        return;
    }
    std::cout << "  - MSSV: " << sv->mssv
              << " | Ho ten: " << sv->hoTen
              << " | Nganh: " << sv->maNganh << "\n"
              << "    Tin chi: " << sv->tongTinChi << "/" << sv->gioiHanTinChi << "\n"
              << "    Mon da dat (" << sv->monDaDat.size() << "): ";
    for (std::size_t i = 0; i < sv->monDaDat.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << sv->monDaDat[i];
    }
    std::cout << "\n    Lop chinh thuc (" << sv->lopChinhThuc.size() << "): ";
    for (std::size_t i = 0; i < sv->lopChinhThuc.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << sv->lopChinhThuc[i];
    }
    std::cout << "\n    Lop dang cho (" << sv->lopDangCho.size() << "): ";
    for (std::size_t i = 0; i < sv->lopDangCho.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << sv->lopDangCho[i].maLop << " (" << sv->lopDangCho[i].thoiDiemGhiDanh << ")";
    }
    std::cout << "\n";
}

void printOperationLogs(const OperationLog& log, std::size_t lastN) {
    const auto& entries = log.entries();
    if (entries.empty()) {
        std::cout << "[Chua co nhat ky thao tac nao]\n";
        return;
    }
    std::size_t start = entries.size() > lastN ? entries.size() - lastN : 0;
    std::cout << "--- Nhat ky " << (entries.size() - start)
              << "/" << entries.size() << " thao tac gan nhat ---\n";
    for (std::size_t i = start; i < entries.size(); ++i) {
        const auto& e = entries[i];
        std::cout << "[" << e.timestamp << "] " << e.actionType
                  << " | ID=" << e.relatedId
                  << " | " << e.status
                  << " | " << e.detail << "\n";
    }
}

LopHocPhan inputLopHocPhan() {
    LopHocPhan lop;
    lop.maLop = readLine("Nhap ma lop (vd: DSA2301_01): ");
    lop.maMon = readLine("Nhap ma mon (vd: DSA2301): ");
    lop.tenMon = readLine("Nhap ten mon: ");
    lop.giangVien = readLine("Nhap ten giang vien: ");
    lop.maKhoa = readLine("Nhap ma khoa: ");

    readInt("Nhap so tin chi: ", lop.tinChi);
    readInt("Nhap chi tieu toi da: ", lop.chiTieu);
    lop.siSo = 0;
    lop.trangThai = ClassStatus::OPEN;

    int soKhungGio = 0;
    if (readInt("Nhap so buoi/khung gio hoc (0 neu bo qua): ", soKhungGio) && soKhungGio > 0) {
        for (int i = 0; i < soKhungGio; ++i) {
            KhungGioHoc kg;
            std::cout << "  -- Khung gio " << (i + 1) << " --\n";
            readInt("  Thu (2-8): ", kg.thu);
            readInt("  Tiet bat dau (1-16): ", kg.tietBatDau);
            readInt("  Tiet ket thuc (1-16): ", kg.tietKetThuc);
            lop.lichHoc.push_back(kg);
        }
    }
    return lop;
}

void runStudentMenu(RegistrationSystem& system) {
    while (true) {
        std::cout << "\n===== MENU SINH VIEN =====\n"
                  << "1. Goi y ma lop OPEN con cho theo tien to (YC3 - Trie)\n"
                  << "2. Dang ky hoc phan (YC1, YC2)\n"
                  << "3. Huy dang ky hoc phan (YC1)\n"
                  << "4. Vao danh sach cho - Waitlist (YC1)\n"
                  << "5. Rut khoi danh sach cho (YC1)\n"
                  << "6. Goi y lop thay the cung ma mon (YC4)\n"
                  << "7. Xac nhan dang ky lop thay the (YC4)\n"
                  << "8. Xem ho so sinh vien\n"
                  << "0. Quay lai menu chinh\n";

        int choice = -1;
        if (!readInt("Chon chuc nang: ", choice) || choice == 0) {
            return;
        }

        switch (choice) {
            case 1: {
                std::string prefix = readLine("Nhap tien to ma lop (vd: PRG1101): ");
                int limit = 10;
                readInt("So ket qua toi da K: ", limit);
                if (limit <= 0) {
                    std::cout << "[KET QUA] K <= 0, khong co ket qua.\n";
                    break;
                }
                auto results = system.prefixSearch().searchPrefix(prefix, static_cast<std::size_t>(limit));
                std::cout << "[YC3] Tim thay " << results.size() << " lop OPEN con cho:\n";
                for (const LopHocPhan* lop : results) {
                    printClassDetail(lop);
                }
                break;
            }
            case 2: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                printResult(system.registerCourse(mssv, maLop));
                break;
            }
            case 3: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                printResult(system.cancelRegistration(mssv, maLop));
                break;
            }
            case 4: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                std::string timestamp = readLineDefault(
                    "Nhap thoi diem ghi danh (Enter = 2026-12-21T08:00:00): ",
                    "2026-12-21T08:00:00");
                printResult(system.joinWaitlist(mssv, maLop, timestamp));
                break;
            }
            case 5: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                printResult(system.leaveWaitlist(mssv, maLop));
                break;
            }
            case 6: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop hien tai dang cho: ");
                auto alts = system.suggestAlternatives(mssv, maLop);
                std::cout << "[YC4] Tim thay " << alts.size() << " lop thay the hop le:\n";
                for (const LopHocPhan* lop : alts) {
                    printClassDetail(lop);
                }
                break;
            }
            case 7: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLopThayThe = readLine("Nhap ma lop thay the: ");
                printResult(system.confirmAlternativeRegistration(mssv, maLopThayThe));
                break;
            }
            case 8: {
                std::string mssv = readLine("Nhap MSSV: ");
                printStudentDetail(system.studentStore().findStudent(mssv));
                break;
            }
            default:
                std::cout << "[Loi] Lua chon khong hop le.\n";
                break;
        }
    }
}

void runAdminMenu(RegistrationSystem& system) {
    while (true) {
        std::cout << "\n===== MENU PHONG DAO TAO =====\n"
                  << "1. Tra cuu lop theo ma lop (MC1)\n"
                  << "2. Duyet lop theo khoang ma mon [start, end] (MC2a)\n"
                  << "3. Xem lop OPEN qua tai nhat & top waitlist (MC2b)\n"
                  << "4. Mo lop hoc phan moi\n"
                  << "5. Cap nhat thong tin lop hoc phan\n"
                  << "6. Tang chi tieu lop hoc phan\n"
                  << "7. Xet don danh sach cho (FIFO) cho lop\n"
                  << "8. Dong lop hoc phan (CLOSED)\n"
                  << "9. Huy lop hoc phan\n"
                  << "10. Quan ly mon tuong duong (YC5)\n"
                  << "11. Xem nhat ky thao tac gan nhat\n"
                  << "0. Quay lai menu chinh\n";

        int choice = -1;
        if (!readInt("Chon chuc nang: ", choice) || choice == 0) {
            return;
        }

        switch (choice) {
            case 1: {
                std::string maLop = readLine("Nhap ma lop: ");
                printClassDetail(system.courseStore().findClass(maLop));
                break;
            }
            case 2: {
                std::string startCode = readLine("Nhap ma mon bat dau (start_code): ");
                std::string endCode = readLine("Nhap ma mon ket thuc (end_code): ");
                auto list = system.rangeIndex().rangeQuery(startCode, endCode);
                std::cout << "[MC2a] Tim thay " << list.size() << " lop:\n";
                for (const LopHocPhan* lop : list) {
                    printClassDetail(lop);
                }
                break;
            }
            case 3: {
                std::string top = system.overloadManager().getMostOverloaded();
                if (top.empty()) {
                    std::cout << "[MC2b] Hien khong co lop OPEN nao co nguoi cho.\n";
                    break;
                }
                std::cout << "[MC2b] Lop OPEN qua tai nhat: " << top << "\n";
                printClassDetail(system.courseStore().findClass(top));
                auto topList = system.overloadManager().getActiveWaitlistClasses(5);
                std::cout << "  -- Top " << topList.size() << " lop co waitlist --\n";
                for (const auto& item : topList) {
                    std::cout << "    " << item.first << ": " << item.second << " SV cho\n";
                }
                break;
            }
            case 4: {
                LopHocPhan lop = inputLopHocPhan();
                printResult(system.openClass(lop));
                break;
            }
            case 5: {
                LopHocPhan lop = inputLopHocPhan();
                printResult(system.updateClass(lop));
                break;
            }
            case 6: {
                std::string maLop = readLine("Nhap ma lop: ");
                int newCap = 0;
                if (readInt("Nhap chi tieu moi: ", newCap)) {
                    printResult(system.increaseCapacity(maLop, newCap));
                }
                break;
            }
            case 7: {
                std::string maLop = readLine("Nhap ma lop: ");
                int promoted = system.promoteWaitlistForClass(maLop);
                std::cout << "[KET QUA] Da xet don " << promoted
                          << " sinh vien tu danh sach cho.\n";
                break;
            }
            case 8: {
                std::string maLop = readLine("Nhap ma lop can dong: ");
                printResult(system.closeClass(maLop));
                break;
            }
            case 9: {
                std::string maLop = readLine("Nhap ma lop can huy: ");
                printResult(system.cancelClass(maLop));
                break;
            }
            case 10: {
                std::cout << "  a) Them cap mon tuong duong\n"
                          << "  b) Xem nhom tuong duong cua 1 mon\n"
                          << "  c) Kiem tra 2 mon co tuong duong khong\n"
                          << "  d) Xem danh sach quy dinh goc\n";
                std::string sub = readLine("  Chon (a/b/c/d): ");
                if (sub == "a" || sub == "A") {
                    std::string a = readLine("  Nhap maMonA: ");
                    std::string b = readLine("  Nhap maMonB: ");
                    auto upd = system.equivalenceManager().addEquivalenceDetailed(a, b);
                    printResult(upd.result);
                } else if (sub == "b" || sub == "B") {
                    std::string m = readLine("  Nhap ma mon: ");
                    auto grp = system.equivalenceManager().getEquivalentGroup(m);
                    std::cout << "  Nhom (" << grp.size() << "): ";
                    for (std::size_t i = 0; i < grp.size(); ++i) {
                        if (i > 0) std::cout << ", ";
                        std::cout << grp[i];
                    }
                    std::cout << "\n";
                } else if (sub == "c" || sub == "C") {
                    std::string a = readLine("  Nhap maMonA: ");
                    std::string b = readLine("  Nhap maMonB: ");
                    bool eq = system.equivalenceManager().isEquivalent(a, b);
                    std::cout << "  Ket qua: " << (eq ? "TUONG DUONG" : "KHONG TUONG DUONG") << "\n";
                } else if (sub == "d" || sub == "D") {
                    const auto& rules = system.equivalenceManager().getOriginalRules();
                    std::cout << "  Tong so quy dinh: " << rules.size() << "\n";
                    for (const auto& r : rules) {
                        std::cout << "    - " << r.maMonA << " <-> " << r.maMonB << "\n";
                    }
                } else {
                    std::cout << "[Loi] Lua chon khong hop le.\n";
                }
                break;
            }
            case 11: {
                int n = 20;
                readInt("So dong log gan nhat can xem: ", n);
                if (n > 0) {
                    printOperationLogs(system.operationLog(), static_cast<std::size_t>(n));
                }
                break;
            }
            default:
                std::cout << "[Loi] Lua chon khong hop le.\n";
                break;
        }
    }
}

}  // namespace

CliApp::CliApp(RegistrationSystem& system) : system_(system) {}

int CliApp::run() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << "==============================================\n"
              << "  HE THONG QUAN LY DANG KY HOC PHAN (DSA)\n"
              << "==============================================\n";

    while (true) {
        std::cout << "\n----- MENU CHINH -----\n"
                  << "  [Du lieu hien tai: " << system_.courseStore().size() << " lop | "
                  << system_.studentStore().size() << " SV | "
                  << system_.operationLog().entries().size() << " log]\n"
                  << "1. Nap du lieu JSON (Bulk Load)\n"
                  << "2. Che do Sinh vien (YC1-YC4)\n"
                  << "3. Che do Phong Dao tao (MC1, MC2a, MC2b, YC5)\n"
                  << "4. Luu du lieu JSON dau ra (5 file)\n"
                  << "0. Thoat chuong trinh\n";

        int role = -1;
        if (!readInt("Chon chuc nang: ", role) || role == 0) {
            std::cout << "Da thoat chuong trinh.\n";
            break;
        }

        switch (role) {
            case 1: {
                std::string dir = readLineDefault(
                    "Nhap thu muc JSON dau vao (Enter = data/fixtures): ",
                    "data/fixtures");
                printResult(system_.loadFromDirectory(dir));
                break;
            }
            case 2:
                runStudentMenu(system_);
                break;
            case 3:
                runAdminMenu(system_);
                break;
            case 4: {
                std::string dir = readLineDefault(
                    "Nhap thu muc JSON dau ra (Enter = data/output): ",
                    "data/output");
                printResult(system_.saveToDirectory(dir));
                break;
            }
            default:
                std::cout << "[Loi] Lua chon khong hop le.\n";
                break;
        }
    }
    return 0;
}

}  // namespace dsa