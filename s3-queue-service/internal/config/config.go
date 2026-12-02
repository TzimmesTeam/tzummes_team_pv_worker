package config

import "os"

type Config struct {
	NatsURL      string
	Stream       string
	Prefix       string
	S3Endpoint   string
	S3Region     string
	S3AccessKey  string
	S3SecretKey  string
	OutputBucket string
	OutputPrefix string
	WorkerBin    string
}

func env(k, def string) string {
	if v := os.Getenv(k); v != "" {
		return v
	}
	return def
}

func Load() Config {
	return Config{
		NatsURL:      env("NATS_URL", "nats://nats:4222"),
		Stream:       env("NATS_STREAM", "CONTROL_PLANE"),
		Prefix:       env("NATS_PREFIX", "calc"),
		S3Endpoint:   env("S3_ENDPOINT", "http://s3:8333"),
		S3Region:     env("S3_REGION", "us-east-1"),
		S3AccessKey:  env("S3_ACCESS_KEY", "minioadmin"),
		S3SecretKey:  env("S3_SECRET_KEY", "minioadmin"),
		OutputBucket: env("S3_CURATED_BUCKET", "irrbb-curated-local"),
		OutputPrefix: env("PV_OUTPUT_PREFIX", "pv_projection"),
		WorkerBin:    env("PV_WORKER_BIN", "/app/pv_worker"),
	}
}