#include "HyMqttBridgeService.h"

#include <cstdlib>
#include <iostream>

int main()
{
    Huayan::Services::HyMqttBridgeService service;
    service.start();

    std::cout << service.config().serviceId << " started" << std::endl;
    std::cout << "brokerUrl=" << service.config().brokerUrl << std::endl;
    std::cout << "inputTopic=" << service.config().inputTopic << std::endl;

    service.stop();
    return EXIT_SUCCESS;
}
