package s3io

import (
	"bytes"
	"context"
	"fmt"
	"io"
	"log/slog"
	"strings"

	"github.com/aws/aws-sdk-go-v2/aws"
	awsconfig "github.com/aws/aws-sdk-go-v2/config"
	"github.com/aws/aws-sdk-go-v2/credentials"
	"github.com/aws/aws-sdk-go-v2/service/s3"

	"pv-service/internal/cache"
)

type Client struct {
	api *s3.Client
}

func New(ctx context.Context, endpoint, region, ak, sk string, pathStyle bool) (*Client, error) {
	cfg, err := awsconfig.LoadDefaultConfig(ctx,
		awsconfig.WithRegion(region),
		awsconfig.WithCredentialsProvider(credentials.NewStaticCredentialsProvider(ak, sk, "")),
	)
	if err != nil {
		return nil, err
	}
	api := s3.NewFromConfig(cfg, func(o *s3.Options) {
		o.BaseEndpoint = aws.String(endpoint)
		o.UsePathStyle = pathStyle
		o.RetryMode = aws.RetryModeAdaptive
		o.RetryMaxAttempts = 5
	})
	return &Client{api: api}, nil
}

func ParseURI(uri string) (bucket, key string, err error) {
	rest, ok := strings.CutPrefix(uri, "s3://")
	if !ok {
		return "", "", fmt.Errorf("not an s3 uri: %s", uri)
	}
	bucket, key, ok = strings.Cut(rest, "/")
	if !ok || bucket == "" || key == "" {
		return "", "", fmt.Errorf("bad s3 uri: %s", uri)
	}
	return bucket, key, nil
}

func (c *Client) Get(ctx context.Context, uri string) ([]byte, error) {
	b, k, err := ParseURI(uri)
	if err != nil {
		return nil, err
	}
	out, err := c.api.GetObject(ctx, &s3.GetObjectInput{Bucket: &b, Key: &k})
	if err != nil {
		return nil, fmt.Errorf("download %s: %w", uri, err)
	}
	defer out.Body.Close()
	return io.ReadAll(out.Body)
}

func (c *Client) Put(ctx context.Context, uri string, data []byte) error {
	b, k, err := ParseURI(uri)
	if err != nil {
		return err
	}
	_, err = c.api.PutObject(ctx, &s3.PutObjectInput{
		Bucket: &b, Key: &k, Body: bytes.NewReader(data),
	})
	if err != nil {
		return fmt.Errorf("upload %s: %w", uri, err)
	}
	return nil
}

func (c *Client) Head(ctx context.Context, uri string) (string, error) {
	b, k, err := ParseURI(uri)
	if err != nil {
		return "", err
	}
	out, err := c.api.HeadObject(ctx, &s3.HeadObjectInput{Bucket: &b, Key: &k})
	if err != nil {
		return "", fmt.Errorf("head %s: %w", uri, err)
	}
	return aws.ToString(out.ETag), nil
}

func (c *Client) CachedGet(ctx context.Context, ca *cache.Client, uri string) ([]byte, error) {
	if ca == nil || !ca.Enabled() {
		return c.Get(ctx, uri)
	}
	etag := ca.Etag(ctx, uri)
	if etag == "" {
		e, err := c.Head(ctx, uri)
		if err != nil {
			return nil, err
		}
		etag = e
		ca.SetEtag(ctx, uri, etag)
	}
	if data := ca.Data(ctx, uri, etag); data != nil {
		slog.DebugContext(ctx, "s3 cache hit", "uri", uri)
		return data, nil
	}
	data, err := c.Get(ctx, uri)
	if err != nil {
		return nil, err
	}
	ca.SetData(ctx, uri, etag, data)
	slog.DebugContext(ctx, "s3 cache miss, stored", "uri", uri)
	return data, nil
}