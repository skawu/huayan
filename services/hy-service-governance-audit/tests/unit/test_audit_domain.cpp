#include <huayan/domain/support/SupportModels.h>
#include <iostream>

int main() {
    huayan::domain::support::AuditEvent event;
    event.eventId = "event-1";
    const bool ok = event.eventId == "event-1";
    std::cout << "domain: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}
