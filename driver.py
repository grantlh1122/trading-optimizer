#todo: get candles, configure timeframes, run backtest live and optuna which will run with the same backtest object to save candle memory
#todo: wrap this driver in a file that gets inputs and makes the outputs look pretty. 
#todo: find a way to get data from each individual timeframe from optuna.

import json, sqlite3
from pathlib import Path
import numpy as np
import yfinance as yf
import market_module
import pandas as pd
import optimize
import argparse



def main(strategy, candle_path, db_path):
    conn = sqlite3.connect(db_path)
    conn.executescript(Path("schema.sql").read_text())
    run_id = conn.execute("SELECT COALESCE(MAX(run_id), 0) + 1 FROM runs").fetchone()[0]

    initial_equity = 100000
    #todo: allow user pick strat and stock
    STRATEGY = strategy
    engine = market_module.Backtest(initial_equity)
    df = pd.read_csv(candle_path)

    #todo: download data each time
    #df = yf.download("SPY", period="3y", interval="1h")
    #df.columns = df.columns.get_level_values(0)
    #df = df.dropna()
    #timestamps = df.index.as_unit("s").asi8
    #df.insert(0, "Timestamp", timestamps)
    #df.to_csv("SPY_1h_3yr.csv", index=False)

    engine.loadCandles(
        df['Timestamp'].to_numpy(dtype=np.int64),
        df['Open'].to_numpy(dtype=np.float64),
        df['High'].to_numpy(dtype=np.float64),
        df['Low'].to_numpy(dtype=np.float64),
        df['Close'].to_numpy(dtype=np.float64),
        df['Volume'].to_numpy(dtype=np.int32)
    )

    #get num candles 300 warmups
    WARMUP = 300
    WINDOW = 500

    periods = []
    end = len(df) - 1
    while end - WINDOW >= WARMUP:
        periods.append((end - WINDOW, end))
        end -= WINDOW
    periods.reverse()

    print(f"Account will begin at ${initial_equity}.")

    for i, ((start, end), (next_start, next_end)) in enumerate(zip(periods, periods[1:]), start=1):
        print(f"\nWindow number {i}, candle {start} to {end}:\n")
        best_params, best_sharpe, trials = optimize.run_optuna_trials(
            engine, STRATEGY, start, end, WARMUP)

        res = engine.runBacktestPersistant(STRATEGY, best_params, next_start, next_end, WARMUP)
        
        print("\nIn-sample: ")
        print(f"Best sharpe: {best_sharpe:.4f} Best params = {best_params}\n")
        print(f"Out-of-sample (window {i + 1})")
        print(f"Strategy: {(res.final_equity / res.initial_equity - 1) * 100:+.2f}% "
              f" with sharpe {res.sharpe:.4f} for a final equity of ${res.final_equity:.2f}") 
              #make a backtest hold a true baseline
        print(f"Buy and hold baseline is at ${res.baseline_equity:.2f}\n")

        #inserting into db
        rows = []
        for t in trials:
            rows.append((
                run_id, i, t["run_num"], STRATEGY, json.dumps(t["params"]),
                t["trade_count"], t["win_rate"], t["initial_equity"],
                t["final_equity"], t["sharpe"], None
            ))

        conn.executemany("""
            INSERT INTO runs (run_id, win, run_num, strategy, params, num_trades,
                win_rate, initial_equity, final_equity, sharpe_ratio, baseline_equity)
                VALUES (?,?,?,?,?,?,?,?,?,?,?) """, rows,)

        conn.execute("""
            INSERT INTO runs (run_id, win, run_num, strategy, params, num_trades,
                win_rate, initial_equity, final_equity, sharpe_ratio, baseline_equity)
                VALUES (?,?,?,?,?,?,?,?,?,?,?)""", 
                (run_id, i, 0, STRATEGY, json.dumps(best_params), res.trade_count, res.win_rate,
                res.initial_equity, res.final_equity, res.sharpe, res.baseline_equity))
        
        conn.commit()
    conn.close()


#quick strat picker, and provide db name.
#install pybind11 using pip
#add a quick dashboard using sql to display the stuff
#dockerize, readme

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Strategy optimizer")
    parser.add_argument("strategy", choices=["mac", "rsi"], help="Strategy to optimize")
    parser.add_argument("--candles", default="SPY_1h_2yr.csv", help="CSV of candles "
        "(timestamp, close, high, low, open, volume), aim for at least 1500 hourly candles." \
        "defaults to SPY_1h_2yr.csv")
    parser.add_argument("--database", default="data.db", help="SQLite database path," \
        "defaults to data.db")
    args = parser.parse_args()
    main(args.strategy, args.candles, args.database)