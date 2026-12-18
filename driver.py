#todo: get candles, configure timeframes, run backtest live and optuna which will run with the same backtest object to save candle memory
#todo: wrap this driver in a file that gets inputs and makes the outputs look pretty. 
#todo: find a way to get data from each individual timeframe from optuna.

import numpy as np
import yfinance as yf
import market_module
import pandas as pd
import optimize

def main():
    engine = market_module.Backtest()
    df = pd.read_csv("SPY_1h_2yr.csv")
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
    WINDOW = 1300

    periods = []
    end = len(df) - 1
    while end - WINDOW >= WARMUP:
        periods.append((end - WINDOW, end))
        end -= WINDOW
    periods.reverse()

    for (start, end), (next_start, next_end) in zip(periods, periods[1:]):
        best_params, best_sharpe = optimize.run_optuna_trials(
            engine, "mac", start, end, WARMUP)
        res = engine.runBacktestPersistant("mac", best_params, next_start, next_end, WARMUP)
        print(f"[{start}, {end}] Best sharpe: {best_sharpe} Best params = {best_params}")
        print(f"On next window: started at {res.initial_equity} and ended at {res.final_equity}"
              f"with sharpe {res.sharpe}")
#should compare against the buy and hold return,
#reduce overfitting by fixing few params,
#try decreasing slippage to actual cost
#try risk free rate as 0 as we don't put cash in bond anyways

if __name__ == "__main__":
    main()