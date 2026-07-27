package repository

import (
	"context"
	"fmt"
	"time"

	"github.com/jackc/pgx/v5/pgxpool"

	"github.com/skawu/huayan/services/user-service/internal/models"
)

// AuditRepository handles PostgreSQL queries for audit logs.
type AuditRepository struct {
	pool *pgxpool.Pool
}

// NewAuditRepository creates a new AuditRepository.
func NewAuditRepository(pool *pgxpool.Pool) *AuditRepository {
	return &AuditRepository{pool: pool}
}

// RunAuditMigrations creates the audit_logs table if it does not exist.
func (r *AuditRepository) RunAuditMigrations(ctx context.Context) error {
	migration := `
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
	`
	if _, err := r.pool.Exec(ctx, migration); err != nil {
		return fmt.Errorf("run audit migrations: %w", err)
	}
	return nil
}

// InsertAuditLog records a new audit log entry.
func (r *AuditRepository) InsertAuditLog(
	ctx context.Context,
	userID int,
	action, resourceType, resourceID, detail, ipAddress string,
) (*models.AuditLog, error) {
	log := &models.AuditLog{}
	err := r.pool.QueryRow(ctx,
		`INSERT INTO audit_logs (user_id, action, resource_type, resource_id, detail, ip_address)
		 VALUES ($1, $2, $3, $4, $5, $6)
		 RETURNING id, user_id, action, resource_type, resource_id, detail, ip_address, created_at`,
		userID, action, resourceType, resourceID, detail, ipAddress,
	).Scan(&log.ID, &log.UserID, &log.Action, &log.ResourceType, &log.ResourceID,
		&log.Detail, &log.IPAddress, &log.CreatedAt)
	if err != nil {
		return nil, fmt.Errorf("insert audit log: %w", err)
	}
	return log, nil
}

// QueryAuditLogs returns paginated audit logs with optional date range filtering.
// If from/to are zero values, no time boundary is applied.
func (r *AuditRepository) QueryAuditLogs(
	ctx context.Context,
	from, to time.Time,
	limit, offset int,
) ([]models.AuditLogResponse, int, error) {
	// Count query
	var total int
	countQuery := `SELECT COUNT(*) FROM audit_logs`
	countArgs := make([]interface{}, 0)

	if !from.IsZero() || !to.IsZero() {
		countQuery += ` WHERE`
		and := ""
		if !from.IsZero() {
			and = " AND"
			countQuery += fmt.Sprintf(" created_at >= $%d", len(countArgs)+1)
			countArgs = append(countArgs, from)
		}
		if !to.IsZero() {
			countQuery += fmt.Sprintf("%s created_at <= $%d", and, len(countArgs)+1)
			countArgs = append(countArgs, to)
		}
	}

	if err := r.pool.QueryRow(ctx, countQuery, countArgs...).Scan(&total); err != nil {
		return nil, 0, fmt.Errorf("count audit logs: %w", err)
	}

	// Data query with JOIN to get username
	query := `
		SELECT a.id, a.user_id, COALESCE(u.username, ''), a.action,
			   a.resource_type, a.resource_id, a.detail, a.ip_address, a.created_at
		FROM audit_logs a
		LEFT JOIN users u ON u.id = a.user_id`
	args := make([]interface{}, 0)

	if !from.IsZero() || !to.IsZero() {
		query += ` WHERE`
		and := ""
		if !from.IsZero() {
			and = " AND"
			query += fmt.Sprintf(" a.created_at >= $%d", len(args)+1)
			args = append(args, from)
		}
		if !to.IsZero() {
			query += fmt.Sprintf("%s a.created_at <= $%d", and, len(args)+1)
			args = append(args, to)
		}
	}

	query += ` ORDER BY a.created_at DESC`
	query += fmt.Sprintf(" LIMIT $%d OFFSET $%d", len(args)+1, len(args)+2)
	args = append(args, limit, offset)

	rows, err := r.pool.Query(ctx, query, args...)
	if err != nil {
		return nil, 0, fmt.Errorf("query audit logs: %w", err)
	}
	defer rows.Close()

	var logs []models.AuditLogResponse
	for rows.Next() {
		var l models.AuditLogResponse
		if err := rows.Scan(&l.ID, &l.UserID, &l.Username, &l.Action,
			&l.ResourceType, &l.ResourceID, &l.Detail, &l.IPAddress, &l.CreatedAt); err != nil {
			return nil, 0, fmt.Errorf("scan audit log: %w", err)
		}
		logs = append(logs, l)
	}

	return logs, total, nil
}
