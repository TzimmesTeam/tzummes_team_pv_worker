package parquetio

import (
	"bytes"

	"github.com/parquet-go/parquet-go"
)

type CFRow struct {
	RunID        string  `parquet:"run_id"`
	BatchID      string  `parquet:"batch_id"`
	TaskID       string  `parquet:"task_id"`
	DealID       int64   `parquet:"deal_id"`
	Date         string  `parquet:"date"`
	Type         string  `parquet:"type"`
	Amount       float64 `parquet:"amount"`
	BalanceAfter float64 `parquet:"balance_after"`
	Days         int64   `parquet:"days"`
}

type CurveRow struct {
	BucketID     int32   `parquet:"bucket_id"`
	TenorYears   float32 `parquet:"tenor_years"`
	ScenarioCode string  `parquet:"scenario_code"`
	DF           float64 `parquet:"df"`
}

type DealIDRow struct {
	DealID int64 `parquet:"deal_id"`
}

type PVRow struct {
	RunID        string  `parquet:"run_id"`
	BatchID      string  `parquet:"batch_id"`
	TaskID       string  `parquet:"task_id"`
	DealID       int64   `parquet:"deal_id"`
	Date         string  `parquet:"date"`
	Type         string  `parquet:"type"`
	Amount       float64 `parquet:"amount"`
	PV           float64 `parquet:"pv"`
	BalanceAfter float64 `parquet:"balance_after"`
	Days         int64   `parquet:"days"`
	ScenarioCode string  `parquet:"scenario_code"`
}

func Read[T any](data []byte) ([]T, error) {
	return parquet.Read[T](bytes.NewReader(data), int64(len(data)))
}

func Write[T any](rows []T) ([]byte, error) {
	var buf bytes.Buffer
	if err := parquet.Write(&buf, rows); err != nil {
		return nil, err
	}
	return buf.Bytes(), nil
}
