#include "core/coordinator/RegistrationSystem.h"

#include <cassert>
#include <iostream>

int main() {
    dsa::RegistrationSystem system;

    // Gọi chéo qua cả 3 tệp coordinator (.cpp) để kiểm chứng tích hợp thực tế
    const dsa::OperationResult regRes = system.registerCourse("23520001", "IT001.O11");
    assert(!regRes.ok);
    assert(regRes.code == "CLASS_NOT_FOUND");

    dsa::LopHocPhan newClass;
    newClass.maLop = "IT001.O11";
    newClass.maMon = "IT001";
    newClass.tenMon = "Nhap mon lap trinh";
    newClass.tinChi = 4;
    newClass.chiTieu = 40;
    const dsa::OperationResult openRes = system.openClass(newClass);
    assert(openRes.ok);

    const dsa::OperationResult capRes = system.increaseCapacity("IT001.O11", 50);
    assert(capRes.ok);
    assert(system.courseStore().findClass("IT001.O11")->chiTieu == 50);

    // Kiểm chứng tích hợp BulkLoader qua RegistrationSystem::loadFromDirectory
    dsa::RegistrationSystem loaded;
    const dsa::OperationResult loadRes = loaded.loadFromDirectory("data/fixtures");
    assert(loadRes.ok);
    assert(loaded.courseStore().size() > 0);

    std::cout << "[PASS] Integration smoke test passed\n";
    return 0;
}
