#ifndef HUAYAN_VERSION_SERVICE_H
#define HUAYAN_VERSION_SERVICE_H

#include <string>

#include "Database.h"

namespace huayan {

class VersionService {
public:
    explicit VersionService(Database& db);

    std::string listVersions(int projectId);
    std::string getVersion(int projectId, int version);

private:
    Database& db_;

    static std::string versionFromRow(PGresult* res, int row);
};

} // namespace huayan

#endif // HUAYAN_VERSION_SERVICE_H
