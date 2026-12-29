# Quantitative Technical Analysis Parameter Optimizer and Backtester

Built with C++, Python, pybind11, Optuna, SQLite, Streamlit, and Docker.

Runs 500 Optuna trials using a C++ backtester over each window and estimates the best parameters
for a given trading strategy. Then tests it over the next window to test for overfitting, and continues walking forward.
Currently supports a moving average crossover strategy (mac) and a relative strength index reversal strategy (rsi)

Uses Streamlit to display a dashboard showing individual trials and comparisons:
<img width="1042" height="772" alt="image" src="https://github.com/user-attachments/assets/3fa2f7bd-098a-4461-8b85-3061b0982427" />
<img width="997" height="973" alt="image" src="https://github.com/user-attachments/assets/5e7dfaf0-4d28-4b65-81e7-7ec247cf25bc" />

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

Using python driver.py rsi:
<img width="1321" height="157" alt="image" src="https://github.com/user-attachments/assets/c7bcc2e6-ebbd-40ed-a796-123d9ba47809" />
<img width="1327" height="155" alt="image" src="https://github.com/user-attachments/assets/72a5fbf2-402a-4ada-970a-490039e2b075" />
<img width="1323" height="152" alt="image" src="https://github.com/user-attachments/assets/7734f229-6b96-4520-b593-dfbe307d37d8" />
<img width="1327" height="167" alt="image" src="https://github.com/user-attachments/assets/f0f0b793-cf2a-4778-bb16-941d93185744" />
<img width="1320" height="157" alt="image" src="https://github.com/user-attachments/assets/33ff8cce-86a8-4cc1-bf09-4e97f4310537" />

Using python driver.py mac:
<img width="1283" height="147" alt="image" src="https://github.com/user-attachments/assets/dfa48ac0-64a4-4cc5-afdd-d824ab707e66" />
<img width="1272" height="150" alt="image" src="https://github.com/user-attachments/assets/80c096af-1151-4100-bcf1-579d03abd412" />
<img width="1278" height="147" alt="image" src="https://github.com/user-attachments/assets/bcd0d4bb-c3a5-4928-bdf6-2f5e3f855007" />
<img width="1278" height="147" alt="image" src="https://github.com/user-attachments/assets/bbf37e76-8642-4484-9f7c-db99db439ed7" />
<img width="1272" height="143" alt="image" src="https://github.com/user-attachments/assets/76b226e6-0d58-49ea-9c85-0a061c0b11fc" />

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
