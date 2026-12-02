// omalearn_studytime: how long a course takes. Seeded learners who answer right with probability
// p study a built course pack through the runtime, a fixed XP a day, until the course is complete
// (GRAPH.37) or the days run out, and the mean XP they earned is printed: one XP is about one
// minute of focused work (XP.1), so it is the study time with reviews, quizzes and multisteps in.
// tools/course/studytime builds the pack and runs this.
//
//   omalearn_studytime PACK.json [learners] [p] [xp-a-day] [max-days]
#include "simulation.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>

int main(int argc, char **argv)
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: omalearn_studytime PACK.json [learners] [p] [xp-a-day] [max-days]\n");
        return 1;
    }
    std::ifstream in(argv[1], std::ios::binary);
    const sim::json pack = sim::json::parse(in, nullptr, false);
    if (pack.is_discarded()) {
        std::fprintf(stderr, "omalearn_studytime: %s is not JSON\n", argv[1]);
        return 1;
    }
    const int learners = argc > 2 ? std::atoi(argv[2]) : 20;
    sim::Config c;
    c.p = argc > 3 ? std::atof(argv[3]) : 0.8;
    c.dailyXp = argc > 4 ? std::atoi(argv[4]) : 40;
    c.days = argc > 5 ? std::atoi(argv[5]) : 730;
    c.untilComplete = true;
    const sim::Result r = sim::simulateMany(pack, c, learners);
    const double n = learners;
    std::printf("course %s: %d learners right %.0f%% of the time, %d XP a day\n", pack.value("id", "?").c_str(),
                learners, 100 * c.p, c.dailyXp);
    std::printf("completed: %d of %d within %d days\n", r.completed, learners, c.days);
    std::printf("minutes (XP) per learner: %.0f (lessons %.0f, reviews %.0f, quizzes %.0f, multisteps %.0f)\n",
                r.xp / n, r.xpBy[0] / n, r.xpBy[1] / n, r.xpBy[2] / n, r.xpBy[3] / n);
    std::printf("hours per learner: %.1f\n", r.xp / n / 60);
    if (r.completed)
        std::printf("days to complete: %.1f\n", double(r.daysToComplete) / r.completed);
    return r.completed == learners ? 0 : 2;
}
