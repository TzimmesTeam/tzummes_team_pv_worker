package pipeline

import (
	"context"
	"fmt"
	"time"

	"pv-service/internal/cache"
	"pv-service/internal/config"
	"pv-service/internal/contract"
	"pv-service/internal/parquetio"
	"pv-service/internal/s3io"
	"pv-service/internal/worker"
)

type Pipeline struct {
	cfg   config.Config
	s3    *s3io.Client
	cache *cache.Client
	run   *worker.Runner
}

func New(cfg config.Config, s3 *s3io.Client, ca *cache.Client, run *worker.Runner) *Pipeline {
	return &Pipeline{cfg: cfg, s3: s3, cache: ca, run: run}
}

func (p *Pipeline) OutputURI(t contract.Task) string {
	return fmt.Sprintf("s3://%s/%s/run_id=%s/batch_id=%s/result.parquet",
		p.cfg.OutputBucket, p.cfg.OutputPrefix, t.RunID, t.BatchID)
}

type flowKey struct {
	deal int64
	date string
	typ  string
}

func (p *Pipeline) Process(ctx context.Context, t contract.Task) error {
	if t.Stage != "pv" {
		return fmt.Errorf("unexpected stage %q", t.Stage)
	}
	if len(t.InputLinks) == 0 || t.CurvesURI == "" {
		return fmt.Errorf("pv task requires input_links and curves_uri")
	}
	report, err := time.Parse("2006-01-02", t.ReportDttm)
	if err != nil {
		return fmt.Errorf("bad report_dttm: %w", err)
	}

	curveData, err := p.s3.CachedGet(ctx, p.cache, t.CurvesURI)
	if err != nil {
		return err
	}
	curveRows, err := parquetio.Read[parquetio.CurveRow](curveData)
	if err != nil {
		return fmt.Errorf("decode curves: %w", err)
	}
	curves := make([]worker.CurvePoint, 0, len(curveRows))
	for _, c := range curveRows {
		curves = append(curves, worker.CurvePoint{
			Bucket:   c.BucketID,
			Tenor:    c.TenorYears,
			Scenario: c.ScenarioCode,
			DF:       c.DF / 100.0,
		})
	}

	var cfs []worker.CFItem
	origAmount := map[flowKey]float64{}
	origBalance := map[flowKey]float64{}
	seen := map[int64]bool{}
	for _, link := range t.InputLinks {
		data, err := p.s3.CachedGet(ctx, p.cache, link.URI)
		if err != nil {
			return err
		}
		rows, err := parquetio.Read[parquetio.CFRow](data)
		if err != nil {
			return fmt.Errorf("decode cf %s: %w", link.URI, err)
		}
		for _, r := range rows {
			d, err := time.Parse("2006-01-02", r.Date)
			if err != nil {
				return fmt.Errorf("bad cf date %q: %w", r.Date, err)
			}
			days := int64(d.Sub(report) / (24 * time.Hour))
			cfs = append(cfs, worker.CFItem{DealID: r.DealID, Date: r.Date, Type: r.Type, Amount: r.Amount, Balance: r.BalanceAfter, Days: days})
			k := flowKey{r.DealID, r.Date, r.Type}
			origAmount[k] = r.Amount
			origBalance[k] = r.BalanceAfter
			seen[r.DealID] = true
		}
	}

	if t.DealIDsLink != "" {
		data, err := p.s3.CachedGet(ctx, p.cache, t.DealIDsLink)
		if err != nil {
			return err
		}
		ids, err := parquetio.Read[parquetio.DealIDRow](data)
		if err != nil {
			return fmt.Errorf("decode ids: %w", err)
		}
		for _, id := range ids {
			if !seen[id.DealID] {
				return fmt.Errorf("incomplete batch: deal %d missing in cashflow inputs", id.DealID)
			}
		}
	}

	items, err := p.run.Run(ctx, curves, cfs)
	if err != nil {
		return err
	}

	rows := make([]parquetio.PVRow, 0, len(items))
	for _, it := range items {
		k := flowKey{it.DealID, it.Date, it.Type}
		rows = append(rows, parquetio.PVRow{
			RunID: t.RunID, BatchID: t.BatchID, TaskID: t.TaskID,
			DealID: it.DealID, Date: it.Date, Type: it.Type,
			Amount: origAmount[k], PV: it.Amount, BalanceAfter: origBalance[k],
			Days: it.Days, ScenarioCode: it.Scenario,
		})
	}

	blob, err := parquetio.Write(rows)
	if err != nil {
		return err
	}
	return p.s3.Put(ctx, p.OutputURI(t), blob)
}