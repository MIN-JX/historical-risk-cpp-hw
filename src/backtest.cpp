#include "risk/backtest.hpp"
#include "risk/analytics.hpp"

#include <stdexcept>

namespace risk {

std::vector<Forecast> rolling_backtest(const std::vector<double>& losses,
                                       std::size_t window, unsigned confidence_bps,
                                       Method method) {
    validate(losses, confidence_bps);
    if (window == 0 || window >= losses.size()) {
        throw std::invalid_argument("window must be positive and smaller than the sample");
    }
    if (method != Method::sort && method != Method::partition) {
        throw std::invalid_argument("unknown estimation method");
    }

    const auto estimate = method == Method::sort ? estimate_sort : estimate_partition;
    std::vector<Forecast> forecasts;
    forecasts.reserve(losses.size() - window);
    std::vector<double> history;
    history.reserve(window);
    for (std::size_t index = window; index < losses.size(); ++index) {
        const auto end = losses.begin() + static_cast<std::ptrdiff_t>(index);
        // The forecast cannot see the observation at end or any later loss.
        history.assign(end - static_cast<std::ptrdiff_t>(window), end);
        const auto metrics = estimate(history, confidence_bps);
        forecasts.push_back({index + 1, losses[index], metrics.value_at_risk,
                             metrics.expected_shortfall, losses[index] > metrics.value_at_risk});
    }
    return forecasts;
}

} // namespace risk
