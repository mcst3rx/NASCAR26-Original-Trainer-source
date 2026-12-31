#include "ProcessMemory.h"
#include "../../../experimental/Nascar26.h"
#include "../../../experimental/Batch.h"
#include <stdexcept>
#ifndef MCST3RX_MOCK_ONLY
#error This target must be mock-only
#endif
namespace app {
std::unique_ptr<ProcessMemory> makeWindowsProcessMemory(){throw std::logic_error("Live backend excluded from MOCK build");}
unsigned windowsBackendInstances(){return 0;}
}
namespace n26 {std::unique_ptr<Memory> windowsMemory(){throw std::logic_error("N26 live backend excluded");}}
namespace batch {std::unique_ptr<Memory> windowsMemory(){throw std::logic_error("Batch live backend excluded");}}
