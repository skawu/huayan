#pragma once
/// Huayan — shared logging utility.
///
/// Provides a helper to create a spdlog logger with the Huayan standard
/// JSON structured logging format.
///
/// Requires: spdlog (header-only mode, linked via spdlog::spdlog_header_only)
/// Usage in main():
///   auto log = huayan::setup_logger("realtime", "huayan-realtime", "0.8.0.0");
///   log->info("Service started");
///
/// Usage in other translation units:
///   auto log = spdlog::get("realtime");
///   if (log) log->warn("Something happened");

#include <memory>
#include <string>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

namespace huayan {

/// Create a named spdlog stdout color logger with Huayan JSON format.
///
/// The pattern is:
///   {"timestamp":"ISO8601","level":"LEVEL","logger":"name","message":"...",
///    "service":"serviceLabel","version":"version"}
///
/// @param serviceName   Logger name (e.g. "realtime"). Used as spdlog logger name
///                      and as the "logger" field in JSON output.
/// @param serviceLabel  Value for the "service" JSON field (e.g. "huayan-realtime")
/// @param version       Value for the "version" JSON field
/// @return Shared pointer to the logger, or nullptr if a logger with
///         the same name already exists.
inline std::shared_ptr<spdlog::logger> setup_logger(
    const std::string& serviceName,
    const std::string& serviceLabel,
    const std::string& version)
{
    // Check if logger already exists (spdlog prevents duplicate creation).
    auto existing = spdlog::get(serviceName);
    if (existing) {
        return existing;
    }

    auto logger = spdlog::stdout_color_mt(serviceName);
    if (!logger) {
        return nullptr;
    }

    // Build pattern: JSON structured logging.
    // %^ and %$ are color range markers for the level field.
    std::string pattern =
        "{\"timestamp\":\"%Y-%m-%dT%H:%M:%S.%eZ\","
        "\"level\":\"%^%l%$\","
        "\"logger\":\"%n\","
        "\"message\":\"%v\","
        "\"service\":\"" + serviceLabel + "\","
        "\"version\":\"" + version + "\"}";

    logger->set_pattern(pattern);
    logger->set_level(spdlog::level::trace);

    return logger;
}

} // namespace huayan
