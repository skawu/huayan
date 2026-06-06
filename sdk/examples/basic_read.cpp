// Huayan SDK v1.0.0 — Basic read example
// Compile: g++ -std=c++20 -I../cpp basic_read.cpp -o basic_read
// Usage:   ./basic_read [service-url]
//
// This example reads historical data and current project list.

#include "../cpp/huayan.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    huayan::sdk::Config config;
    if (argc > 1) {
        config.projectUrl = argv[1];
        config.historyUrl  = argv[1];
    }

    huayan::sdk::Client client(config);

    try {
        // 1. Check health
        auto hs = client.health();
        std::cout << "Service health:\n";
        for (auto& [svc, ok] : hs)
            std::cout << "  " << svc << ": " << (ok ? "OK" : "UNREACHABLE") << "\n";

        // 2. List projects
        auto projects = client.projects().list();
        std::cout << "\nProjects (" << projects.size() << "):\n";
        for (auto& p : projects)
            std::cout << "  [" << p.id << "] " << p.name << " — " << p.description << "\n";

        // 3. Query history (example tag)
        auto hist = client.history().query("plant1/boiler1/temperature", "", "", 10);
        std::cout << "\nHistory for " << hist.tag << " (" << hist.count << " points):\n";
        for (auto& dp : hist.data)
            std::cout << "  " << dp.timestamp << "  value=" << dp.value << "  quality=" << dp.quality << "\n";

        // 4. Login (if user-service is running)
        if (hs["user-service"]) {
            try {
                auto token = client.login("admin", "changeme");
                std::cout << "\nLogged in as: " << token.username
                          << " (token expires in " << token.expiresIn << "s)\n";
                auto me = client.auth().getMe();
                std::cout << "User info: " << me.username << " <" << me.email << ">\n";
            } catch (const huayan::sdk::Error& e) {
                std::cout << "\nLogin failed (HTTP " << e.httpStatus << "): " << e.what() << "\n";
            }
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
