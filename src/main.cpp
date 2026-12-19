#include "core/coordinator/RegistrationSystem.h"
#include "presentation/CliApp.h"

int main() {
    dsa::RegistrationSystem system;
    dsa::CliApp app(system);
    return app.run();
}
