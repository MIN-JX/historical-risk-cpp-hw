/** @file backtest.hpp
 * @brief One-step-ahead rolling historical forecasts and VaR exceptions.
 */
#pragma once

#include <cstddef>
#include <vector>

namespace risk {

/** Algorithm used to estimate each historical window. */
enum class Method {
    sort,      ///< Fully sort the window.
    partition  ///< Partition the window at the VaR quantile.
};

/** Forecast and outcome for one held-out observation. */
struct Forecast {
    std::size_t observation; ///< One-based index in the original loss series.
    double loss; ///< Realized loss at that index.
    double value_at_risk; ///< VaR from the preceding window.
    double expected_shortfall; ///< ES from the preceding window.
    bool var_exception; ///< True when the realized loss strictly exceeds VaR.
};

/** Backtest a series ordered from oldest to newest.
 * @param losses Finite signed loss observations in chronological order.
 * @param window Number of past observations, from 1 to losses.size() - 1.
 * @param confidence_bps Confidence from 1 to 9999 basis points.
 * @param method Estimator used for every forecast.
 * @return One forecast for each observation after the initial window.
 * @throws std::invalid_argument For invalid data, window, confidence or method.
 * @throws std::overflow_error If an estimator cannot compute a finite statistic.
 */
std::vector<Forecast> rolling_backtest(const std::vector<double>& losses,
                                       std::size_t window, unsigned confidence_bps,
                                       Method method);

} // namespace risk
