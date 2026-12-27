#include "account.hpp"

//ctors: initial and passing prev orders
Account::Account() = default;
Account::Account(double buyingPower) : buyingPower(buyingPower) {};

//TODO: pass in a value that allows dynamic sizing based on volatility of different tickers
//this will require a system that allows multiple tickers


//calculates how many you're willing to buy with risk fraction.
//then buys that many or as many as can be afforded.
//TODO: position invariants
void Account::buyOrder(double risk_frac, double price, double stop_loss_price, double take_profit_price){
    assert(risk_frac >= 0 && risk_frac <= 1 && price >= 0 && stop_loss_price >= 0 && take_profit_price >= 0);
    assert(stop_loss_price <= price && take_profit_price >= price);

    int qty_want = (int)((buyingPower * risk_frac) / (price - stop_loss_price));
    int qty_afforded = (int)(buyingPower / price);
    int qty_to_buy = std::min(qty_want, qty_afforded);

    if(qty_to_buy > 0){
        positions.push_back({next_position_id, qty_to_buy, 
            price, stop_loss_price, take_profit_price});
        buyingPower -= qty_to_buy * price;
        ++next_position_id;
    }
}

//sells all positions TODO: of a given ticker, Slippage
void Account::full_sell_order(double fill_price){
    for(int i = positions.size() - 1; i >= 0; --i){
        sell_order(i, fill_price);
    }
}

void Account::sell_order(int index, double price){
    if(price > positions[index].entry_price) ++win_count;
    buyingPower += price * positions[index].quantity;
    ++trade_count;
    positions.erase(positions.begin() + index);
}

double Account::get_equity(double price){
    double equity = buyingPower;
    for(int i = 0; i < positions.size(); ++i){
        equity += positions[i].quantity * price;
    }
    return equity;
}

int Account::get_win_count(){
    return win_count;
}

int Account::get_trade_count(){
    return trade_count;
}

void Account::reset_counters(){
    win_count = 0;
    trade_count = 0;
}


//could make this faster with a hashmap from O(n) to O(1)
void Account::close_position(CloseRequest close_request){
    for(int i = 0; i < positions.size(); ++i){
        if(positions.at(i).position_id == close_request.position_id){
            sell_order(i, close_request.fill_price);
            return;
        }
    }
}

const std::vector<Position>& Account::get_positions() const{
    return positions;
}
/*
int main(){

    Account Grant;
    Grant.buyOrder(0.01, 100, 90, 110);
    Grant.sellOrder(150);
    Grant.buyOrder(0.01, 100, 90, 110);
    Grant.buyOrder(0.01, 100, 90, 110);
    
}

*/
