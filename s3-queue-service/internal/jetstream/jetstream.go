package jetstream

import (
	"context"
	"encoding/json"
	"log/slog"
	"time"

	"github.com/nats-io/nats.go"
	"github.com/nats-io/nats.go/jetstream"

	"pv-service/internal/config"
	"pv-service/internal/contract"
	"pv-service/internal/pipeline"
)

type Consumer struct {
	js   jetstream.JetStream
	cfg  config.Config
	pipe *pipeline.Pipeline
}

func New(nc *nats.Conn, cfg config.Config, pipe *pipeline.Pipeline) (*Consumer, error) {
	js, err := jetstream.New(nc)
	if err != nil {
		return nil, err
	}
	return &Consumer{js: js, cfg: cfg, pipe: pipe}, nil
}

func (c *Consumer) Run(ctx context.Context) error {
	cons, err := c.js.CreateOrUpdateConsumer(ctx, c.cfg.Stream, jetstream.ConsumerConfig{
		Durable:       "pv-worker",
		AckPolicy:     jetstream.AckExplicitPolicy,
		FilterSubject: c.cfg.Prefix + ".pv.tasks",
		AckWait:       10 * time.Minute,
	})
	if err != nil {
		return err
	}
	it, err := cons.Messages()
	if err != nil {
		return err
	}
	defer it.Stop()

	for {
		msg, err := it.Next()
		if err != nil {
			if ctx.Err() != nil {
				return nil
			}
			return err
		}
		c.handle(ctx, msg)
	}
}

func (c *Consumer) handle(ctx context.Context, msg jetstream.Msg) {
	var t contract.Task
	if err := json.Unmarshal(msg.Data(), &t); err != nil {
		slog.Error("bad task", "err", err)
		_ = msg.Ack()
		return
	}

	ev := contract.Event{TaskID: t.TaskID, Status: "success"}
	if err := c.pipe.Process(ctx, t); err != nil {
		slog.Error("pv failed", "task", t.TaskID, "err", err)
		ev.Status, ev.Error = "error", err.Error()
	}

	data, _ := json.Marshal(ev)
	if _, err := c.js.Publish(ctx, c.cfg.Prefix+".pv.events", data); err != nil {
		slog.Error("publish event failed, nak", "err", err)
		_ = msg.NakWithDelay(5 * time.Second)
		return
	}
	_ = msg.Ack()
}