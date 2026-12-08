package jetstream

import (
	"context"
	"encoding/json"
	"fmt"
	"log/slog"
	"strings"
	"sync"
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

func (c *Consumer) ensureStream(ctx context.Context) error {
	subjects := strings.Split(c.cfg.StreamSubjects, ",")
	for i := range subjects {
		subjects[i] = strings.TrimSpace(subjects[i])
	}
	_, err := c.js.CreateOrUpdateStream(ctx, jetstream.StreamConfig{
		Name:       c.cfg.Stream,
		Subjects:   subjects,
		Storage:    jetstream.FileStorage,
		Retention:  jetstream.WorkQueuePolicy,
		Duplicates: 10 * time.Minute,
	})
	if err != nil {
		return fmt.Errorf("ensure stream %q: %w "+
			"(retention/subjects must match control-plane; if an old stream with Limits retention exists, "+
			"delete it once: nats stream rm %s -f)", c.cfg.Stream, err, c.cfg.Stream)
	}
	return nil
}

func maxConcurrentTasks(n int) int {
	if n <= 0 {
		return 1
	}
	return n
}

func (c *Consumer) Run(ctx context.Context) error {
	if err := c.ensureStream(ctx); err != nil {
		return err
	}
	cons, err := c.js.CreateOrUpdateConsumer(ctx, c.cfg.Stream, jetstream.ConsumerConfig{
		Durable:       c.cfg.Consumer,
		AckPolicy:     jetstream.AckExplicitPolicy,
		FilterSubject: c.cfg.ReqSubject,
		AckWait:       c.cfg.AckWait,
		MaxDeliver:    c.cfg.MaxDeliver,
		MaxAckPending: maxConcurrentTasks(c.cfg.MaxConcurrentTasks),
	})
	if err != nil {
		return err
	}
	it, err := cons.Messages()
	if err != nil {
		return err
	}
	var handlers sync.WaitGroup
	consumerCtx, cancel := context.WithCancel(ctx)
	defer cancel()
	stopIterator := make(chan struct{})
	var stopOnce sync.Once
	stop := func() { stopOnce.Do(func() { close(stopIterator); it.Stop() }) }
	go func() {
		select {
		case <-consumerCtx.Done():
			stop()
		case <-stopIterator:
		}
	}()
	defer func() {
		cancel()
		stop()
		handlers.Wait()
	}()

	limit := maxConcurrentTasks(c.cfg.MaxConcurrentTasks)
	semaphore := make(chan struct{}, limit)
	for {
		if consumerCtx.Err() != nil {
			return nil
		}
		select {
		case semaphore <- struct{}{}:
		case <-consumerCtx.Done():
			return nil
		}

		msg, err := it.Next()
		if err != nil {
			<-semaphore
			if consumerCtx.Err() != nil {
				return nil
			}
			return err
		}
		if consumerCtx.Err() != nil {
			<-semaphore
			_ = msg.Nak()
			return nil
		}

		handlers.Add(1)
		go func(msg jetstream.Msg) {
			defer handlers.Done()
			defer func() { <-semaphore }()
			c.handle(consumerCtx, msg)
		}(msg)
	}
}

func (c *Consumer) handle(ctx context.Context, msg jetstream.Msg) {
	log := slog.With("subject", msg.Subject())

	var t contract.Task
	if err := json.Unmarshal(msg.Data(), &t); err != nil {
		log.Error("bad task json, ack poison", "err", err)
		_ = msg.Ack()
		return
	}
	log = log.With("task_id", t.TaskID, "run_id", t.RunID, "batch_id", t.BatchID, "attempt", t.Attempt)

	if t.TaskID == "" {
		log.Error("task without task_id, cannot correlate event; ack")
		_ = msg.Ack()
		return
	}

	stopHB := c.startHeartbeat(ctx, msg)
	start := time.Now()
	err := c.pipe.Process(ctx, t)
	stopHB()

	ev := contract.Event{TaskID: t.TaskID, Status: "success"}
	if err != nil {
		log.Error("pv failed", "err", err, "dur", time.Since(start))
		ev.Status, ev.Error = "error", err.Error()
	} else {
		log.Info("pv done", "dur", time.Since(start))
	}

	if ctx.Err() != nil {
		_ = msg.Nak()
		return
	}

	data, err := json.Marshal(ev)
	if err != nil {
		log.Error("marshal event", "err", err)
		_ = msg.NakWithDelay(5 * time.Second)
		return
	}
	if _, err := c.js.Publish(ctx, c.cfg.ResSubject, data,
		jetstream.WithMsgID(t.TaskID+"-"+ev.Status)); err != nil {
		log.Error("publish event failed, nak", "err", err)
		_ = msg.NakWithDelay(5 * time.Second)
		return
	}
	_ = msg.Ack()
}

func (c *Consumer) startHeartbeat(ctx context.Context, msg jetstream.Msg) func() {
	interval := c.cfg.HeartbeatInterval
	if interval <= 0 || interval >= c.cfg.AckWait/3 {
		interval = c.cfg.AckWait / 3
	}
	done := make(chan struct{})
	go func() {
		t := time.NewTicker(interval)
		defer t.Stop()
		for {
			select {
			case <-done:
				return
			case <-ctx.Done():
				return
			case <-t.C:
				_ = msg.InProgress()
			}
		}
	}()
	return func() { close(done) }
}
