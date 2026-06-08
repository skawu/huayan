// Huayan SDK v1.0.0 — Write / control example
// Compile: g++ -std=c++20 -I../cpp write_control.cpp -o write_control
// Usage:   ./write_control [project-service-url]
//
// Demonstrates creating, updating, and deleting projects.

#include "../cpp/huayan.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    huayan::sdk::Config config;
    if (argc > 1) config.projectUrl = argv[1];

    huayan::sdk::Client client(config);

    try {
        // 1. Check if project service is reachable
        if (!client.projects().health()) {
            std::cerr << "Project service not reachable at " << config.projectUrl << "\n";
            return 1;
        }
        std::cout << "Project service: OK\n";

        // 2. Create a new project
        auto project = client.projects().create("Demo Project", "Created via huayan-sdk example");
        std::cout << "\nCreated project:\n"
                  << "  ID:          " << project.id << "\n"
                  << "  Name:        " << project.name << "\n"
                  << "  Description: " << project.description << "\n"
                  << "  Created:     " << project.createdAt << "\n";

        // 3. Update the project
        auto updated = client.projects().create(project.name, project.description + " (updated)");
        std::cout << "\nUpdated project " << updated.id << "\n";

        // 4. List all projects
        auto all = client.projects().list();
        std::cout << "\nAll projects (" << all.size() << "):\n";
        for (auto& p : all)
            std::cout << "  [" << p.id << "] " << p.name << "\n";

        // 5. Get specific project
        auto fetched = client.projects().get(project.id);
        if (fetched)
            std::cout << "\nFetched: [" << fetched->id << "] " << fetched->name << "\n";
        else
            std::cout << "\nProject " << project.id << " not found\n";

        // 6. Create MES order (if MES service is running)
        try {
            auto order = client.mes().createOrder("SDK-ORDER-001", "PART-A", 100);
            std::cout << "\nMES order created: " << order.orderId << " status=" << order.status << "\n";

            auto orders = client.mes().listOrders();
            std::cout << "MES orders: " << orders.size() << "\n";
        } catch (const huayan::sdk::Error& e) {
            std::cout << "\nMES service unavailable (HTTP " << e.httpStatus << "): " << e.what() << "\n";
        }

        // 7. AI prediction example
        try {
            auto result = client.ai().predict({5.1, 3.5, 1.4, 0.2}, "iris_classifier");
            std::cout << "\nAI prediction: class=" << result.prediction
                      << " model=" << result.model << "\n";
        } catch (const huayan::sdk::Error& e) {
            std::cout << "\nAI service unavailable (HTTP " << e.httpStatus << "): " << e.what() << "\n";
        }

    } catch (const huayan::sdk::Error& e) {
        std::cerr << "Error (HTTP " << e.httpStatus << "): " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
