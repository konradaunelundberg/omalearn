#include "omalearn/calibration.h"

#include <algorithm>
#include <cmath>

namespace omalearn {

void Calibration::add(double predicted, bool correct)
{
    // A prediction of exactly 0 or 1 would make one wrong answer cost infinitely much.
    const double p = std::clamp(predicted, 1e-6, 1 - 1e-6);
    const double outcome = correct ? 1 : 0;
    count++;
    logLoss -= std::log(correct ? p : 1 - p);
    brier += (p - outcome) * (p - outcome);
    Bin &bin = bins[std::size_t(std::min(int(p * BINS), BINS - 1))];
    bin.answers++;
    bin.predicted += p;
    bin.correct += correct ? 1 : 0;
}

nlohmann::json Calibration::report() const
{
    nlohmann::json out = {{"answers", count}, {"logLoss", nullptr}, {"brier", nullptr}, {"bins", nlohmann::json::array()}};
    if (count == 0)
        return out;
    out["logLoss"] = logLoss / count;
    out["brier"] = brier / count;
    for (int i = 0; i < BINS; i++) {
        const Bin &bin = bins[std::size_t(i)];
        if (bin.answers == 0)
            continue;
        out["bins"].push_back({{"from", double(i) / BINS},
                               {"to", double(i + 1) / BINS},
                               {"answers", bin.answers},
                               {"predicted", bin.predicted / bin.answers},
                               {"correct", double(bin.correct) / bin.answers}});
    }
    return out;
}

} // namespace omalearn
