package worker

import (
	"bufio"
	"bytes"
	"context"
	"fmt"
	"os/exec"
	"strconv"
	"strings"
)

type CurvePoint struct {
	Bucket   int32
	Tenor    float32
	Scenario string
	DF       float64
}

type CFItem struct {
	DealID  int64
	Date    string
	Type    string
	Amount  float64
	Balance float64
	Days    int64
}

type PVItem struct {
	DealID   int64
	Date     string
	Type     string
	Amount   float64
	Balance  float64
	Days     int64
	Scenario string
}

type Runner struct{ bin string }

func New(bin string) *Runner { return &Runner{bin: bin} }

func (r *Runner) Run(ctx context.Context, curves []CurvePoint, cfs []CFItem) ([]PVItem, error) {
	var in bytes.Buffer
	fmt.Fprintf(&in, "%d\n", len(curves))
	for _, c := range curves {
		fmt.Fprintf(&in, "%d;%.4f;%s;%.10f\n", c.Bucket, c.Tenor, c.Scenario, c.DF)
	}
	fmt.Fprintf(&in, "%d\n", len(cfs))
	for _, f := range cfs {
		fmt.Fprintf(&in, "%d;%s;%s;%.8f;%.8f;%d\n", f.DealID, f.Date, f.Type, f.Amount, f.Balance, f.Days)
	}

	cmd := exec.CommandContext(ctx, r.bin)
	cmd.Stdin = &in
	var stdout, stderr bytes.Buffer
	cmd.Stdout, cmd.Stderr = &stdout, &stderr
	if err := cmd.Run(); err != nil {
		return nil, fmt.Errorf("pv_worker: %w (stderr: %s)", err, stderr.String())
	}
	return parseOutput(&stdout)
}

func parseOutput(buf *bytes.Buffer) ([]PVItem, error) {
	sc := bufio.NewScanner(buf)
	sc.Buffer(make([]byte, 1024*1024), 1024*1024*1024)

	if !sc.Scan() {
		return nil, fmt.Errorf("pv_worker: empty output")
	}
	head := strings.Split(sc.Text(), ";")
	if len(head) != 2 {
		return nil, fmt.Errorf("pv_worker: bad header %q", sc.Text())
	}
	total, err := strconv.Atoi(head[1])
	if err != nil {
		return nil, fmt.Errorf("pv_worker: bad header count: %w", err)
	}

	out := make([]PVItem, 0, total)
	for sc.Scan() {
		line := sc.Text()
		if line == "" {
			continue
		}
		f := strings.Split(line, ";")
		if len(f) != 7 {
			return nil, fmt.Errorf("pv_worker: bad row %q", line)
		}

		deal, err := strconv.ParseInt(f[0], 10, 64)
		if err != nil {
			return nil, fmt.Errorf("pv_worker: bad deal_id %q: %w", f[0], err)
		}
		amt, err := strconv.ParseFloat(f[3], 64)
		if err != nil {
			return nil, fmt.Errorf("pv_worker: bad amount %q: %w", f[3], err)
		}
		bal, err := strconv.ParseFloat(f[4], 64)
		if err != nil {
			return nil, fmt.Errorf("pv_worker: bad balance %q: %w", f[4], err)
		}
		days, err := strconv.ParseInt(f[5], 10, 64)
		if err != nil {
			return nil, fmt.Errorf("pv_worker: bad days %q: %w", f[5], err)
		}

		out = append(out, PVItem{
			DealID: deal, Date: f[1], Type: f[2],
			Amount: amt, Balance: bal, Days: days, Scenario: f[6],
		})
	}

	if err := sc.Err(); err != nil {
		return nil, fmt.Errorf("pv_worker: scan error: %w", err)
	}
	if len(out) != total {
		return nil, fmt.Errorf("pv_worker: expected %d rows, got %d", total, len(out))
	}
	return out, nil
}