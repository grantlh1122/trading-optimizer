import optuna
optuna.logging.set_verbosity(optuna.logging.WARNING)


def run_optuna_trials(engine, strategy_id, period_start,
                      period_end, warmup, n_trials=1000):

    def objective(trial):
        fast = trial.suggest_int("fast_period", 2, warmup - 2)
        slow = trial.suggest_int("slow_period", fast + 1, warmup - 1)
        risk_frac = trial.suggest_float("risk_frac", 0.001, 0.1, log=True)
        stop_loss_frac = trial.suggest_float("stop_loss_frac", 0.001, 0.2, log=True)
        take_profit_frac = trial.suggest_float("take_profit_frac", 0.001, 0.2, log=True)

        params = {
            "fast_period": fast,
            "slow_period": slow,
            "risk_frac": risk_frac,
            "stop_loss_frac": stop_loss_frac,
            "take_profit_frac": take_profit_frac
        }

        res = engine.runBacktestTraining(strategy_id=strategy_id, params=params,
                                         period_start=period_start, period_end=period_end,
                                         warmup_period=warmup)

        if res.trade_count < 3:
            raise optuna.TrialPruned()
        return res.sharpe

    
    study = optuna.create_study(direction="maximize", 
                                sampler=optuna.samplers.TPESampler(seed=61))
    study.optimize(objective, n_trials, show_progress_bar=True)
    return study.best_params, study.best_value