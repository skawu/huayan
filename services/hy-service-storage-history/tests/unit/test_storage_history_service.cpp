#include "HistoryService.h"
#include <iostream>
#include <stdexcept>

bool contains(const std::string& text, const std::string& code) { return text.find(code) != std::string::npos; }

int main() {
    huayan::infrastructure::support::HistoryRepository repository;
    huayan::service::support::HistoryService service(repository);
    huayan::domain::support::HistoryPoint point;
    point.pointId = "point-1";
    service.registerPoint(point);
    bool ok = service.getPoint("point-1").has_value();
    bool rejected = false;
    try { (void)service.getPoint("../escape"); }
    catch (const std::exception& ex) { rejected = contains(ex.what(), "HISTORY_PARAM_ERROR"); }
    ok = ok && rejected;
    std::cout << "history service: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}
