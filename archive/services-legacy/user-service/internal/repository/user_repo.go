package repository

import (
	"context"
	"fmt"
	"time"

	"github.com/jackc/pgx/v5/pgxpool"

	"github.com/skawu/huayan/services/user-service/internal/models"
)

// UserRepository handles PostgreSQL queries for users and roles.
type UserRepository struct {
	pool *pgxpool.Pool
}

// NewUserRepository creates a new UserRepository.
func NewUserRepository(pool *pgxpool.Pool) *UserRepository {
	return &UserRepository{pool: pool}
}

// RunMigrations executes the initial schema if tables do not exist.
func (r *UserRepository) RunMigrations(ctx context.Context) error {
	migration := `
	CREATE TABLE IF NOT EXISTS roles (
		id          SERIAL PRIMARY KEY,
		name        VARCHAR(50)  NOT NULL UNIQUE,
		description TEXT         NOT NULL DEFAULT '',
		created_at  TIMESTAMPTZ  NOT NULL DEFAULT NOW()
	);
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
	CREATE TABLE IF NOT EXISTS user_roles (
		user_id     INT          NOT NULL REFERENCES users(id) ON DELETE CASCADE,
		role_id     INT          NOT NULL REFERENCES roles(id) ON DELETE CASCADE,
		assigned_at TIMESTAMPTZ  NOT NULL DEFAULT NOW(),
		PRIMARY KEY (user_id, role_id)
	);
	CREATE INDEX IF NOT EXISTS idx_users_username ON users(username);
	CREATE INDEX IF NOT EXISTS idx_users_email    ON users(email);
	CREATE INDEX IF NOT EXISTS idx_user_roles_user_id ON user_roles(user_id);
	CREATE INDEX IF NOT EXISTS idx_user_roles_role_id ON user_roles(role_id);
	`
	if _, err := r.pool.Exec(ctx, migration); err != nil {
		return fmt.Errorf("run migrations: %w", err)
	}

	// Seed default roles if they don't exist.
	for _, role := range []struct{ name, desc string }{
		{"admin", "System administrator — full access to all resources"},
		{"operator", "Plant operator — project write and alarm acknowledge"},
		{"viewer", "Read-only user — project and dashboard read"},
	} {
		if _, err := r.pool.Exec(ctx,
			`INSERT INTO roles (name, description) VALUES ($1, $2) ON CONFLICT (name) DO NOTHING`,
			role.name, role.desc,
		); err != nil {
			return fmt.Errorf("seed role %s: %w", role.name, err)
		}
	}
	return nil
}

// CreateUser inserts a new user and returns it with the generated ID.
func (r *UserRepository) CreateUser(ctx context.Context, u *models.User) error {
	err := r.pool.QueryRow(ctx,
		`INSERT INTO users (username, email, password_hash, display_name)
		 VALUES ($1, $2, $3, $4)
		 RETURNING id, created_at, updated_at`,
		u.Username, u.Email, u.PasswordHash, u.DisplayName,
	).Scan(&u.ID, &u.CreatedAt, &u.UpdatedAt)
	if err != nil {
		return fmt.Errorf("create user: %w", err)
	}
	return nil
}

// GetByUsername looks up a user by username (including password hash).
func (r *UserRepository) GetByUsername(ctx context.Context, username string) (*models.User, error) {
	u := &models.User{}
	err := r.pool.QueryRow(ctx,
		`SELECT id, username, email, password_hash, display_name, is_active, created_at, updated_at
		 FROM users WHERE username = $1`,
		username,
	).Scan(&u.ID, &u.Username, &u.Email, &u.PasswordHash, &u.DisplayName, &u.IsActive, &u.CreatedAt, &u.UpdatedAt)
	if err != nil {
		return nil, fmt.Errorf("get user by username: %w", err)
	}
	return u, nil
}

// GetByEmail looks up a user by email.
func (r *UserRepository) GetByEmail(ctx context.Context, email string) (*models.User, error) {
	u := &models.User{}
	err := r.pool.QueryRow(ctx,
		`SELECT id, username, email, password_hash, display_name, is_active, created_at, updated_at
		 FROM users WHERE email = $1`,
		email,
	).Scan(&u.ID, &u.Username, &u.Email, &u.PasswordHash, &u.DisplayName, &u.IsActive, &u.CreatedAt, &u.UpdatedAt)
	if err != nil {
		return nil, fmt.Errorf("get user by email: %w", err)
	}
	return u, nil
}

// GetByID looks up a user by primary key.
func (r *UserRepository) GetByID(ctx context.Context, id int) (*models.User, error) {
	u := &models.User{}
	err := r.pool.QueryRow(ctx,
		`SELECT id, username, email, password_hash, display_name, is_active, created_at, updated_at
		 FROM users WHERE id = $1`,
		id,
	).Scan(&u.ID, &u.Username, &u.Email, &u.PasswordHash, &u.DisplayName, &u.IsActive, &u.CreatedAt, &u.UpdatedAt)
	if err != nil {
		return nil, fmt.Errorf("get user by id: %w", err)
	}
	return u, nil
}

// ListUsers returns all users with pagination.
func (r *UserRepository) ListUsers(ctx context.Context, limit, offset int) ([]*models.User, error) {
	rows, err := r.pool.Query(ctx,
		`SELECT id, username, email, password_hash, display_name, is_active, created_at, updated_at
		 FROM users ORDER BY id LIMIT $1 OFFSET $2`,
		limit, offset,
	)
	if err != nil {
		return nil, fmt.Errorf("list users: %w", err)
	}
	defer rows.Close()

	var users []*models.User
	for rows.Next() {
		u := &models.User{}
		if err := rows.Scan(&u.ID, &u.Username, &u.Email, &u.PasswordHash, &u.DisplayName, &u.IsActive, &u.CreatedAt, &u.UpdatedAt); err != nil {
			return nil, fmt.Errorf("scan user: %w", err)
		}
		users = append(users, u)
	}
	return users, nil
}

// UpdateUser updates a user's display_name and/or email.
func (r *UserRepository) UpdateUser(ctx context.Context, id int, displayName, email *string) error {
	now := time.Now()
	if displayName != nil {
		if _, err := r.pool.Exec(ctx,
			`UPDATE users SET display_name = $1, updated_at = $2 WHERE id = $3`,
			*displayName, now, id,
		); err != nil {
			return fmt.Errorf("update user display_name: %w", err)
		}
	}
	if email != nil {
		if _, err := r.pool.Exec(ctx,
			`UPDATE users SET email = $1, updated_at = $2 WHERE id = $3`,
			*email, now, id,
		); err != nil {
			return fmt.Errorf("update user email: %w", err)
		}
	}
	return nil
}

// DeactivateUser sets is_active to false.
func (r *UserRepository) DeactivateUser(ctx context.Context, id int) error {
	if _, err := r.pool.Exec(ctx,
		`UPDATE users SET is_active = FALSE, updated_at = NOW() WHERE id = $1`, id,
	); err != nil {
		return fmt.Errorf("deactivate user: %w", err)
	}
	return nil
}

// ── Role Helpers ───────────────────────────────────────────────

// GetUserRoles returns all roles assigned to a user.
func (r *UserRepository) GetUserRoles(ctx context.Context, userID int) ([]models.Role, error) {
	rows, err := r.pool.Query(ctx,
		`SELECT r.id, r.name, r.description, r.created_at
		 FROM roles r
		 JOIN user_roles ur ON ur.role_id = r.id
		 WHERE ur.user_id = $1
		 ORDER BY r.id`,
		userID,
	)
	if err != nil {
		return nil, fmt.Errorf("get user roles: %w", err)
	}
	defer rows.Close()

	var roles []models.Role
	for rows.Next() {
		var role models.Role
		if err := rows.Scan(&role.ID, &role.Name, &role.Description, &role.CreatedAt); err != nil {
			return nil, fmt.Errorf("scan role: %w", err)
		}
		roles = append(roles, role)
	}
	return roles, nil
}

// AssignRoles assigns role names to a user, creating role records if needed.
func (r *UserRepository) AssignRoles(ctx context.Context, userID int, roleNames []string) error {
	for _, name := range roleNames {
		// ensure role exists
		var roleID int
		err := r.pool.QueryRow(ctx,
			`INSERT INTO roles (name, description) VALUES ($1, '') ON CONFLICT (name) DO UPDATE SET name=EXCLUDED.name RETURNING id`,
			name,
		).Scan(&roleID)
		if err != nil {
			return fmt.Errorf("ensure role %s: %w", name, err)
		}
		if _, err := r.pool.Exec(ctx,
			`INSERT INTO user_roles (user_id, role_id) VALUES ($1, $2) ON CONFLICT DO NOTHING`,
			userID, roleID,
		); err != nil {
			return fmt.Errorf("assign role %s: %w", name, err)
		}
	}
	return nil
}

// SetRoles replaces all role assignments for a user.
func (r *UserRepository) SetRoles(ctx context.Context, userID int, roleNames []string) error {
	if _, err := r.pool.Exec(ctx, `DELETE FROM user_roles WHERE user_id = $1`, userID); err != nil {
		return fmt.Errorf("clear roles: %w", err)
	}
	return r.AssignRoles(ctx, userID, roleNames)
}
