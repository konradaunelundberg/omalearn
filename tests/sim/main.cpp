// omalearn_sim: the I5.20 simulation report. Runs seeded learners at several accuracies through
// the runtime on a course folder (default: tests/fixtures/sim) and prints Markdown tables.
//
//   omalearn_sim [course-folder] [learners] [days]
#include "simulation.h"

#include <cstdio>
#include <cstdlib>

namespace {

void row(const char *label, const sim::Result &r)
{
    std::printf("| %s | %d | %.3f | %.3f | %.3f (%d/%d) | %.2f | %.2f | %.2f | %d | %.2f | %d |", label,
                r.lessonAttempts, r.firstTryRate(), r.withinTwoRate(), r.secondAfterFailRate(), r.secondAfterFailPasses,
                r.firstFailures, r.reviewsPerLessonWhileLearning(), r.reviewsPerLesson(), r.reviewsPerTopic(),
                r.peakReviewsPerDay, r.days ? r.dueDays / r.days : 0.0, r.peakDue);
    std::printf(" %.1f%% |\n", 100.0 * sim::Result::share(r.reviewsFailed, r.reviews));
}

void causes(const char *label, const sim::Result &r)
{
    std::printf("| %s | %d | %d |", label, r.placed, r.reviews);
    for (int c = 0; c < sim::CAUSES; ++c)
        std::printf(" %d |", r.reviewsBy[std::size_t(c)]);
    std::printf(" %d | %d | %d | %d/%d | %d |\n", r.madeDueByPenalty, r.madeDueByQuiz, r.mostMadeDueByOneTask,
                r.quizMisses, r.quizQuestions, r.mostRemedialFromOneQuiz);
}

void fire18(const char *label, const sim::Result &r)
{
    std::printf("| %s | %d | %.2f | %.1f%% | %d | %.1f%% | %d | %.3f |\n", label, r.creditOffers,
                r.creditOffers ? r.receiverSpeeds / r.creditOffers : 0.0,
                100.0 * sim::Result::share(r.creditBlocked, r.creditOffers), r.nearOne,
                100.0 * sim::Result::share(r.nearOneBlocked, r.nearOne), r.flips,
                sim::Result::share(r.flips, r.creditOffers));
}

} // namespace

int main(int argc, char **argv)
{
    const std::filesystem::path dir = argc > 1 ? argv[1] : SIM_FIXTURE_DIR;
    const int learners = argc > 2 ? std::atoi(argv[2]) : 200;
    const int days = argc > 3 ? std::atoi(argv[3]) : 90;
    const sim::json pack = omalearn::buildPack(sim::packageFiles(dir));
    const sim::json bare = omalearn::buildPack(sim::withoutWeights(sim::packageFiles(dir)));

    struct Run
    {
        std::string label;
        const sim::json *pack;
        double p;
        bool diagnostic;
    };
    std::vector<Run> runs;
    for (double p : {0.6, 0.7, 0.8, 0.9, 0.95})
        runs.push_back({"p " + std::to_string(p).substr(0, 4), &pack, p, false});
    for (double p : {0.8, 0.9})
        runs.push_back({"p " + std::to_string(p).substr(0, 4) + " diagnostic", &pack, p, true});
    for (double p : {0.8, 0.9})
        runs.push_back({"p " + std::to_string(p).substr(0, 4) + " no weights", &bare, p, false});

    std::vector<sim::Result> results;
    for (const Run &run : runs) {
        sim::Config c;
        c.p = run.p;
        c.days = days;
        c.diagnostic = run.diagnostic;
        results.push_back(sim::simulateMany(*run.pack, c, learners));
    }

    std::printf("%d learners per row, %d days, 40 XP a day, course %s\n\n", learners, days, dir.string().c_str());
    std::printf("| run | lesson attempts | 1st-try pass | pass within 2 | 2nd pass after fail | reviews/lesson "
                "while learning | reviews/lesson | reviews/topic | peak reviews/day | mean due at day start | peak due | reviews failed |\n");
    std::printf("|---|---|---|---|---|---|---|---|---|---|---|---|\n");
    for (std::size_t i = 0; i < runs.size(); ++i)
        row(runs[i].label.c_str(), results[i]);

    std::printf("\n| run | topics placed | reviews |");
    for (int c = 0; c < sim::CAUSES; ++c)
        std::printf(" %s |", sim::causeName(sim::Cause(c)));
    std::printf(" made due by penalty | made due by quiz | most made due by one task | quiz misses | most remedial "
                "from one quiz |\n");
    std::printf("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|\n");
    for (std::size_t i = 0; i < runs.size(); ++i)
        causes(runs[i].label.c_str(), results[i]);

    std::printf("\n| run | credit offers | mean receiver speed | blocked (speed < 1) | offers at speed 0.9-1.1 | "
                "blocked among those | flips | flips per offer |\n");
    std::printf("|---|---|---|---|---|---|---|---|\n");
    for (std::size_t i = 0; i < runs.size(); ++i)
        fire18(runs[i].label.c_str(), results[i]);

    std::printf("\n| run | mean topics due at the start of day 0, 1, ... 13 |\n|---|---|\n");
    for (std::size_t i = 0; i < runs.size(); ++i) {
        std::printf("| %s |", runs[i].label.c_str());
        for (int d : results[i].dueByDay)
            std::printf(" %.2f", double(d) / learners);
        std::printf(" |\n");
    }
    return 0;
}
