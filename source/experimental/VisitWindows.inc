// WindowsMemory member implementation. Three CALL redirects, one transaction.
// Allocations remain valid until target process exit, including conflict cases.
std::uint64_t visitPage=0,visitCallee=0;
std::vector<std::uint64_t> visitSites_;
std::vector<Bytes> visitOriginal_,visitInstalled_;
bool visitDirty=false,visitUncertain=false;
std::recursive_mutex visitMutex;
Result visitTransaction(const Bytes* state,bool install,bool remove){
    std::lock_guard<std::recursive_mutex> lock(visitMutex);
    std::string why;if(!verify(why))return {false,false,why};
    Handle h(writer());if(!h.h)return {false,false,"Visit writer access refused; no retry"};
    std::vector<HANDLE> held;std::set<DWORD> ids;bool touched=false,patchUnknown=false;
    auto resume=[&]{bool ok=true;for(auto t:held){if(ResumeThread(t)==DWORD(-1))ok=false;CloseHandle(t);}held.clear();return ok;};
    auto require=[](bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);};
    auto patch=[&](std::uint64_t a,const Bytes& b){
        DWORD old=0,tmp=0;if(!VirtualProtectEx(h.h,reinterpret_cast<void*>(a),b.size(),PAGE_EXECUTE_READWRITE,&old))return false;
        bool ok=put(h.h,a,b)&&FlushInstructionCache(h.h,reinterpret_cast<void*>(a),b.size());
        bool protectedAgain=VirtualProtectEx(h.h,reinterpret_cast<void*>(a),b.size(),old,&tmp)!=FALSE;
        return ok&&protectedAgain;
    };
    std::vector<unsigned> changed;
    try{
        bool stable=false;
        for(unsigned round=0;round<4;++round){
            Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0));require(snapshot.h!=INVALID_HANDLE_VALUE,"Visit thread census failed");
            THREADENTRY32 e{};e.dwSize=sizeof e;require(Thread32First(snapshot.h,&e)!=FALSE,"Visit thread enumeration failed");bool added=false;
            do{if(e.th32OwnerProcessID!=pid||ids.count(e.th32ThreadID))continue;
                HANDLE t=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_QUERY_LIMITED_INFORMATION,FALSE,e.th32ThreadID);
                require(t!=nullptr,"Visit thread access denied/unavailable; no retry");
                if(GetProcessIdOfThread(t)!=pid||SuspendThread(t)==DWORD(-1)){CloseHandle(t);throw std::runtime_error("Visit thread ownership/suspend failed");}
                held.push_back(t);ids.insert(e.th32ThreadID);added=true;
                CONTEXT c{};c.ContextFlags=CONTEXT_CONTROL;require(GetThreadContext(t,&c)!=FALSE,"Visit thread context unavailable");
                require(c.Rip<visitPage||c.Rip>=visitPage+0x1000,"Visit wrapper currently executing; transaction refused");
                for(std::size_t i=0;i<visitSites_.size();++i)require(c.Rip<visitSites_[i]||c.Rip>=visitSites_[i]+visitOriginal_[i].size(),"Visit/capture instruction interval occupied; transaction refused");
            }while(Thread32Next(snapshot.h,&e));
            require(GetLastError()==ERROR_NO_MORE_FILES&&!ids.empty(),"Visit incomplete thread census");
            if(!added){stable=true;break;}
        }
        require(stable,"Visit census did not stabilize");
        for(std::size_t i=0;i<visitSites_.size();++i){Bytes b;
            require(readAt(visitSites_[i],b,visitOriginal_[i].size())&&b==(install?visitOriginal_[i]:visitInstalled_[i]),"Visit source conflict; unknown bytes preserved");}
        if(install){Bytes current;require(readAt(visitSites_.back(),current,capture26::Guard.size())&&capture26::source(current),"Capture enclosing source changed before commit");}
        if(state){require(state->size()<=4096,"Visit state exceeds page");touched=true;
            Bytes publish=*state,current;
            require(readAt(visitPage+0x1010,current,8),"Capture signal unavailable during publication");
            std::copy(current.begin(),current.end(),publish.begin()+16);
            require(put(h.h,visitPage+0x1000,publish),"Visit state publication ambiguous; no automatic retry");}
        if(install||remove){touched=true;
            auto result=visits::coupled(install?visitOriginal_:visitInstalled_,install?visitInstalled_:visitOriginal_,
                [&](unsigned i,Bytes& b){return readAt(visitSites_[i],b,visitOriginal_[i].size());},
                [&](unsigned i,const Bytes& b){return patch(visitSites_[i],b);});
            patchUnknown=result.uncertain;if(!result.ok)throw std::runtime_error(result.message);
        }
        require(resume(),"Visit thread resume failed");
        return {true,false,"Visit coupled transaction verified"};
    }catch(const std::exception& error){
        bool restored=true;
        // Never overwrite a partial or foreign instruction sequence.
        for(auto it=changed.rbegin();it!=changed.rend();++it){auto i=*it;Bytes b;
            const auto& desired=install?visitInstalled_[i]:visitOriginal_[i];
            const auto& before=install?visitOriginal_[i]:visitInstalled_[i];
            if(!readAt(visitSites_[i],b,visitOriginal_[i].size()))restored=false;
            else if(b==desired){if(!patch(visitSites_[i],before))restored=false;}
            else if(b!=before)restored=false;
        }
        // Neutralize owned state only, never compensate a gameplay operation.
        bool neutral=!touched||put(h.h,visitPage+0x1004,Bytes(4,0));
        bool resumed=resume();visitUncertain=patchUnknown||!restored||!neutral||!resumed;
        log(std::string("visit_transaction_refused ")+error.what()+" uncertain="+std::to_string(visitUncertain));
        return {false,visitUncertain,error.what()};
    }
}
Result visitInstall()override{
    std::lock_guard<std::recursive_mutex> lock(visitMutex);
    if(visitUncertain)return {false,true,"Visit route UNKNOWN; no retry"};
    if(visitDirty)return {true,false,"Visit route installed"};
    std::uint64_t captureSource=0;
    if(!resolver.captureSite(captureSource))return {false,false,"Player capture signature/source not unique; no patch"};
    if(!resolver.visitSites(visitSites_,visitCallee))return {false,false,"Physics call/callee signatures ambiguous or changed"};
    Handle h(writer());if(!h.h)return {false,false,"Visit writer access unavailable"};
    visitPage=allocateNear(h.h,visitSites_.front());if(!visitPage)return {false,false,"Visit rel32 allocation unavailable"};retained.push_back(visitPage);
    Bytes code=visitpayload::Code;std::uint64_t context=visitPage+0x1000;
    std::memcpy(code.data()+visitpayload::ContextOffset,&context,8);std::memcpy(code.data()+visitpayload::OriginalOffset,&visitCallee,8);
    Bytes capture=visitpayload::CaptureCode;const auto stub=visitPage+0x800,slot=visitPage+0x1010,back=captureSource+7;
    auto relocateCapture=[&](std::size_t offset,std::size_t length){auto d=static_cast<std::int32_t>(slot-(stub+offset+length));std::memcpy(capture.data()+offset+3,&d,4);};
    relocateCapture(visitpayload::CaptureStoreOffset,7);relocateCapture(visitpayload::CaptureNullOffset,11);
    std::memcpy(capture.data()+visitpayload::CaptureReturnOffset,&back,8);
    if(code.size()>=0x800||capture.size()>0x800)return {false,false,"Capture/visit payload overlap"};
    if(!put(h.h,visitPage,code)||!put(h.h,stub,capture)||!put(h.h,context,Bytes(4096,0))){visitUncertain=true;return {false,true,"Visit neutral payload verification failed"};}
    DWORD old=0;if(!VirtualProtectEx(h.h,reinterpret_cast<void*>(visitPage),0x1000,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(h.h,reinterpret_cast<void*>(visitPage),0x1000)){visitUncertain=true;return {false,true,"Visit RX/cache preparation failed"};}
    visitOriginal_.clear();visitInstalled_.clear();
    for(auto at:visitSites_){Bytes original;if(!readAt(at,original,5)||original[0]!=0xe8)return {false,false,"Visit CALL source unavailable"};
        std::int32_t displacement=0;std::memcpy(&displacement,original.data()+1,4);
        if(at+5+displacement!=visitCallee)return {false,false,"Visit CALL changed after resolver validation"};
        Bytes replacement;if(!appendJump(replacement,at,visitPage))return {false,false,"Visit allocation outside rel32 range"};replacement[0]=0xe8;
        visitOriginal_.push_back(original);visitInstalled_.push_back(replacement);}
    Bytes original;if(!readAt(captureSource,original,7)||original!=Bytes({0x48,0x8b,0x49,0x10,0x48,0x85,0xc9}))return {false,false,"Capture source changed before install"};
    Bytes replacement;if(!appendJump(replacement,captureSource,stub))return {false,false,"Capture trampoline outside rel32 range"};replacement.insert(replacement.end(),2,0x90);
    visitSites_.push_back(captureSource);visitOriginal_.push_back(original);visitInstalled_.push_back(replacement);
    auto r=visitTransaction(nullptr,true,false);visitDirty=r.ok||r.uncertain;visitUncertain=r.uncertain;
    log("visit_install result="+std::to_string(r.ok)+" calls=3 capture_producer=1 leaf=1 state_neutral=1 lifetime=REFERENCE_CALL_OBJECT");return r;
}
Result visitPublish(const Bytes& state)override{
    std::lock_guard<std::recursive_mutex> lock(visitMutex);
    if(!visitDirty||visitUncertain)return {false,visitUncertain,"Visit route absent/UNKNOWN"};
    if(state.size()!=3904)return {false,false,"Invalid bounded visit state"};
    return visitTransaction(&state,false,false);
}
bool executionCaptureRequired()const override{return true;}
Result beginPlayerCapture()override{return visitInstall();}
bool playerCapture(std::uint64_t& value)override{
    std::lock_guard<std::recursive_mutex> lock(visitMutex);value=0;Bytes b;
    if(!visitDirty||visitUncertain||!readAt(visitPage+0x1010,b,8))return false;
    std::memcpy(&value,b.data(),8);return true;
}
bool visitRead(Bytes& out)override{std::lock_guard<std::recursive_mutex> lock(visitMutex);return visitDirty&&readAt(visitPage+0x1000,out,3904);}
Result visitRemove()override{
    std::lock_guard<std::recursive_mutex> lock(visitMutex);
    if(!visitDirty)return {true,false,"No visit route"};
    if(!alive()){visitDirty=false;return {true,false,"Visit process exited; no cleanup writes"};}
    Handle h(writer());if(!h.h)return {false,true,"Visit revoke access unavailable; keep trainer open"};
    if(!put(h.h,visitPage+0x1004,Bytes(4,0)))return {false,true,"Visit eligibility revoke ambiguous"};
    auto r=visitTransaction(nullptr,false,true);if(r.ok){visitDirty=false;visitUncertain=false;}
    log("visit_remove result="+std::to_string(r.ok)+" allocation_retained_until_process_exit=1 gameplay_restore=0");return r;
}
