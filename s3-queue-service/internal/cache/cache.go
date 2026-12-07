package cache

import (
	"context"
	"crypto/sha1"
	"encoding/hex"
	"time"

	"github.com/redis/go-redis/v9"
)

type Config struct {
	Addr     string
	DB       int
	Enabled  bool
	EtagTTL  time.Duration
	DataTTL  time.Duration
	Timeout  time.Duration
}

type Client struct {
	rdb     *redis.Client
	enabled bool
	etagTTL time.Duration
	dataTTL time.Duration
}

func New(ctx context.Context, cfg Config) *Client {
	c := &Client{etagTTL: cfg.EtagTTL, dataTTL: cfg.DataTTL}
	if !cfg.Enabled || cfg.Addr == "" {
		return c
	}
	rdb := redis.NewClient(&redis.Options{
		Addr:         cfg.Addr,
		DB:           cfg.DB,
		DialTimeout:  cfg.Timeout,
		ReadTimeout:  cfg.Timeout,
		WriteTimeout: cfg.Timeout,
	})
	pingCtx, cancel := context.WithTimeout(ctx, cfg.Timeout)
	defer cancel()
	if err := rdb.Ping(pingCtx).Err(); err != nil {
		return c // Redis недоступен — работаем без кеша
	}
	c.rdb, c.enabled = rdb, true
	return c
}

func (c *Client) Enabled() bool { return c.enabled }

func (c *Client) Close() error {
	if c.rdb == nil {
		return nil
	}
	return c.rdb.Close()
}

func keyURI(uri string) string {
	h := sha1.Sum([]byte(uri))
	return hex.EncodeToString(h[:])
}

func (c *Client) Etag(ctx context.Context, uri string) string {
	if !c.enabled {
		return ""
	}
	v, err := c.rdb.Get(ctx, "pv:etag:"+keyURI(uri)).Result()
	if err != nil {
		return ""
	}
	return v
}

func (c *Client) SetEtag(ctx context.Context, uri, etag string) {
	if !c.enabled {
		return
	}
	_ = c.rdb.Set(ctx, "pv:etag:"+keyURI(uri), etag, c.etagTTL).Err()
}

func (c *Client) Data(ctx context.Context, uri, etag string) []byte {
	if !c.enabled {
		return nil
	}
	v, err := c.rdb.Get(ctx, "pv:data:"+keyURI(uri)+":"+etag).Result()
	if err != nil {
		return nil
	}
	return []byte(v)
}

func (c *Client) SetData(ctx context.Context, uri, etag string, data []byte) {
	if !c.enabled {
		return
	}
	_ = c.rdb.Set(ctx, "pv:data:"+keyURI(uri)+":"+etag, data, c.dataTTL).Err()
}