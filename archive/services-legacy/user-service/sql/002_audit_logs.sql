-- Huayan User Service: Audit Logs Schema
-- V0.6.1.0 — Audit logging for user operations

BEGIN;

CREATE TABLE IF NOT EXISTS audit_logs (
    id            SERIAL        PRIMARY KEY,
    user_id       INTEGER       NOT NULL REFERENCES users(id),
    action        VARCHAR(100)  NOT NULL,
    resource_type VARCHAR(50)   DEFAULT '',
    resource_id   VARCHAR(100)  DEFAULT '',
    detail        TEXT          DEFAULT '',
    ip_address    VARCHAR(45)   DEFAULT '',
    created_at    TIMESTAMPTZ   NOT NULL DEFAULT NOW()
);

CREATE INDEX IF NOT EXISTS idx_audit_logs_created_at ON audit_logs(created_at);
CREATE INDEX IF NOT EXISTS idx_audit_logs_user_id    ON audit_logs(user_id);

COMMIT;
