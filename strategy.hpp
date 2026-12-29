#include <cassert>
#include <vector>
#include <map>
#include <variant>
#include "candle.hpp"
#include <string>
#include <deque>
#include <memory>


using ParameterValue = std::variant<int, double, bool, std::string>;
using ParameterSet = std::map<std::string, ParameterValue>;

enum OrderType{
    BUY = 1,
    HOLD = 0,
    SELL = -1
};

struct MovingAverageCrossoverParams{
    const int fast_period;
    const int slow_period;
    const double risk_frac;
    const double stop_loss_frac;
    const double take_profit_frac;
};

struct RSIReversionParams{
    const int period;
    const double overbought;
    const double oversold;
    const double risk_frac;
    const double stop_loss_frac;
    const double take_profit_frac;
};

struct OrderRequest{
    const OrderType type;
    const double risk_frac = -1;
    const double stop_loss_frac = -1;
    const double take_profit_frac = -1;
};


class Strategy{
 public:
    //will take strategy id and factory it with parameter set
    virtual OrderRequest generateSignal(const Candle& nextCandle) = 0;
    virtual void loadCandle(const Candle& nextCandle) = 0;

    virtual ~Strategy() = default;

 private:
    std::vector<Candle> candles;
};

class MovingAverageCrossoverStrategy : public Strategy {
 public:
    MovingAverageCrossoverStrategy(int fast, int slow, double risk, 
        double stop_loss, double take_profit);

    //requires: warmup candles finished
    OrderRequest generateSignal(const Candle& nextCandle) override;
    void loadCandle(const Candle& nextCandle) override;

 private: 
    const int fast_periods;
    const int slow_periods;
    const double risk_frac;
    const double stop_loss_frac;
    const double take_profit_frac;


    double fast_sum = 0;
    double slow_sum = 0;
    double fast_MA = 0;
    double slow_MA = 0;
    std::deque<double> fast_closes;
    std::deque<double> slow_closes; 
};

class RSIReversionStrategy : public Strategy {
 public:
    RSIReversionStrategy(int period, double overbought, double oversold,
        double risk_frac, double stop_loss_frac, double take_profit_frac);
    
    OrderRequest generateSignal(const Candle& nextCandle) override;
    void loadCandle(const Candle& nextCandle) override;

 private:
    const int period;
    const double overbought;
    const double oversold;
    const double risk_frac;
    const double stop_loss_frac;
    const double take_profit_frac;

    int candles_loaded = 0;
    double prev_close = 0;
    double avg_gain = 0;
    double avg_loss = 0;
    double RSI = 50.0;
};

//Todo: error check params
std::unique_ptr<Strategy> strategyFactory(const std::string& strategy_id, 
    const ParameterSet& params);