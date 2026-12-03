package contract

type OutputLink struct {
	URI string `json:"uri"`
}

type Task struct {
	TaskID          string       `json:"task_id"`
	RunID           string       `json:"run_id"`
	BatchID         string       `json:"batch_id"`
	SnapshotID      string       `json:"snapshot_id"`
	Stage           string       `json:"stage"`
	Attempt         int          `json:"attempt"`
	PortfolioID     string       `json:"portfolio_id"`
	ReportDttm      string       `json:"report_dttm"`
	SourceURI       string       `json:"source_uri"`
	SourceVersionID string       `json:"source_version_id"`
	SourceETag      string       `json:"source_etag"`
	CurvesURI       string       `json:"curves_uri"`
	EngineVersion   string       `json:"engine_version"`
	DealIDsLink     string       `json:"deal_ids_link"`
	InputLinks      []OutputLink `json:"input_links"`
}

type Event struct {
	TaskID string `json:"task_id"`
	Status string `json:"status"`
	Error  string `json:"error,omitempty"`
}
