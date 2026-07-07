#include "IdentityService.h"
#include <iostream>
#include <stdexcept>

namespace {
int total = 0;
int passed = 0;
void check(bool condition, const char* name) {
    ++total;
    if (condition) { ++passed; std::cout << "  ok " << name << '\n'; }
    else { std::cout << "  failed " << name << '\n'; }
}
bool contains(const std::string& text, const std::string& code) { return text.find(code) != std::string::npos; }
}

int main() {
    huayan::infrastructure::support::IdentityRepository repository;
    huayan::service::support::IdentityService service(repository);
    huayan::domain::support::IdentitySubject subject;
    subject.subjectId = "subject-1";
    subject.subjectType = "user";
    service.registerSubject(subject);
    check(service.getSubject("subject-1").has_value(), "subject saved");
    bool caught = false;
    try { (void)service.getSubject("../escape"); }
    catch (const std::exception& ex) { caught = contains(ex.what(), "IDENTITY_PARAM_ERROR"); }
    check(caught, "path escape rejected");
    std::cout << "result: " << passed << " / " << total << '\n';
    return passed == total ? 0 : 1;
}
