#include "Batch.h"
#include <windows.h>
#include <iostream>
int main(){
    auto m=batch::windowsMemory();std::string status;
    if(!m->connect(status)){std::cout<<status<<'\n';return 2;}
    bool owned=false;int exit=0;
    try{
        const auto* t=batch::target(6);auto result=m->install(*t,0);owned=result.ok||result.uncertain;
        std::cout<<result.message<<std::endl;
        if(!result.ok)exit=3;
        else {auto deadline=GetTickCount64()+10000;while(m->alive()&&GetTickCount64()<deadline&&m->pending())Sleep(100);}
    }catch(const std::exception& ex){std::cout<<ex.what()<<std::endl;owned=true;exit=4;}
    if(owned){auto clean=m->remove();std::cout<<"cleanup="<<clean.ok<<" "<<clean.message<<std::endl;if(!clean.ok)exit=5;}
    std::cout<<"process_alive="<<m->alive()<<std::endl;m->close();return exit;
}
