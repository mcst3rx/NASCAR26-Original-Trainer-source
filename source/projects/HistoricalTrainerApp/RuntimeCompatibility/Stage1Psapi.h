#pragma once
#include <windows.h>
#include "../../HistoricalTrainer/HistoricalTrainer.h"
namespace app {
struct ReadOnlyModule { historical::Module bounds;std::wstring path;unsigned moduleCount; };
// Stage 1 observer only. Reuses the caller's read/query handle; no remote
// allocation, token adjustment, PID-based helper or trainer-core change.
ReadOnlyModule discoverReadOnlyModule(historical::Address process);
}
