#pragma once

// One-shot operator entry for #1437. Returns a process exit code after invoking
// the existing independent package/environment/activation authority.
// No networking, Qt dependency, model compiler, mock fallback, or new store.
namespace huayan::service::runtimeengine {
int runRuntimePackageOperator(int argc, char** argv);
} // namespace huayan::service::runtimeengine
