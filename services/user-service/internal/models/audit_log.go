package models

import "time"

// AuditLog represents a single audit log entry recording a user operation.
type AuditLog struct {
	ID           int       `json:"id"`
	UserID       int       `json:"user_id"`
	Action       string    `json:"action"`
	ResourceType string    `json:"resource_type,omitempty"`
	ResourceID   string    `json:"resource_id,omitempty"`
	Detail       string    `json:"detail,omitempty"`
	IPAddress    string    `json:"ip_address,omitempty"`
	CreatedAt    time.Time `json:"created_at"`
}

// AuditLogResponse is the public response representation for audit logs.
type AuditLogResponse struct {
	ID           int       `json:"id"`
	UserID       int       `json:"user_id"`
	Username     string    `json:"username,omitempty"`
	Action       string    `json:"action"`
	ResourceType string    `json:"resource_type,omitempty"`
	ResourceID   string    `json:"resource_id,omitempty"`
	Detail       string    `json:"detail,omitempty"`
	IPAddress    string    `json:"ip_address,omitempty"`
	CreatedAt    time.Time `json:"created_at"`
}

// AuditAction constants for common user operations.
const (
	AuditActionLogin        = "login"
	AuditActionRegister     = "register"
	AuditActionLogout       = "logout"
	AuditActionRefreshToken = "refresh_token"
	AuditActionProjectRead  = "project:read"
	AuditActionProjectWrite = "project:write"
	AuditActionAlarmAck     = "alarm:ack"
	AuditActionConfigChange = "config:change"
	AuditActionUserUpdate   = "user:update"
	AuditActionUserDelete   = "user:delete"
)
