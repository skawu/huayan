#include "HealthService.h"
#include <iostream>
#include <stdexcept>

bool contains(const std::string& text, const std::string& code) { return text.find(code) != std::string::npos; }

int main() {
    huayan::infrastructure::support::HealthRepository repository;
    huayan::service::support::HealthService service(repository);
    huayan::domain::support::HealthSubject subject;
    subject.subjectId = "subject-1";
    service.registerSubject(subject);
    huayan::domain::support::HealthStatus status;
    status.subjectId = "subject-1";
    status.status = "ready";
    service.reportStatus(status);
    bool ok = service.getStatus("subject-1").has_value();
    bool rejected = false;
    try { (void)service.getStatus("../escape"); }
    catch (const std::exception& ex) { rejected = contains(ex.what(), "HEALTH_PARAM_ERROR"); }
    ok = ok && rejected;
    std::cout << "health service: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}
