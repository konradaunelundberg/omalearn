// The golden snapshots: fixed scenarios whose every value is kept in tests/golden/engine.json.
// Cases that keep one are named `golden...`, so bin/golden (OMALEARN_GOLDEN=update) rewrites them.
#pragma once

#include "support.h"

#include <string>

namespace testing {

/**
 * Compares `actual` with the snapshot called `name` in tests/golden/engine.json: integers and
 * strings exactly, other numbers to within 1e-12 relative, reporting where the first difference
 * is. With OMALEARN_GOLDEN=update (bin/golden) it writes `actual` as the new snapshot instead.
 */
void golden(const std::string &name, const json &actual);

} // namespace testing
