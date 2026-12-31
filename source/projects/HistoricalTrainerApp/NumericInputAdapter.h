#pragma once
#include "../HistoricalTrainer/HistoricalTrainer.h"
namespace app {
// Compatibility policy, not a claim of fully recovered CLR culture behavior.
// UI uses invariant '.' decimals and no grouping. Integer null -> 0 retained.
class NumericInputAdapter {
public:
    static std::int32_t integer(const std::optional<std::string>&);
    static float single(const std::optional<std::string>&);
    static std::string format(float);
    static historical::Bytes bytes(const char* format,const std::optional<std::string>&);
    static std::string scaled(const std::optional<std::string>&,float divisor);
    static historical::Bytes validateEditor(const historical::Editor&,const std::string&);
};
}
