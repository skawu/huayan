#ifndef HUAYAN_PROJECT_SERVICE_H
#define HUAYAN_PROJECT_SERVICE_H

#include <string>

#include "Database.h"

namespace huayan {

class ProjectService {
public:
    explicit ProjectService(Database& db);

    // CRUD operations — returns JSON string
    std::string createProject(const std::string& name,
                              const std::string& description);
    std::string listProjects();
    std::string getProject(int id);
    std::string updateProject(int id,
                              const std::string& name,
                              const std::string& description);
    bool deleteProject(int id);

private:
    Database& db_;

    // Build a project JSON object from a PGresult row
    static std::string projectFromRow(PGresult* res, int row);
};

} // namespace huayan

#endif // HUAYAN_PROJECT_SERVICE_H
