#pragma once
// Included by the diagnostic probe after readExact/require helpers. This is
// isolated runtime observation/cleanup, never part of the historical core.
class NeutralRun {
    Stage23Memory& memory;AppController& ports;historical::Trainer& core;
    PatchThreadGuard& guard;bool& held;bool mock;int pid;
    std::function<void(const std::string&)> emit;
    std::filesystem::path cancelPath;
    std::map<int,Bytes> patches,templates;
public:
    bool ran=false;
    NeutralRun(Stage23Memory& m,AppController& p,PatchThreadGuard& g,bool& h,bool simulated,int id,std::function<void(const std::string&)> e,std::filesystem::path cancel):memory(m),ports(p),core(p.engine()),guard(g),held(h),mock(simulated),pid(id),emit(std::move(e)),cancelPath(std::move(cancel)){}
    void observe(const std::vector<int>& slots,MockProcessMemory* fixture,const std::wstring& mode){
        for(int s:slots){patches[s]=readExact(memory,core.processHandle,core.S[s],restoreFor(s).size());if(s!=12&&s!=13)templates[s]=readExact(memory,core.processHandle,core.T[s],hookFor(s).instructions.size()+5);}
        if(held){held=false;require(guard.resume(),"Could not resume game for neutral observation");}
        ran=true;emit("\"event\":\"neutral_window_start\",\"duration_ms\":5000,\"game_threads_running\":true");
        for(unsigned sample=0;sample<50;++sample){
            if(!mock)Sleep(100);
            require(!std::filesystem::exists(cancelPath),"Operator cancellation requested; restoring");
            if(mock&&sample==1&&mode==L"--mock-process-exit")fixture->exited=true;
            if(mock&&sample==1&&mode==L"--mock-flag-nonneutral"&&core.T[0])fixture->seed(core.T[0]+0x26,{1,0,0,0});
            if(mock&&sample==1&&mode==L"--mock-read-failure")fixture->failingReads.insert(core.S[13]);
            require(memory.alive(core.processHandle),"Game exited during neutral execution");require(memory.responding(pid),"Game hung during neutral execution");
            for(int s:slots){
                if(mock&&sample==1&&mode==L"--mock-runtime-mismatch"&&s==13)fixture->seed(core.S[s],{0x90});
                require(readExact(memory,core.processHandle,core.S[s],patches[s].size())==patches[s],"Source changed unexpectedly during neutral execution");
                if(s!=12&&s!=13)require(readExact(memory,core.processHandle,core.T[s],templates[s].size())==templates[s],"Cave instructions changed unexpectedly");
                for(auto option:Options)if(option.slot==s)require(readExact(memory,core.processHandle,core.T[s]+option.flagOffset,4)==Bytes(4,0),"Non-neutral command/flag observed");
            }
            auto captured=readExact(memory,core.processHandle,core.T[9]+0x1c,8);
            emit("\"event\":\"neutral_sample\",\"sample\":"+std::to_string(sample)+",\"alive_responsive\":true,\"all_flags_zero\":true,\"source_cave_bytes_match\":true,\"captured_pointer_hex\":"+auditQuote(auditHex(captured)));
        }
        emit("\"event\":\"neutral_window_end\",\"result\":\"STABLE_FLAGS_ZERO\",\"feature_invocations\":\"NOT_INFERRED_FROM_STABILITY\"");
    }
    bool cleanup(const std::vector<int>& slots){
        if(!ran)return ports.stop();
        if(!memory.alive(core.processHandle)){emit("\"event\":\"cleanup_process_exited\",\"restoration_verifiable\":false");ports.stop();return false;}
        // First cut off new entries while retaining all caves. A thread at
        // the exact source entry can safely resume original instructions.
        if(!held&&!mock){std::vector<std::pair<Address,Address>> sourceInteriors;for(int s:slots)sourceInteriors.push_back({core.S[s]+1,core.S[s]+restoreFor(s).size()});guard.pause(static_cast<DWORD>(pid),sourceInteriors);held=true;}
        for(auto observed:guard.instructionPointers())for(int s:slots)if(s!=12&&s!=13&&observed.second>=core.T[s]&&observed.second<core.T[s]+hookFor(s).instructions.size()+5)
            emit("\"event\":\"cave_instruction_pointer_observed\",\"slot\":"+std::to_string(s)+",\"thread\":"+std::to_string(observed.first)+",\"rip\":"+std::to_string(observed.second));
        for(int s:RestoreOrder)if(core.T[s]){
            require(core.writeMemory(core.S[s],restoreFor(s)),"Source detach write failed");
            require(readExact(memory,core.processHandle,core.S[s],restoreFor(s).size())==restoreFor(s),"Source detach readback mismatch");
            emit("\"event\":\"source_detached\",\"slot\":"+std::to_string(s)+",\"original_hex\":"+auditQuote(auditHex(restoreFor(s))));
        }
        if(held){held=false;require(guard.resume(),"Resume after source detach failed");}
        // With originals restored, no new source entry reaches these caves.
        // Allow existing invocations to drain, then prove no sampled RIP is
        // in any allocation before invoking the existing verified shutdown.
        if(!mock){
            std::vector<std::pair<Address,Address>> spans;for(auto allocation:memory.allocations)spans.push_back({allocation.first,allocation.first+allocation.second});
            bool clear=false;
            for(unsigned attempt=0;attempt<25;++attempt){Sleep(20);try{guard.pause(static_cast<DWORD>(pid),spans);held=true;clear=true;break;}catch(const std::exception& e){if(std::string(e.what()).find("RIP overlaps")==std::string::npos)throw;}}
            require(clear,"Cave did not drain; sources detached, allocations retained; STOP");
        }
        emit("\"event\":\"caves_quiescent\",\"verified\":true");
        return ports.stop();
    }
};
