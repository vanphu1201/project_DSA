#include "core/coordinator/RegistrationSystem.hpp"
#include "presentation/CliApp.hpp"

int main() {
    dsa::RegistrationSystem system;
    dsa::CliApp app(system);
    return app.run();
}
