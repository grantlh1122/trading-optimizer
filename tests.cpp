#include "backtest.hpp"
#include <vector>
#include <fstream>
#include <sstream>
#include <gtest/gtest.h>

//perhaps this could be a backtest function, but for now we can load
//candles here. For further tests I will need to construct candles to test edge
//cases and slippage.

Candle bar(double o, double h, double l, double c) 
    { return {0, o, h, l, c, 1000}; }

TEST(SharpeTest, FlatEquityReturnsZero){
    Backtest bt;
    std::vector<double> equity = {100, 100, 100};
    double sharpe = bt.calculate_sharpe(equity);
    EXPECT_DOUBLE_EQ(sharpe, 0.0);
}

TEST(Sharpe_Test, KnownValue){
    Backtest bt;
    std::vector<double> equity = {100, 110, 99, 108.9};
    double sharpe = bt.calculate_sharpe(equity);
    EXPECT_DOUBLE_EQ(sharpe, 4.5560);
}

TEST(Sharpe_Test, PerfectSteadyReturnsZero){
    Backtest bt; 
    std::vector<double> equity = {100, 110, 121, 133.1};
    double sharpe = bt.calculate_sharpe(equity);
    EXPECT_DOUBLE_EQ(sharpe, 0.0);
}

//test buy order capped by buying power, not capped, able to buy 0
//test no exit, stop hit, target hit, both hit

//test the strategy gives correct buy and sell and hold, and rolling average correct, and equal averages 

//briefly test the strategy factory does the correct thingys

//test account functions work

//run actual backtests on like 20 candles with small MA windows