#include <huayan/domain/support/SupportModels.h>
#include <iostream>

namespace {
int total = 0;
int passed = 0;
void check(bool condition, const char* name) {
    ++total;
    if (condition) { ++passed; std::cout << "  ok " << name << '\n'; }
    else { std::cout << "  failed " << name << '\n'; }
}
}

int main() {
    using namespace huayan::domain::support;
    IdentitySubject subject;
    subject.subjectId = "subject-1";
    subject.subjectType = "user";
    UserIdentity user;
    user.userId = "user-1";
    ServiceIdentity service;
    service.serviceId = "service-1";
    LoginSession session;
    session.sessionId = "session-1";
    check(subject.subjectId == "subject-1", "subject constructed");
    check(user.userId == "user-1", "user constructed");
    check(service.serviceId == "service-1", "service constructed");
    check(session.sessionId == "session-1", "session constructed");
    std::cout << "result: " << passed << " / " << total << '\n';
    return passed == total ? 0 : 1;
}
