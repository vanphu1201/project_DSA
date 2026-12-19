#include "presentation/CliApp.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <iostream>
#include <limits>
#include <string>
#include <vector>

// Owner: Trần Thành Công (CON-04)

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

LopHocPhan inputLopHocPhan() {
    LopHocPhan lop;
    lop.maLop = readLine("Nhap ma lop (vd: CS101-01): ");
    lop.maMon = readLine("Nhap ma mon (vd: CS101): ");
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
            readInt("  Tiet bat dau: ", kg.tietBatDau);
            readInt("  Tiet ket thuc: ", kg.tietKetThuc);
            lop.lichHoc.push_back(kg);
        }
    }
    return lop;
}

void runStudentMenu(RegistrationSystem& system) {
    while (true) {
        std::cout << "\n===== MENU SINH VIEN =====\n"
                  << "1. Dang ky hoc phan\n"
                  << "2. Huy dang ky hoc phan\n"
                  << "3. Vao danh sach cho (Waitlist)\n"
                  << "4. Rut khoi danh sach cho\n"
                  << "5. Xac nhan dang ky lop thay the (YC4)\n"
                  << "0. Quay lai menu chinh\n";

        int choice = -1;
        if (!readInt("Chon chuc nang: ", choice) || choice == 0) {
            return;
        }

        switch (choice) {
            case 1: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                printResult(system.registerCourse(mssv, maLop));
                break;
            }
            case 2: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                printResult(system.cancelRegistration(mssv, maLop));
                break;
            }
            case 3: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                std::string timestamp = readLine("Nhap thoi diem ghi danh (vd: 2026-12-20T08:00:00): ");
                printResult(system.joinWaitlist(mssv, maLop, timestamp));
                break;
            }
            case 4: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLop = readLine("Nhap ma lop: ");
                printResult(system.leaveWaitlist(mssv, maLop));
                break;
            }
            case 5: {
                std::string mssv = readLine("Nhap MSSV: ");
                std::string maLopThayThe = readLine("Nhap ma lop thay the: ");
                printResult(system.confirmAlternativeRegistration(mssv, maLopThayThe));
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
                  << "1. Mo lop hoc phan moi\n"
                  << "2. Cap nhat thong tin lop hoc phan\n"
                  << "3. Tang chi tieu lop hoc phan\n"
                  << "4. Xet don danh sach cho (FIFO) cho lop\n"
                  << "5. Dong lop hoc phan (CLOSED)\n"
                  << "6. Huy lop hoc phan\n"
                  << "0. Quay lai menu chinh\n";

        int choice = -1;
        if (!readInt("Chon chuc nang: ", choice) || choice == 0) {
            return;
        }

        switch (choice) {
            case 1: {
                LopHocPhan lop = inputLopHocPhan();
                printResult(system.openClass(lop));
                break;
            }
            case 2: {
                LopHocPhan lop = inputLopHocPhan();
                printResult(system.updateClass(lop));
                break;
            }
            case 3: {
                std::string maLop = readLine("Nhap ma lop: ");
                int newCap = 0;
                if (readInt("Nhap chi tieu moi: ", newCap)) {
                    printResult(system.increaseCapacity(maLop, newCap));
                }
                break;
            }
            case 4: {
                std::string maLop = readLine("Nhap ma lop: ");
                int promoted = system.promoteWaitlistForClass(maLop);
                std::cout << "[KET QUA] Da xet don " << promoted
                          << " sinh vien tu danh sach cho.\n";
                break;
            }
            case 5: {
                std::string maLop = readLine("Nhap ma lop can dong: ");
                printResult(system.closeClass(maLop));
                break;
            }
            case 6: {
                std::string maLop = readLine("Nhap ma lop can huy: ");
                printResult(system.cancelClass(maLop));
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
                  << "1. Che do Sinh vien\n"
                  << "2. Che do Phong Dao tao\n"
                  << "0. Thoat chuong trinh\n";

        int role = -1;
        if (!readInt("Chon vai tro: ", role) || role == 0) {
            std::cout << "Da thoat chuong trinh.\n";
            break;
        }

        switch (role) {
            case 1:
                runStudentMenu(system_);
                break;
            case 2:
                runAdminMenu(system_);
                break;
            default:
                std::cout << "[Loi] Lua chon khong hop le.\n";
                break;
        }
    }
    return 0;
}

}  // namespace dsa