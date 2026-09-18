#pragma once

#include <huayan/domain/tag/Tag.h>

namespace huayan::gateway::tag {

class ITagUpdateSink {
public:
    virtual ~ITagUpdateSink() = default;

    virtual bool submitTagUpdate(const domain::tag::TagSnapshot& snapshot) = 0;
};

class RuntimeTagUpdateSink final : public ITagUpdateSink {
public:
    explicit RuntimeTagUpdateSink(domain::tag::TagSnapshot& target)
        : m_target(target)
    {
    }

    bool submitTagUpdate(const domain::tag::TagSnapshot& snapshot) override
    {
        if (!domain::tag::isValueCompatible(snapshot.definition.dataType, snapshot.value)) {
            return false;
        }
        m_target = snapshot;
        return true;
    }

private:
    domain::tag::TagSnapshot& m_target;
};

}  // namespace huayan::gateway::tag
