#pragma once

#include <QString>
#include <memory>

namespace Huayan::Project {

class HyProjectDocument;
class HyRuntimeModelSnapshot;

class HyProjectModelEngine {
public:
    HyProjectModelEngine();
    ~HyProjectModelEngine();

    // Load .hy project file
    std::shared_ptr<HyProjectDocument> loadProject(const QString& path);

    // Validate project structure
    bool validateProject(const HyProjectDocument& doc);

    // Build runtime snapshot for Runtime
    std::shared_ptr<HyRuntimeModelSnapshot> buildRuntimeSnapshot(const HyProjectDocument& doc);

private:
    class Impl;
    std::unique_ptr<Impl> d;
};

} // namespace Huayan::Project
