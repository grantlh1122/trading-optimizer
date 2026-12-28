import os
import sqlite3
import pandas as pd
import streamlit as st

db_path = os.environ.get("DB_PATH", "data.db")
conn = sqlite3.connect(db_path)
df = pd.read_sql_query("SELECT * FROM runs ORDER BY run_id, win, run_num", conn)
conn.close()

run_id = st.selectbox("Run", df["run_id"].unique())
win = st.selectbox("Window", df["win"].unique())

run_data = df[df["run_id"] == run_id]
oos = run_data[run_data["run_num"] == 0].set_index("win")
trials = run_data[run_data["run_num"] > 0]

st.dataframe(df[(df["run_id"] == run_id) & (df["win"] == win)])

st.subheader("In sample vs out of sample Sharpe")
sharpe = pd.DataFrame({
    "In sample best trial": trials.groupby("win")["sharpe_ratio"].max(),
    "Out of sample trial on next window": oos["sharpe_ratio"]
})
st.bar_chart(sharpe, stack=False, x_label="Window", y_label="Sharpe")

baseline_initial = oos["baseline_equity"].shift(1)
baseline_initial = baseline_initial.fillna(oos["initial_equity"].iloc[0])

st.subheader("Out of sample vs buy and hold return")
ret = pd.DataFrame({
    "Out of sample return": ((oos["final_equity"] / oos["initial_equity"]) - 1) * 100,
    "Equity if you bought and held": ((oos["baseline_equity"] / baseline_initial) - 1) * 100
})

st.bar_chart(ret, stack=False, x_label="Window", y_label= "Return (%)")