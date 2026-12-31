#pragma once
#include "../HistoricalTrainer/HistoricalTrainer.h"
#include <array>
#include <functional>
namespace app {
class HotkeyManager {
    std::function<bool(unsigned,unsigned,unsigned)> add;
    std::function<void(unsigned)> remove;
    std::array<bool,20> installed{};unsigned count=18;
public:
    HotkeyManager(std::function<bool(unsigned,unsigned,unsigned)> registerKey,std::function<void(unsigned)> unregisterKey):add(std::move(registerKey)),remove(std::move(unregisterKey)){}
    ~HotkeyManager(){clear();}
    bool install(unsigned id,unsigned modifiers,unsigned vk);
    void clear();
    void setCount(unsigned value){clear();count=value==20?20:value==19?19:18;}
    bool registered(unsigned id)const{return id<count&&installed.at(id);}
    static std::optional<unsigned> optionForMessage(std::int64_t id,unsigned count=18);
};
}
