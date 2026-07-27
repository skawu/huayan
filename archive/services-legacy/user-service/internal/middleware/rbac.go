package middleware

import (
	"net/http"

	"github.com/gin-gonic/gin"

	"github.com/skawu/huayan/services/user-service/internal/models"
)

// RequirePermission returns a Gin middleware that checks if the authenticated
// user's roles include the specified permission.
func RequirePermission(permission models.PermissionKey) gin.HandlerFunc {
	return func(c *gin.Context) {
		claims := GetClaims(c)
		if claims == nil {
			c.AbortWithStatusJSON(http.StatusUnauthorized, gin.H{"error": "not authenticated"})
			return
		}

		if !models.HasPermission(claims.Roles, permission) {
			c.AbortWithStatusJSON(http.StatusForbidden, gin.H{
				"error":      "insufficient permissions",
				"required":   string(permission),
				"your_roles": claims.Roles,
			})
			return
		}

		c.Next()
	}
}
