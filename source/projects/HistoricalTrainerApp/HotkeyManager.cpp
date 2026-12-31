#include "HotkeyManager.h"
namespace app {
bool HotkeyManager::install(unsigned id,unsigned modifiers,unsigned vk){
    if(id>=count)return false;
    if(installed[id])remove(id);
    installed[id]=add(id,modifiers,vk);return installed[id];
}
void HotkeyManager::clear(){for(unsigned i=0;i<installed.size();++i)if(installed[i]){remove(i);installed[i]=false;}}
std::optional<unsigned> HotkeyManager::optionForMessage(std::int64_t id,unsigned count){if((count!=18&&count!=19&&count!=20)||id<0 || id>=count)return {};return static_cast<unsigned>(id)+1;}
}
