// Calibration: how well the engine's predictions match what learners then do. Every
// answered question is logged with predictCorrect (learner.h); this scores those
// predictions. Specification: docs/models/calibration.md.
#pragma once

#include <nlohmann/json.hpp>

#include <array>

namespace omalearn {

class Calibration
{
public:
    /** How many equal-width bins of predicted probability the report has. */
    static constexpr int BINS = 10;

    /** One answer: the probability the engine gave it, and how it went. */
    void add(double predicted, bool correct);
    int answers() const { return count; }
    /**
     * `{"answers", "logLoss", "brier", "bins": [{"from", "to", "answers", "predicted",
     * "correct"}]}`: mean log loss (natural log) and Brier score, and per bin the mean
     * prediction beside the share answered right. Scores are null with no answers, and
     * only bins with answers are listed.
     */
    nlohmann::json report() const;

private:
    int count = 0;
    double logLoss = 0;
    double brier = 0;
    struct Bin
    {
        int answers = 0;
        double predicted = 0;
        int correct = 0;
    };
    std::array<Bin, BINS> bins{};
};

} // namespace omalearn
