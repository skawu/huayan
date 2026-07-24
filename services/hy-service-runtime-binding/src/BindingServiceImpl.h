#pragma once

#include "BindingRepository.h"
#include <memory>

namespace huayan::infrastructure::runtime {

class BindingServiceImpl {
public:
    explicit BindingServiceImpl(std::shared_ptr<BindingRepository> repo) : m_repo(std::move(repo)) {}

    domain::runtime::RuntimeBinding registerFromModel(
        std::string_view instanceId, std::string_view name,
        std::string_view inputExpr, std::string_view outputType);
    domain::runtime::BindingOutput resolve(
        std::string_view bindingId, const std::map<std::string, std::string>& stateValues);

private:
    std::shared_ptr<BindingRepository> m_repo;
};

}  // namespace huayan::infrastructure::runtime
