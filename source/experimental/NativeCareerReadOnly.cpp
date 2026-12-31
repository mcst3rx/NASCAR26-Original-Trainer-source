#include "Career.h"
#include <iostream>
int main(){career::Session s(batch::windowsMemory());s.begin(false);std::cout<<"READ_ONLY_RESOLUTION ready="<<s.ready()<<" status="<<s.status<<'\n'<<s.candidateSummary();bool ok=s.ready();s.disconnect();std::cout<<"DISCONNECTED no action called; no gameplay writes\n";return ok?0:1;}
