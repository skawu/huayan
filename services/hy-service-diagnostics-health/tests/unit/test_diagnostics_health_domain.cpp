#include <huayan/domain/support/SupportModels.h>
#include <iostream>

int main() {
    huayan::domain::support::HealthSubject subject;
    subject.subjectId = "subject-1";
    subject.name = "service-a";
    huayan::domain::support::HealthStatus status;
    status.subjectId = "subject-1";
    status.status = "ready";
    const bool ok = subject.subjectId == status.subjectId && status.status == "ready";
    std::cout << "health domain: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}
