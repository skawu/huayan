#include "AuditService.h"
#include <iostream>
#include <stdexcept>

bool contains(const std::string& text, const std::string& code) { return text.find(code) != std::string::npos; }

int main() {
    huayan::infrastructure::support::AuditRepository repository;
    huayan::service::support::AuditService service(repository);
    huayan::domain::support::AuditEvent event;
    event.eventId = "event-1";
    service.appendEvent(event);
    bool ok = service.getEvent("event-1").has_value();
    bool rejected = false;
    try { (void)service.getEvent("../escape"); }
    catch (const std::exception& ex) { rejected = contains(ex.what(), "AUDIT_PARAM_ERROR"); }
    ok = ok && rejected;
    std::cout << "service: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}
