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

Candle tsbar(int day, double o, double h, double l, double c)
    { return {day * 86400, o, h, l, c, 1000}; }

constexpr double SL_PRICE = 90, TP_PRICE = 110;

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
    EXPECT_NEAR(sharpe, 4.58, 1e-2);
}

TEST(Sharpe_Test, PerfectSteadyReturnsZero){
    Backtest bt; 
    std::vector<double> equity = {100, 110, 121, 133.1};
    double sharpe = bt.calculate_sharpe(equity);
    EXPECT_DOUBLE_EQ(sharpe, 0.0);
}

//test buy order capped by buying power, not capped, able to buy 0
//test no exit, stop hit, target hit, both hit
struct ExitCase {
    std::string name;
    Candle candle;
    bool should_close;
    double expected_raw_fill; //price before slippage; ignored if should_close is false
};

class ExitTest : public ::testing::TestWithParam<ExitCase> {
 protected:
    static constexpr double CASH = 100'000, ENTRY = 100, SL = SL_PRICE, TP = TP_PRICE;
    static constexpr int QTY = 100;
    Backtest bt;
    Account account{CASH};

    void SetUp() override {
        account.buyOrder(0.01, ENTRY, SL, TP);
        ASSERT_EQ(account.get_positions().size(), 1u);
    }

    double implied_fill_price() {
        return (account.get_equity(0) - (CASH - QTY * ENTRY)) / QTY;
    }
};

TEST_P(ExitTest, ClosesAtExpectedPrice) {
    const ExitCase& c = GetParam();
    bt.check_candle_against_orders(account, c.candle);

    if (c.should_close) {
        EXPECT_TRUE(account.get_positions().empty());
        EXPECT_NEAR(implied_fill_price(), bt.calculate_sell_slippage(c.expected_raw_fill), 1e-9);
    } else {
        EXPECT_EQ(account.get_positions().size(), 1u);
        EXPECT_DOUBLE_EQ(account.get_equity(0), CASH - QTY * ENTRY);
    }
}

INSTANTIATE_TEST_SUITE_P(Orders, ExitTest, ::testing::Values(
    ExitCase{"NoExit",              bar(100, 105,  95, 102),  false, 0},
    ExitCase{"StopLossHit",         bar(100, 105,  85,  95),  true,  SL_PRICE},
    ExitCase{"TakeProfitHit",       bar(100, 115,  95, 112),  true,  TP_PRICE},
    ExitCase{"BothHitAssumesStop",  bar(100, 115,  85, 100),  true,  SL_PRICE},
    ExitCase{"GapDownFillsAtOpen",  bar( 80,  85,  75,  82),  true,  80},
    ExitCase{"GapUpFillsAtOpen",    bar(120, 125, 118, 122),  true,  120}
), [](const auto& info) { return info.param.name; });

//test the strategy gives correct buy and sell and hold, and rolling average correct, and equal averages 

//briefly test the strategy factory does the correct thingys

//test account functions work

//run actual backtests on like 20 candles with small MA windows

TEST(Bias, fill_next_open){
    Backtest bt;
    ParameterSet params = {
        {"fast_period", 1},
        {"slow_period", 2},
        {"risk_frac", 1.0},
        {"stop_loss_frac", 1.0},
        {"take_profit_frac", 1.0},
    };

    std::vector<Candle> candles = {
        tsbar(1, 10, 20, 10, 20),
        tsbar(2, 10, 20, 10, 20),
        tsbar(3, 10, 20, 10, 20),
        tsbar(4, 10, 20, 10, 18),
        tsbar(5, 10, 100, 10, 100),
        tsbar(6, 10, 20, 10, 20),
    };
    bt.loadCandles(candles);
    Account testAcc(1000);
    bt.runBacktest(testAcc, "mac", params, 2, 5, 2);

    ASSERT_EQ(testAcc.get_positions().size(), 1);
    EXPECT_NEAR(testAcc.get_positions()[0].entry_price, 10.0, 0.01);
}