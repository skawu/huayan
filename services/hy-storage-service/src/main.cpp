#include <huayan/storage/InMemoryStorage.h>
#include <huayan/storage/Module.h>
#include <huayan/storage/StorageItem.h>

#include <iostream>

int main()
{
    huayan::storage::InMemoryStorage storage;

    auto item = huayan::storage::StorageItem{};
    item.key.value = "project.demo/state/runtime";
    item.kind = "runtime-session";
    item.data = "running";

    storage.write(item);

    std::cout << huayan::storage::moduleName << " items=" << storage.size() << '\n';
    return 0;
}
