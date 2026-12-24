import optuna
optuna.logging.set_verbosity(optuna.logging.WARNING)

FIXED = {"risk_frac": 0.01, "stop_loss_frac": 0.03, "take_profit_frac": 0.06}

def run_optuna_trials(engine, strategy_id, period_start,
                      period_end, warmup, n_trials=500):

    def build_params(p):
        if strategy_id == "mac":
            fast = p["fast_period"]
            slow = int(round(fast * p["slow_ratio"]))
            return {"fast_period": fast, "slow_period": slow, **FIXED}
        if strategy_id == "rsi":
            period = p["period"]
            overbought = p["overbought"]
            oversold = p["oversold_ratio"]
            return {"period": period, "overbought": overbought, "oversold": oversold, **FIXED}

    def objective(trial):
        if strategy_id == "mac":
            trial.suggest_int("fast_period", 2, 50, log=True)
            trial.suggest_float("slow_ratio", 1.5, 4.0)
        if strategy_id == "rsi":
            trial.suggest_int("period", 2, warmup - 1, log=True)
            trial.suggest_float("overbought", 2.0, 47.0)
            trial.suggest_float("oversold_ratio", 53.0, 98.0, log=True)

        params = build_params(trial.params)

        res = engine.runBacktestTraining(strategy_id=strategy_id, params=params,
                                         period_start=period_start, period_end=period_end,
                                         warmup_period=warmup)

        if res.trade_count < 7:
            raise optuna.TrialPruned()
        return res.sharpe

    study = optuna.create_study(direction="maximize", 
                                sampler=optuna.samplers.TPESampler(seed=61))
    study.optimize(objective, n_trials, show_progress_bar=True)
    return build_params(study.best_params), study.best_value