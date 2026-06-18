#include <huayan/application/Module.h>
#include <huayan/domain/Module.h>

#include <iostream>

int main()
{
    std::cout << huayan::application::moduleName << " -> "
              << huayan::domain::moduleName << '\n';
    return 0;
}
