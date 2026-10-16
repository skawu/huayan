#include "EnvironmentBindingStore.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace huayan::infrastructure::runtime;
using huayan::infrastructure::storage::PhysicalCommitFault;
using huayan::infrastructure::storage::setPhysicalCommitFaultMask;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if (c) ++passed; else { ++failed; std::cerr << "FAIL: " << m << '\n'; } } while (0)

namespace {

struct FaultReset {
    unsigned previous{0};
    explicit FaultReset(unsigned mask)
        : previous(setPhysicalCommitFaultMask(mask)) {}
    ~FaultReset() { setPhysicalCommitFaultMask(previous); }
};

EnvironmentBindingSet bindingSet(std::uint64_t revision, std::string endpoint)
{
    EnvironmentBindingSet set;
    set.bindingSetId = "local-trial";
    set.revision = revision;
    set.runtimeProfileId = "local-runtime";
    set.updatedAt = "2026-09-30T09:00:00+08:00";
    EnvironmentBinding binding;
    binding.requirementKey = "pump-source";
    binding.kind = "mqtt";
    binding.enabled = true;
    binding.nonSecretValues.emplace("endpoint", std::move(endpoint));
    set.bindings.push_back(std::move(binding));
    return set;
}

} // namespace

int main()
{
    const auto root = std::filesystem::current_path() / "_poc1437_env_store";
    std::filesystem::remove_all(root);
    EnvironmentBindingStore store(root);
    EnvironmentBindingResolver resolver;
    const std::vector<RuntimeEnvironmentRequirement> requirements{
        {"pump-source", "mqtt", "huayan.mqtt/1"}};

    const auto missing = store.current("local-runtime");
    CHECK(missing.status == EnvironmentBindingStoreStatus::NotFound,
          "new Local Runtime profile has no binding set");

    const auto invalidProfile = store.current("../escape");
    CHECK(invalidProfile.status == EnvironmentBindingStoreStatus::Invalid,
          "unsafe profile identity is rejected before filesystem access");

    const auto create = store.commit(bindingSet(1, "tcp://localhost:1883"), 0);
    CHECK(create.status == EnvironmentBindingStoreStatus::Committed,
          "revision 1 create-only commit succeeds");
    CHECK(create.revision == 1, "committed revision 1 is returned");

    const auto current1 = store.current("local-runtime");
    CHECK(current1.status == EnvironmentBindingStoreStatus::Current
              && current1.revision == 1,
          "current() observes revision 1");

    const auto resolved1 = resolver.resolveFile(
        requirements, current1.path, "local-runtime");
    CHECK(resolved1.resolved, "resolver consumes store output without another format");
    const std::string digest1 = resolved1.bindingSet
        ? resolved1.bindingSet->nonSecretDigest : std::string{};

    const auto duplicateCreate = store.commit(
        bindingSet(1, "tcp://localhost:1883"), 0);
    CHECK(duplicateCreate.status == EnvironmentBindingStoreStatus::RevisionConflict,
          "second create-only writer cannot overwrite existing set");

    const auto staleWriter = store.commit(
        bindingSet(2, "tcp://localhost:1884"), 0);
    CHECK(staleWriter.status == EnvironmentBindingStoreStatus::Invalid,
          "revision must be expectedRevision + 1");

    const auto update2 = store.commit(
        bindingSet(2, "tcp://localhost:1884"), 1);
    CHECK(update2.status == EnvironmentBindingStoreStatus::Committed,
          "revision 2 commits against exact revision 1");
    const auto current2 = store.current("local-runtime");
    CHECK(current2.status == EnvironmentBindingStoreStatus::Current
              && current2.revision == 2,
          "current() observes revision 2");
    const auto resolved2 = resolver.resolveFile(
        requirements, current2.path, "local-runtime");
    CHECK(resolved2.resolved, "updated stored binding remains resolver-valid");
    CHECK(resolved2.bindingSet
              && resolved2.bindingSet->nonSecretDigest != digest1,
          "site endpoint/revision update changes non-secret binding digest");

    const auto staleExpected = store.commit(
        bindingSet(2, "tcp://localhost:1885"), 1);
    CHECK(staleExpected.status == EnvironmentBindingStoreStatus::RevisionConflict,
          "writer with stale expected revision is rejected");

    {
        FaultReset fault(static_cast<unsigned>(PhysicalCommitFault::Replace));
        const auto failedUpdate = store.commit(
            bindingSet(3, "tcp://localhost:1885"), 2);
        CHECK(failedUpdate.status == EnvironmentBindingStoreStatus::Invalid,
              "known pre-commit replace failure is not reported committed");
    }
    const auto afterPrecommitFailure = store.current("local-runtime");
    CHECK(afterPrecommitFailure.status == EnvironmentBindingStoreStatus::Current
              && afterPrecommitFailure.revision == 2,
          "known pre-commit failure preserves last-good revision 2");

    const auto ambiguousRoot = std::filesystem::current_path()
        / "_poc1437_env_store_ambiguous";
    std::filesystem::remove_all(ambiguousRoot);
    EnvironmentBindingStore ambiguousStore(ambiguousRoot);
    CHECK(ambiguousStore.commit(bindingSet(1, "tcp://localhost:1883"), 0).status
              == EnvironmentBindingStoreStatus::Committed,
          "ambiguity fixture revision 1 commits");
    {
        FaultReset fault(static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        const auto ambiguous = ambiguousStore.commit(
            bindingSet(2, "tcp://localhost:1884"), 1);
        CHECK(ambiguous.status == EnvironmentBindingStoreStatus::RecoveryRequired,
              "post-commit confirmation ambiguity requires readback/recovery");
    }
    const auto readback = ambiguousStore.current("local-runtime");
    CHECK(readback.status == EnvironmentBindingStoreStatus::Current,
          "readback can establish the durable revision after ambiguity");
    CHECK(readback.revision == 2,
          "fault seam crossed commit point so readback observes revision 2");

    // current() is the revision precheck for commits and must obey the same
    // bounded profile input envelope as EnvironmentBindingResolver.
    const auto oversizedPath = store.pathForProfile("local-runtime");
    const auto validRevision2 = bindingSet(2, "tcp://localhost:1884");
    {
        std::ofstream out(oversizedPath, std::ios::binary | std::ios::trunc);
        out << std::string(1024 * 1024 + 1, 'x');
    }
    CHECK(store.current("local-runtime").status
              == EnvironmentBindingStoreStatus::RecoveryRequired,
          "oversized persisted profile cannot be treated as current");
    CHECK(store.commit(bindingSet(3, "tcp://localhost:1885"), 2).status
              == EnvironmentBindingStoreStatus::RecoveryRequired,
          "oversized persisted profile blocks revision mutation");
    CHECK(std::filesystem::file_size(oversizedPath) == 1024 * 1024 + 1,
          "rejected oversized profile is not overwritten by commit");
    std::filesystem::remove(oversizedPath);
    CHECK(store.commit(validRevision2, 0).status
              == EnvironmentBindingStoreStatus::Invalid,
          "recreating at revision 2 without predecessor remains invalid");

    // On filesystems supporting symlinks (Windows may require Developer
    // Mode), a dangling profile link must be recovery-required, not NotFound.
    const auto linkedProfile = store.pathForProfile("linked-profile");
    std::error_code linkError;
    std::filesystem::create_symlink(root / "nonexistent-profile.json",
                                    linkedProfile, linkError);
    if (!linkError) {
        CHECK(store.current("linked-profile").status
                  == EnvironmentBindingStoreStatus::RecoveryRequired,
              "dangling profile link never masquerades as missing config");
        auto linked = bindingSet(1, "tcp://localhost:1883");
        linked.runtimeProfileId = "linked-profile";
        CHECK(store.commit(linked, 0).status
                  == EnvironmentBindingStoreStatus::RecoveryRequired,
              "dangling profile link blocks create-only commit");
        CHECK(std::filesystem::is_symlink(linkedProfile),
              "refused profile mutation leaves unsafe link untouched");
    }

    std::filesystem::remove_all(root);
    std::filesystem::remove_all(ambiguousRoot);
    std::cout << "EnvironmentBindingStore: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
