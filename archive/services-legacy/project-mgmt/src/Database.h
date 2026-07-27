#ifndef HUAYAN_DATABASE_H
#define HUAYAN_DATABASE_H

#include <libpq-fe.h>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace huayan {

class Database {
public:
    Database(const std::string& conninfo, size_t poolSize = 5);
    ~Database();

    // RAII connection guard — automatically returns to pool
    class Connection {
    public:
        Connection() : conn_(nullptr), pool_(nullptr) {}
        Connection(PGconn* conn, Database* pool);
        ~Connection();
        Connection(Connection&& other) noexcept;
        Connection& operator=(Connection&& other) noexcept;

        // No copy
        Connection(const Connection&) = delete;
        Connection& operator=(const Connection&) = delete;

        PGconn* get() const { return conn_; }
        explicit operator bool() const { return conn_ != nullptr; }

    private:
        PGconn* conn_;
        Database* pool_;
    };

    // Acquire a connection from the pool (blocks if all are in use)
    Connection acquire();

    // Run migration SQL
    bool migrate(const std::string& sql);

    // Run a single SQL statement with no results
    bool execute(const std::string& sql);

    // Check if database is reachable
    bool ping();

private:
    std::string conninfo_;
    size_t poolSize_;
    std::vector<PGconn*> connections_;
    std::vector<bool> inUse_;
    std::mutex mutex_;
    std::condition_variable cv_;

    PGconn* createConnection();
    void releaseConnection(PGconn* conn);
};

} // namespace huayan

#endif // HUAYAN_DATABASE_H
