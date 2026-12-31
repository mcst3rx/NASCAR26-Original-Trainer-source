#pragma once
#include "../HistoricalTrainer/HistoricalTrainer.h"
namespace app {
// Module boundary discovery only. AOB matching remains in the frozen core.
historical::Module firstWindowsModule(int pid);
}
