// Huayan Project Management Service (V0.4.2.0)
// Standalone C++20 microservice — REST API with PostgreSQL persistence.
// No Qt dependency. Uses cpp-httplib for HTTP and libpq for PostgreSQL.

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <httplib.h>

#include "ApiRouter.h"
#include "Database.h"
#include "ProjectService.h"
#include "VersionService.h"

namespace fs = std::filesystem;

// Load SQL from file
static std::string loadSqlFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open SQL file: " + path);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Get environment variable with default
static std::string getEnv(const char* key, const std::string& defaultVal) {
    const char* val = std::getenv(key);
    return val ? std::string(val) : defaultVal;
}

int main() {
    std::cout << "=== Huayan Project Management Service (V0.4.2.0) ==="
              << std::endl;

    // ── Configuration from environment ──────────────────────────
    std::string pgHost     = getEnv("PGHOST",     "localhost");
    std::string pgPort     = getEnv("PGPORT",     "5432");
    std::string pgUser     = getEnv("PGUSER",     "huayan");
    std::string pgPassword = getEnv("PGPASSWORD", "huayan123");
    std::string pgDbName   = getEnv("PGDATABASE", "huayan_projects");
    int httpPort = std::atoi(getEnv("HTTP_PORT", "8081").c_str());

    // Build libpq connection string
    std::string conninfo = "host=" + pgHost
                         + " port=" + pgPort
                         + " user=" + pgUser
                         + " password=" + pgPassword
                         + " dbname=" + pgDbName;

    std::cout << "[Main] Connecting to PostgreSQL at "
              << pgHost << ":" << pgPort << "/" << pgDbName << std::endl;

    try {
        // ── Initialize database connection pool ─────────────────
        huayan::Database db(conninfo, 5);

        // ── Run schema migration ───────────────────────────────
        fs::path sqlPath = fs::path(__FILE__).parent_path()
                           / ".." / "sql" / "001_init.sql";
        if (!fs::exists(sqlPath)) {
            // Try from CWD (for different build directories)
            sqlPath = fs::current_path() / "sql" / "001_init.sql";
        }

        std::cout << "[Main] Loading migration from: "
                  << fs::absolute(sqlPath) << std::endl;

        std::string migrationSql = loadSqlFile(sqlPath.string());
        if (!db.migrate(migrationSql)) {
            std::cerr << "[Main] Schema migration failed!" << std::endl;
            return 1;
        }

        // ── Initialize services ────────────────────────────────
        huayan::ProjectService projectService(db);
        huayan::VersionService versionService(db);
        huayan::ApiRouter router(db, projectService, versionService);

        // ── Setup HTTP server ──────────────────────────────────
        httplib::Server server;

        // Error handler
        server.set_error_handler([](const httplib::Request&,
                                    httplib::Response& res) {
            if (res.status == 404) {
                res.set_content(R"({"error":"Not found"})", "application/json");
            }
        });

        // Exception handler
        server.set_exception_handler([](const httplib::Request&,
                                        httplib::Response& res,
                                        std::exception_ptr ep) {
            try {
                std::rethrow_exception(ep);
            } catch (const std::exception& e) {
                std::cerr << "[Server] Unhandled exception: " << e.what()
                          << std::endl;
            }
            res.status = 500;
            res.set_content(R"({"error":"Internal server error"})",
                           "application/json");
        });

        // Register routes
        router.setupRoutes(server);

        // ── Start server ──────────────────────────────────────
        std::cout << "[Main] Starting HTTP server on port "
                  << httpPort << "..." << std::endl;

        if (!server.listen("0.0.0.0", httpPort)) {
            std::cerr << "[Main] Failed to start HTTP server on port "
                      << httpPort << std::endl;
            return 1;
        }

    } catch (const std::exception& e) {
        std::cerr << "[Main] Fatal error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
