-- Huayan User Service: Initial Schema
-- V0.6.0.0 — Users, Roles, and RBAC

BEGIN;

-- ── Roles ──────────────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS roles (
    id          SERIAL PRIMARY KEY,
    name        VARCHAR(50)  NOT NULL UNIQUE,
    description TEXT         NOT NULL DEFAULT '',
    created_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW()
);

-- ── Users ──────────────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS users (
    id              SERIAL       PRIMARY KEY,
    username        VARCHAR(100) NOT NULL UNIQUE,
    email           VARCHAR(255) NOT NULL UNIQUE,
    password_hash   TEXT         NOT NULL,
    display_name    VARCHAR(200) NOT NULL DEFAULT '',
    is_active       BOOLEAN      NOT NULL DEFAULT TRUE,
    created_at      TIMESTAMPTZ  NOT NULL DEFAULT NOW(),
    updated_at      TIMESTAMPTZ  NOT NULL DEFAULT NOW()
);

-- ── User-Role Mapping ──────────────────────────────────────────
CREATE TABLE IF NOT EXISTS user_roles (
    user_id     INT          NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    role_id     INT          NOT NULL REFERENCES roles(id) ON DELETE CASCADE,
    assigned_at TIMESTAMPTZ  NOT NULL DEFAULT NOW(),
    PRIMARY KEY (user_id, role_id)
);

-- ── Indexes ────────────────────────────────────────────────────
CREATE INDEX IF NOT EXISTS idx_users_username ON users(username);
CREATE INDEX IF NOT EXISTS idx_users_email    ON users(email);
CREATE INDEX IF NOT EXISTS idx_user_roles_user_id ON user_roles(user_id);
CREATE INDEX IF NOT EXISTS idx_user_roles_role_id ON user_roles(role_id);

-- ── Seed Default Roles ─────────────────────────────────────────
INSERT INTO roles (name, description) VALUES
    ('admin',    'System administrator — full access to all resources')
ON CONFLICT (name) DO NOTHING;

INSERT INTO roles (name, description) VALUES
    ('operator', 'Plant operator — project write and alarm acknowledge')
ON CONFLICT (name) DO NOTHING;

INSERT INTO roles (name, description) VALUES
    ('viewer',   'Read-only user — project and dashboard read')
ON CONFLICT (name) DO NOTHING;

COMMIT;
