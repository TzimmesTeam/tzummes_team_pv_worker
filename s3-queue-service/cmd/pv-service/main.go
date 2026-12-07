package main

import (
	"context"
	"log/slog"
	"os"
	"os/signal"
	"syscall"

	"github.com/nats-io/nats.go"

	"pv-service/internal/cache"
	"pv-service/internal/config"
	"pv-service/internal/jetstream"
	"pv-service/internal/pipeline"
	"pv-service/internal/s3io"
	"pv-service/internal/worker"
)

func main() {
	cfg := config.Load()
	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer stop()

	s3, err := s3io.New(ctx, cfg.S3Endpoint, cfg.S3Region, cfg.S3AccessKey, cfg.S3SecretKey, cfg.S3PathStyle)
	if err != nil {
		slog.Error("s3 init", "err", err)
		os.Exit(1)
	}
	ca := cache.New(ctx, cache.Config{
		Addr: cfg.RedisAddr, DB: cfg.RedisDB, Enabled: cfg.RedisEnabled,
		EtagTTL: cfg.CacheEtagTTL, DataTTL: cfg.CacheDataTTL, Timeout: cfg.CacheTimeout,
	})
	defer ca.Close()

	nc, err := nats.Connect(cfg.NatsURL, nats.MaxReconnects(-1))
	if err != nil {
		slog.Error("nats connect", "err", err)
		os.Exit(1)
	}
	defer nc.Drain()

	pipe := pipeline.New(cfg, s3, ca, worker.New(cfg.WorkerBin))
	cons, err := jetstream.New(nc, cfg, pipe)
	if err != nil {
		slog.Error("jetstream init", "err", err)
		os.Exit(1)
	}
	slog.Info("pv-service started",
		"stream", cfg.Stream,
		"req_subject", cfg.ReqSubject,
		"res_subject", cfg.ResSubject,
		"cache_enabled", ca.Enabled())
	if err := cons.Run(ctx); err != nil && ctx.Err() == nil {
		slog.Error("consumer stopped", "err", err)
		os.Exit(1)
	}
}