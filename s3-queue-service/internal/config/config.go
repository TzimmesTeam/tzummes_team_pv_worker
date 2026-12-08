package config

import (
	"os"
	"strconv"
	"time"
)

type Config struct {
	// NATS / JetStream
	NatsURL            string
	Stream             string
	StreamSubjects     string
	ReqSubject         string
	ResSubject         string
	Consumer           string
	AckWait            time.Duration
	MaxDeliver         int
	HeartbeatInterval  time.Duration
	MaxConcurrentTasks int

	// S3
	S3Endpoint   string
	S3Region     string
	S3AccessKey  string
	S3SecretKey  string
	S3PathStyle  bool
	OutputBucket string
	OutputPrefix string

	// Redis cache
	RedisAddr    string
	RedisDB      int
	RedisEnabled bool
	CacheEtagTTL time.Duration
	CacheDataTTL time.Duration
	CacheTimeout time.Duration

	// C++ core
	WorkerBin string
}

func env(k, def string) string {
	if v := os.Getenv(k); v != "" {
		return v
	}
	return def
}

func envBool(k string, def bool) bool {
	v := os.Getenv(k)
	if v == "" {
		return def
	}
	b, err := strconv.ParseBool(v)
	if err != nil {
		return def
	}
	return b
}

func envInt(k string, def int) int {
	v := os.Getenv(k)
	if v == "" {
		return def
	}
	n, err := strconv.Atoi(v)
	if err != nil || n < 0 {
		return def
	}
	return n
}

func envPositiveInt(k string, def int) int {
	v := os.Getenv(k)
	if v == "" {
		return def
	}
	n, err := strconv.Atoi(v)
	if err != nil || n <= 0 {
		return def
	}
	return n
}

func envDur(k string, def time.Duration) time.Duration {
	v := os.Getenv(k)
	if v == "" {
		return def
	}
	d, err := time.ParseDuration(v)
	if err != nil || d <= 0 {
		return def
	}
	return d
}

func Load() Config {
	return Config{
		NatsURL:            env("NATS_URL", "nats://nats:4222"),
		Stream:             env("NATS_STREAM", "CONTROL_PLANE"),
		StreamSubjects:     env("NATS_STREAM_SUBJECTS", "calc.>"),
		ReqSubject:         env("NATS_REQ_SUBJECT", "calc.pv.tasks"),
		ResSubject:         env("NATS_RES_SUBJECT", "calc.pv.events"),
		Consumer:           env("NATS_CONSUMER", "pv-worker"),
		AckWait:            envDur("NATS_ACK_WAIT", 5*time.Minute),
		MaxDeliver:         envInt("NATS_MAX_DELIVER", 5),
		HeartbeatInterval:  envDur("NATS_HEARTBEAT_INTERVAL", 60*time.Second),
		MaxConcurrentTasks: envPositiveInt("PV_MAX_CONCURRENT_TASKS", 2),

		S3Endpoint:   env("S3_ENDPOINT", "http://s3:8333"),
		S3Region:     env("S3_REGION", "us-east-1"),
		S3AccessKey:  env("S3_ACCESS_KEY_ID", env("S3_ACCESS_KEY", "zimmes-local")),
		S3SecretKey:  env("S3_SECRET_ACCESS_KEY", env("S3_SECRET_KEY", "zimmes-local-s3-secret")),
		S3PathStyle:  envBool("S3_PATH_STYLE", true),
		OutputBucket: env("S3_CURATED_BUCKET", "irrbb-curated-local"),
		OutputPrefix: env("PV_OUTPUT_PREFIX", "pv_projection"),

		RedisAddr:    env("REDIS_ADDR", ""),
		RedisDB:      envInt("REDIS_DB", 0),
		RedisEnabled: envBool("REDIS_ENABLED", true),
		CacheEtagTTL: envDur("CACHE_ETAG_TTL", 60*time.Second),
		CacheDataTTL: envDur("CACHE_DATA_TTL", 24*time.Hour),
		CacheTimeout: envDur("CACHE_TIMEOUT", 200*time.Millisecond),

		WorkerBin: env("PV_WORKER_BIN", "/app/pv_worker"),
	}
}
