# Quantitative Technical Analysis Parameter Optimizer and Backtester

Built with C++, Python, pybind11, Optuna, SQLite, Streamlit, and Docker.

Runs 500 Optuna trials using a C++ backtester over each window and estimates the best parameters
for a given trading strategy. Then tests it over the next window to test for overfitting, and continues walking forward.
Currently supports a moving average crossover strategy (mac) and a relative strength index reversal strategy (rsi)

Uses Streamlit to display a dashboard showing individual trials and comparisons:
[dashboard ss]

## Running it via Docker: 

Build the image:

```bash
docker build -t trading-optimizer .
```

Run the optimizer with RSI (default):
```bash
docker run --rm -v optimizer-data:/app/data trading-optimizer
```

Run the optimizer with MAC:

```bash
docker run --rm -v optimizer-data:/app/data trading-optimizer python driver.py mac --database data/data.db
```

The backtester needs 500 hourly candles per window, plus an additional 300 warmup candles.
It will run as many windows as possible.

How to run the dashboard (http://localhost:8501):

```bash
docker run --rm -p 8501:8501 -e DB_PATH=data/data.db -v optimizer-data:/app/data trading-optimizer streamlit run dashboard.py
```

## Running locally:

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
make module
python driver.py mac
streamlit run dashboard.py
```

Run the backtester tests (requires GoogleTest installed): `make test`

## Results: 

Using python driver.py mac:
5xss

Using python driver.py rsi
5xss

Clearly, despite reducing the number of parameters, there is a great deal of overfitting in the trials.
Also, due to the strong growth of the market in the 2 years prior to November 2026, many windows end up substantially worse off than 
if the buyer just bought all they could and never sold. The attempt at timing the market, and playing safer in terms of total equity
in the market, does not succeed with this program.

## Assumptions and limits: 

- Trades fill at the next candle's open to prevent look-ahead bias. 
- Slippage is set at a flat 0.015% per trade.
- We assume a risk-free rate of 0 so as to not penalize cash sitting unused. In reality this likely makes the results seem better than they should be.
- Long positions only, no options.
- Only able to be done on one asset currently.
- If both stop loss and take profit are hit on the same candle, we conservatively assume stop loss was hit first and sell.
- No varying stop loss, take profit and allowed risk per trade to try to mitigate overfitting. Implementing volume-based
risk parameters could improve results.
- Optuna trials are currently seeded for consistency.