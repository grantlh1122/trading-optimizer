#todo: get candles, configure timeframes, run backtest live and optuna which will run with the same backtest object to save candle memory
#todo: wrap this driver in a file that gets inputs and makes the outputs look pretty. 
#todo: find a way to get data from each individual timeframe from optuna.

import numpy as np
import yfinance as yf
import market_module
import pandas as pd
import optimize

def main():
    initial_equity = 100000
    #todo: allow user pick strat and stock
    STRATEGY = "rsi"
    engine = market_module.Backtest(initial_equity)
    df = pd.read_csv("SPY_1h_2yr.csv")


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

#then get sql nicely into file, plan out UI.

    periods = []
    end = len(df) - 1
    while end - WINDOW >= WARMUP:
        periods.append((end - WINDOW, end))
        end -= WINDOW
    periods.reverse()

    print(f"Account will begin at ${initial_equity}.")

    for i, ((start, end), (next_start, next_end)) in enumerate(zip(periods, periods[1:]), start=1):
        print(f"\nWindow number {i}, candle {start} to {end}:\n")
        best_params, best_sharpe = optimize.run_optuna_trials(
            engine, STRATEGY, start, end, WARMUP)

        res = engine.runBacktestPersistant(STRATEGY, best_params, next_start, next_end, WARMUP)
        
        print("\nIn-sample: ")
        print(f"Best sharpe: {best_sharpe:.4f} Best params = {best_params}\n")
        print(f"Out-of-sample (window {i + 1})")
        print(f"Strategy: {(res.final_equity / res.initial_equity - 1) * 100:+.2f}% "
              f" with sharpe {res.sharpe:.4f} for a final equity of ${res.final_equity:.2f}") 
              #make a backtest hold a true baseline
        print(f"Buy and hold baseline is at ${res.baseline_equity:.2f}\n")

#next: Write a few more tests.
#find a way to get closer to 5y data. maybe let choose it? or not
#add another strat or two. 
#add a quick dashboard using sql to display the stuff
#threading optuna
#dockerize, readme

if __name__ == "__main__":
    main()