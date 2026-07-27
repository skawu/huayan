package main

import (
	"context"
	"fmt"
	"log"
	"net/http"
	"os"
	"os/signal"
	"syscall"
	"time"

	"github.com/gin-gonic/gin"
	"github.com/jackc/pgx/v5/pgxpool"

	"github.com/skawu/huayan/services/user-service/internal/config"
	"github.com/skawu/huayan/services/user-service/internal/handler"
	"github.com/skawu/huayan/services/user-service/internal/middleware"
	"github.com/skawu/huayan/services/user-service/internal/repository"
	"github.com/skawu/huayan/services/user-service/internal/service"
)

func main() {
	cfg := config.Load()
	ctx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
	defer cancel()

	// ── PostgreSQL Connection ───────────────────────────────────
	pool, err := pgxpool.New(ctx, cfg.DSN())
	if err != nil {
		log.Fatalf("failed to connect to database: %v", err)
	}
	defer pool.Close()

	// Verify connectivity
	if err := pool.Ping(ctx); err != nil {
		log.Fatalf("failed to ping database: %v", err)
	}
	log.Println("connected to PostgreSQL")

	// ── Repository ──────────────────────────────────────────────
	userRepo := repository.NewUserRepository(pool)

	// Run auto-migration
	if err := userRepo.RunMigrations(ctx); err != nil {
		log.Fatalf("failed to run migrations: %v", err)
	}
	log.Println("database migrations applied")

	// ── Audit Repository ────────────────────────────────────────
	auditRepo := repository.NewAuditRepository(pool)
	if err := auditRepo.RunAuditMigrations(ctx); err != nil {
		log.Fatalf("failed to run audit migrations: %v", err)
	}
	log.Println("audit migrations applied")

	if cfg.MigrationOnly {
		log.Println("migration only mode — exiting")
		return
	}

	// ── Services ────────────────────────────────────────────────
	authService := service.NewAuthService(userRepo, cfg.JWTSecret)

	// ── Middleware ───────────────────────────────────────────────
	authMiddleware := middleware.NewAuthMiddleware(authService)

	// ── Handlers ────────────────────────────────────────────────
	authHandler := handler.NewAuthHandler(authService, auditRepo)
	userHandler := handler.NewUserHandler(userRepo)
	auditHandler := handler.NewAuditHandler(auditRepo)

	// ── Router ──────────────────────────────────────────────────
	router := gin.Default()

	// Health check (no auth)
	router.GET("/health", func(c *gin.Context) {
		c.JSON(http.StatusOK, gin.H{"status": "ok", "service": "huayan-user-service"})
	})

	// ── Auth routes (no auth required) ──────────────────────────
	auth := router.Group("/api/v1/auth")
	{
		auth.POST("/register", authHandler.Register)
		auth.POST("/login", authHandler.Login)
		auth.POST("/refresh", authHandler.Refresh)
	}

	// ── Protected routes ────────────────────────────────────────
	protected := router.Group("/api/v1")
	protected.Use(authMiddleware.RequireAuth())
	{
		// Self-service
		protected.GET("/users/me", userHandler.GetMe)

		// Admin only
		admin := protected.Group("/users")
		admin.Use(middleware.RequirePermission("user:manage"))
		{
			admin.GET("", userHandler.ListUsers)
			admin.PATCH("/:id", userHandler.UpdateUser)
			admin.DELETE("/:id", userHandler.DeactivateUser)
		}

		// Admin audit logs
		adminAudit := protected.Group("/admin")
		adminAudit.Use(middleware.RequirePermission("system:admin"))
		{
			adminAudit.GET("/audit-logs", auditHandler.ListAuditLogs)
		}
	}

	// ── HTTP Server ─────────────────────────────────────────────
	srv := &http.Server{
		Addr:    fmt.Sprintf(":%d", cfg.ServerPort),
		Handler: router,
	}

	// Graceful shutdown
	go func() {
		log.Printf("huayan-user-service listening on :%d", cfg.ServerPort)
		if err := srv.ListenAndServe(); err != nil && err != http.ErrServerClosed {
			log.Fatalf("server error: %v", err)
		}
	}()

	quit := make(chan os.Signal, 1)
	signal.Notify(quit, syscall.SIGINT, syscall.SIGTERM)
	<-quit

	log.Println("shutting down server...")
	shutdownCtx, shutdownCancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer shutdownCancel()

	if err := srv.Shutdown(shutdownCtx); err != nil {
		log.Fatalf("server forced to shutdown: %v", err)
	}
	log.Println("server stopped")
}
