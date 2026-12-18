#include "core/coordinator/RegistrationSystem.hpp"

#include <cassert>
#include <iostream>

int main() {
    dsa::RegistrationSystem system;

    // Gọi chéo qua cả 3 tệp coordinator (.cpp) để kiểm chứng liên kết build M0
    const dsa::OperationResult regRes = system.registerCourse("23520001", "IT001.O11");
    assert(!regRes.ok);
    assert(regRes.code == "NOT_IMPLEMENTED");

    dsa::LopHocPhan newClass;
    newClass.maLop = "IT001.O11";
    const dsa::OperationResult openRes = system.openClass(newClass);
    assert(!openRes.ok);
    assert(openRes.code == "NOT_IMPLEMENTED");

    const dsa::OperationResult capRes = system.increaseCapacity("IT001.O11", 50);
    assert(!capRes.ok);
    assert(capRes.code == "NOT_IMPLEMENTED");

    std::cout << "[PASS] Integration smoke test passed\n";
    return 0;
}
