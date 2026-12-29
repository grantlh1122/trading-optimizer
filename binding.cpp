//Allows Python to call constructor and functions
#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>

#include <vector>

#include "backtest.hpp"
#include "candle.hpp"

namespace py = pybind11;

PYBIND11_MODULE(market_module, m){
   py::class_<BacktestResult>(m, "BacktestResult")
      .def_readonly("strategy_id", &BacktestResult::strategy_id)
      .def_readonly("params", &BacktestResult::params)
      .def_readonly("period", &BacktestResult::period)
      .def_readonly("initial_equity", &BacktestResult::initial_equity)
      .def_readonly("final_equity", &BacktestResult::final_equity)
      .def_readonly("sharpe", &BacktestResult::sharpe)
      .def_readonly("trade_count", &BacktestResult::trade_count)
      .def_readonly("win_rate", &BacktestResult::win_rate)
      .def_readonly("baseline_equity", &BacktestResult::baseline_equity);
      
   py::class_<Backtest>(m, "Backtest")
      .def(py::init<double>(), py::arg("starting_equity") = 100000)
      .def("loadCandles", [](Backtest& self, 
         py::array_t<std::int64_t> timestamp_arr,
         py::array_t<double> open_arr,
         py::array_t<double> high_arr,
         py::array_t<double> low_arr,
         py::array_t<double> close_arr,
         py::array_t<int> volume_arr) {
            std::vector<Candle> temp_candles;
            //Gets buffer for pointers
            auto buffer_timestamp = timestamp_arr.request();
            auto buffer_open = open_arr.request();
            auto buffer_high = high_arr.request();
            auto buffer_low = low_arr.request();
            auto buffer_close = close_arr.request();
            auto buffer_volume = volume_arr.request();

            //Sets pointers to the buffers
            std::int64_t* ptr_timestamp = static_cast<std::int64_t*>(buffer_timestamp.ptr);
            double* ptr_open = static_cast<double*>(buffer_open.ptr);
            double* ptr_high = static_cast<double*>(buffer_high.ptr);
            double* ptr_low = static_cast<double*>(buffer_low.ptr);
            double* ptr_close = static_cast<double*>(buffer_close.ptr);
            int* ptr_volume = static_cast<int*>(buffer_volume.ptr);

            int num_candles = buffer_close.size;
            temp_candles.reserve(num_candles);

            for(int i = 0; i < num_candles; ++i){
               temp_candles.push_back({
                  ptr_timestamp[i],
                  ptr_open[i], 
                  ptr_high[i], 
                  ptr_low[i], 
                  ptr_close[i], 
                  ptr_volume[i]});
            }
            self.loadCandles(temp_candles);
         }
      )
      .def("runBacktestTraining", &Backtest::runBacktestTraining,
         py::arg("strategy_id"), py::arg("params"),
         py::arg("period_start"), py::arg("period_end"),
         py::arg("warmup_period"))
      .def("runBacktestPersistant", &Backtest::runBacktestPersistant,
         py::arg("strategy_id"), py::arg("params"),
         py::arg("period_start"), py::arg("period_end"),
         py::arg("warmup_period"));
}




      
