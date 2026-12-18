#include "presentation/CliApp.hpp"

#include <iostream>

// Owner: Trần Thành Công (CON-04)

namespace dsa {

CliApp::CliApp(RegistrationSystem& system) : system_(system) {}

int CliApp::run() {
    // TODO(CON-04): Xây dựng CLI và adapter gọi API RegistrationSystem
    (void)system_;
    std::cout << "[CourseRegistration] Starter scaffold M0 san sang.\n";
    return 0;
}

}  // namespace dsa
