#include "strategy.hpp"
#include <cassert>


std::unique_ptr<Strategy> strategyFactory(const std::string& strategy_id, 
    const ParameterSet& params){
    if(strategy_id != "mac" && strategy_id != "rsi"){assert(false);};

    double risk_frac = std::get<double>(params.at("risk_frac"));
    double stop_loss_frac = std::get<double>(params.at("stop_loss_frac"));
    double take_profit_frac = std::get<double>(params.at("take_profit_frac"));

    if(strategy_id == "mac"){
        int fastPeriod = std::get<int>(params.at("fast_period"));
        int slowPeriod = std::get<int>(params.at("slow_period"));
        assert(slowPeriod > fastPeriod);

        return std::make_unique<MovingAverageCrossoverStrategy>(fastPeriod, 
            slowPeriod, risk_frac, stop_loss_frac, take_profit_frac);
    }
    if(strategy_id == "rsi"){
        int period = std::get<int>(params.at("period"));
        double overbought = std::get<double>(params.at("overbought"));
        double oversold = std::get<double>(params.at("oversold"));
        assert(overbought < 100.0 && overbought > 0.0);
        assert(oversold < 100.0 && oversold > 0.0);
        assert(overbought > oversold);
        assert(period > 1);

        return std::make_unique<RSIReversionStrategy>(period, overbought,
            oversold, risk_frac, stop_loss_frac, take_profit_frac);
    }
    return nullptr;
}

//MAC Strategy

MovingAverageCrossoverStrategy::MovingAverageCrossoverStrategy(
    int fast, int slow, double risk, double stop_loss, double take_profit) : 
    fast_periods(fast), slow_periods(slow), risk_frac(risk),
    stop_loss_frac(stop_loss), take_profit_frac(take_profit) {}

OrderRequest MovingAverageCrossoverStrategy::generateSignal(const Candle& nextCandle){
    double old_fast_MA = fast_MA;
    double old_slow_MA = slow_MA;
    loadCandle(nextCandle);

    if(old_fast_MA <= old_slow_MA && fast_MA > slow_MA){
        return {BUY, risk_frac, stop_loss_frac, take_profit_frac};
    } else if(old_fast_MA >= old_slow_MA && fast_MA < slow_MA){
        return {SELL};
    } else {
        return {HOLD};
    } 
}

void MovingAverageCrossoverStrategy::loadCandle(const Candle& nextCandle){
    const double close_price = nextCandle.close;
    fast_closes.push_back(close_price);
    slow_closes.push_back(close_price);

    if(fast_closes.size() > fast_periods){
        fast_sum -= fast_closes.front();
        fast_closes.pop_front();
    }
    if(slow_closes.size() > slow_periods){
        slow_sum -= slow_closes.front();
        slow_closes.pop_front();
    }

    fast_sum += close_price;
    slow_sum += close_price;

    fast_MA = fast_sum / fast_closes.size();
    slow_MA = slow_sum / slow_closes.size();
}


//RSI mean strategy, single timeframe

RSIReversionStrategy::RSIReversionStrategy(int period, double overbought, 
    double oversold, double risk_frac, double stop_loss_frac, 
    double take_profit_frac) : period(period), overbought(overbought), 
    oversold(oversold), risk_frac(risk_frac), stop_loss_frac(stop_loss_frac),
    take_profit_frac(take_profit_frac) {}

OrderRequest RSIReversionStrategy::generateSignal(const Candle& nextCandle){
    double oldRSI = RSI;
    loadCandle(nextCandle);
    if(oldRSI <= overbought && RSI > overbought){
        return {SELL};
    } else if (oldRSI >= oversold && RSI < oversold){
        return {BUY, risk_frac, stop_loss_frac, take_profit_frac};
    } 
    return {HOLD};
}

void RSIReversionStrategy::loadCandle(const Candle& nextCandle){
    double temp_prev_close = prev_close;
    prev_close = nextCandle.close;
    if(candles_loaded == 0){
        ++candles_loaded;
        return;
    }

    double delta = nextCandle.close - temp_prev_close;
    double gain = std::max(delta, 0.0);
    double loss = std::max(-delta, 0.0);

    int k = std::min(candles_loaded - 1, period - 1);

    avg_gain = ((avg_gain * k) + gain) / (k + 1);
    avg_loss = ((avg_loss * k) + loss) / (k + 1);

    if(candles_loaded < period){
        ++candles_loaded;
        return;
    }
    if(avg_loss == 0){
        if(avg_gain == 0){
            RSI = 50.0;
        } else {
            RSI = 100.0;
        }
    } else {
        RSI = 100 - 100 / (1 + avg_gain / avg_loss);
    }
    
    ++candles_loaded;
    return;
}