#include "Vehicle.h"
#include <iostream>
#include <filesystem>
int main(){
vehicle::Session s(batch::windowsMemory());s.begin(true,true);std::string prior;
while(s.busy()){s.poll();if(prior!=s.status){prior=s.status;std::cout<<s.status<<std::endl;}std::this_thread::sleep_for(std::chrono::milliseconds(250));}
std::cout<<"READ_ONLY_RESOLUTION ready="<<s.ready()<<" status="<<s.status<<std::endl<<s.diagnostic()<<std::endl;if(s.ready())std::cout<<s.summary()<<std::endl;
bool ok=s.ready();s.disconnect();std::cout<<"DISCONNECTED. No confirm/action called; zero gameplay writes."<<std::endl;return ok?0:1;}
