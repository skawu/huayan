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
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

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
    // ── Setup structured logging ─────────────────────────────────
    auto logger = spdlog::stdout_color_mt("project-mgmt");
    if (logger) {
        logger->set_pattern(
            "{\"timestamp\":\"%Y-%m-%dT%H:%M:%S.%eZ\","
            "\"level\":\"%^%l%$\","
            "\"logger\":\"%n\","
            "\"message\":\"%v\","
            "\"service\":\"huayan-project-mgmt\","
            "\"version\":\"0.8.0.0\"}");
        logger->set_level(spdlog::level::trace);
    }

    auto log = spdlog::get("project-mgmt");
    if (log) log->info("=== Huayan Project Management Service (V0.4.2.0) ===");

    // ── Configuration from environment ──────────────────────────
    std::string pgHost     = getEnv("PGHOST",     "localhost");
    std::string pgPort     = getEnv("PGPORT",     "5432");
    std::string pgUser     = getEnv("PGUSER",     "huayan");
    std::string pgPassword = getEnv("PGPASSWORD", "");
    std::string pgDbName   = getEnv("PGDATABASE", "huayan_projects");
    std::string pgSslMode  = getEnv("PGSSLMODE",  "require");
    int httpPort = std::atoi(getEnv("HTTP_PORT", "8081").c_str());

    if (pgPassword.empty()) {
        std::cerr << "WARNING: PGPASSWORD is not set. "
                  << "Database authentication will fail without a password." << std::endl;
    }

    // Build libpq connection string
    std::string conninfo = "host=" + pgHost
                         + " port=" + pgPort
                         + " user=" + pgUser
                         + " password=" + pgPassword
                         + " dbname=" + pgDbName
                         + " sslmode=" + pgSslMode;

    if (log) log->info("Connecting to PostgreSQL at {}:{}/{}", pgHost, pgPort, pgDbName);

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

        if (log) log->info("Loading migration from: {}", fs::absolute(sqlPath).string());

        std::string migrationSql = loadSqlFile(sqlPath.string());
        if (!db.migrate(migrationSql)) {
            if (log) log->error("Schema migration failed!");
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
            auto log = spdlog::get("project-mgmt");
            try {
                std::rethrow_exception(ep);
            } catch (const std::exception& e) {
                if (log) log->error("Unhandled exception: {}", e.what());
            }
            res.status = 500;
            res.set_content(R"({"error":"Internal server error"})",
                           "application/json");
        });

        // Register routes
        router.setupRoutes(server);

        // ── Start server ──────────────────────────────────────
        if (log) log->info("Starting HTTP server on port {}...", httpPort);

        if (!server.listen("0.0.0.0", httpPort)) {
            if (log) log->error("Failed to start HTTP server on port {}", httpPort);
            return 1;
        }

    } catch (const std::exception& e) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("Fatal error: {}", e.what());
        else spdlog::error("[Main] Fatal error: {}", e.what());
        return 1;
    }

    spdlog::drop("project-mgmt");
    return 0;
}
