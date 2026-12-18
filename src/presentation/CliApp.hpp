#pragma once

// Owner: Trần Thành Công (CON-04)

#include "core/coordinator/RegistrationSystem.hpp"

namespace dsa {

class CliApp {
public:
    explicit CliApp(RegistrationSystem& system);
    int run();

private:
    RegistrationSystem& system_;
};

}  // namespace dsa
