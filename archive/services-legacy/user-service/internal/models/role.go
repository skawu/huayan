package models

import "time"

// Role represents a named role in the RBAC system.
type Role struct {
	ID          int       `json:"id"`
	Name        string    `json:"name"`
	Description string    `json:"description"`
	CreatedAt   time.Time `json:"created_at"`
}

// PermissionKey enumerates all permission points in the system.
type PermissionKey string

const (
	PermissionProjectRead  PermissionKey = "project:read"
	PermissionProjectWrite PermissionKey = "project:write"
	PermissionSystemAdmin  PermissionKey = "system:admin"
	PermissionAlarmAck     PermissionKey = "alarm:ack"
	PermissionDashboardRead PermissionKey = "dashboard:read"
	PermissionUserManage   PermissionKey = "user:manage"
)

// AllPermissions returns every known permission key.
func AllPermissions() []PermissionKey {
	return []PermissionKey{
		PermissionProjectRead,
		PermissionProjectWrite,
		PermissionSystemAdmin,
		PermissionAlarmAck,
		PermissionDashboardRead,
		PermissionUserManage,
	}
}

// RolePermissions defines which permissions each role has.
var RolePermissions = map[string][]PermissionKey{
	"admin": {
		PermissionProjectRead,
		PermissionProjectWrite,
		PermissionSystemAdmin,
		PermissionAlarmAck,
		PermissionDashboardRead,
		PermissionUserManage,
	},
	"operator": {
		PermissionProjectRead,
		PermissionProjectWrite,
		PermissionAlarmAck,
		PermissionDashboardRead,
	},
	"viewer": {
		PermissionProjectRead,
		PermissionDashboardRead,
	},
}

// HasPermission checks if a set of roles grants a specific permission.
func HasPermission(roleNames []string, required PermissionKey) bool {
	for _, name := range roleNames {
		if perms, ok := RolePermissions[name]; ok {
			for _, p := range perms {
				if p == required {
					return true
				}
			}
		}
	}
	return false
}

// RolesHavePermission checks if a set of Role objects grants a permission.
func RolesHavePermission(roles []Role, required PermissionKey) bool {
	names := make([]string, len(roles))
	for i, r := range roles {
		names[i] = r.Name
	}
	return HasPermission(names, required)
}
