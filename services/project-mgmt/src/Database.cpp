#include "Database.h"

#include <cstring>
#include <spdlog/spdlog.h>
#include <stdexcept>

namespace huayan {

// ── Connection RAII guard ──────────────────────────────────────

Database::Connection::Connection(PGconn* conn, Database* pool)
    : conn_(conn), pool_(pool) {}

Database::Connection::~Connection() {
    if (conn_ && pool_) {
        pool_->releaseConnection(conn_);
    }
}

Database::Connection::Connection(Connection&& other) noexcept
    : conn_(other.conn_), pool_(other.pool_) {
    other.conn_ = nullptr;
    other.pool_ = nullptr;
}

Database::Connection& Database::Connection::operator=(Connection&& other) noexcept {
    if (this != &other) {
        if (conn_ && pool_) {
            pool_->releaseConnection(conn_);
        }
        conn_ = other.conn_;
        pool_ = other.pool_;
        other.conn_ = nullptr;
        other.pool_ = nullptr;
    }
    return *this;
}

// ── Database ───────────────────────────────────────────────────

Database::Database(const std::string& conninfo, size_t poolSize)
    : conninfo_(conninfo), poolSize_(poolSize) {
    connections_.reserve(poolSize_);
    inUse_.reserve(poolSize_);

    for (size_t i = 0; i < poolSize_; ++i) {
        PGconn* conn = createConnection();
        connections_.push_back(conn);
        inUse_.push_back(false);
    }

    auto log = spdlog::get("project-mgmt");
    if (log) log->info("Connection pool initialized with {} connections.", poolSize_);
}

Database::~Database() {
    for (auto* conn : connections_) {
        if (conn) {
            PQfinish(conn);
        }
    }
}

PGconn* Database::createConnection() {
    PGconn* conn = PQconnectdb(conninfo_.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        std::string err = PQerrorMessage(conn);
        PQfinish(conn);
        throw std::runtime_error("Database connection failed: " + err);
    }
    return conn;
}

Database::Connection Database::acquire() {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this]() {
        for (size_t i = 0; i < poolSize_; ++i) {
            if (!inUse_[i]) return true;
        }
        return false;
    });

    for (size_t i = 0; i < poolSize_; ++i) {
        if (!inUse_[i]) {
            inUse_[i] = true;

            // Check if connection is still alive
            if (PQstatus(connections_[i]) != CONNECTION_OK) {
                PQfinish(connections_[i]);
                connections_[i] = createConnection();
            }

            return Connection(connections_[i], this);
        }
    }

    // Should never reach here
    throw std::runtime_error("Connection pool exhausted despite wait");
}

void Database::releaseConnection(PGconn* conn) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (size_t i = 0; i < poolSize_; ++i) {
        if (connections_[i] == conn) {
            inUse_[i] = false;
            cv_.notify_one();
            return;
        }
    }
}

bool Database::execute(const std::string& sql) {
    auto conn = acquire();
    PGresult* res = PQexec(conn.get(), sql.c_str());
    ExecStatusType status = PQresultStatus(res);
    bool ok = (status == PGRES_COMMAND_OK);
    if (!ok) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("execute failed: {} (SQL: {}...)", PQerrorMessage(conn.get()), sql.substr(0, 80));
    }
    PQclear(res);
    return ok;
}

bool Database::migrate(const std::string& sql) {
    auto conn = acquire();

    // Check if migration already applied (projects table exists)
    PGresult* checkRes = PQexec(conn.get(),
        "SELECT EXISTS (SELECT FROM information_schema.tables "
        "WHERE table_name = 'projects')");
    bool needsMigration = true;
    if (PQresultStatus(checkRes) == PGRES_TUPLES_OK) {
        if (PQntuples(checkRes) > 0) {
            needsMigration = (strcmp(PQgetvalue(checkRes, 0, 0), "t") != 0);
        }
    }
    PQclear(checkRes);

    if (!needsMigration) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->info("Migration already applied, skipping.");
        return true;
    }

    {
        auto log = spdlog::get("project-mgmt");
        if (log) log->info("Running schema migration...");
    }

    // Split SQL by semicolons and execute each statement
    PGresult* res = PQexec(conn.get(), sql.c_str());
    ExecStatusType status = PQresultStatus(res);
    if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
        auto log = spdlog::get("project-mgmt");
        if (log) log->error("Migration failed: {}", PQerrorMessage(conn.get()));
        PQclear(res);
        return false;
    }
    PQclear(res);

    {
        auto log = spdlog::get("project-mgmt");
        if (log) log->info("Migration completed successfully.");
    }
    return true;
}

bool Database::ping() {
    auto conn = acquire();
    PGresult* res = PQexec(conn.get(), "SELECT 1");
    bool ok = (PQresultStatus(res) == PGRES_TUPLES_OK);
    PQclear(res);
    return ok;
}

} // namespace huayan
