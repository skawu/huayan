#include <huayan/domain/support/SupportModels.h>
#include <iostream>

int main() {
    huayan::domain::support::HistoryPoint point;
    point.pointId = "point-1";
    point.name = "temperature";
    const bool ok = point.pointId == "point-1" && point.name == "temperature";
    std::cout << "history domain: " << (ok ? "ok" : "failed") << '\n';
    return ok ? 0 : 1;
}
