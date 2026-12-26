-- 0th run of a window is the out sample 
-- null sharpe if pruned
-- out of sample is grouped with params its run with
CREATE TABLE IF NOT EXISTS runs(
    run_id          INTEGER NOT NULL,
    win             INTEGER NOT NULL,
    run_num         INTEGER NOT NULL,
    strategy        TEXT NOT NULL,
    params          TEXT NOT NULL, -- json
    num_trades      INTEGER NOT NULL,
    win_rate        REAL NOT NULL,
    initial_equity  REAL,
    final_equity    REAL,
    sharpe_ratio    REAL,
    baseline_equity REAL, --needed only for out of sample
    PRIMARY KEY (run_id, win, run_num)
);