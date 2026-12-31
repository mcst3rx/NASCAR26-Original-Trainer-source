#include "HistoricalTrainer.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace historical {
std::int64_t signed64(Address bits) {
    std::int64_t value; std::memcpy(&value, &bits, sizeof value); return value;
}
std::int32_t signed32(std::uint32_t bits) {
    std::int32_t value; std::memcpy(&value, &bits, sizeof value); return value;
}
Bytes little32(std::uint32_t bits) {
    return {std::uint8_t(bits),std::uint8_t(bits>>8),std::uint8_t(bits>>16),std::uint8_t(bits>>24)};
}

// 0x14000fa50. Failed reads masquerade as flag 0, exactly as recovered.
std::int32_t Trainer::readInt(Address address) {
    Bytes bytes(4,0);
    if (address == 0 || address <= 0xffff || !p.read(processHandle,address,bytes.data(),4)) return 0;
    return signed32(std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1])<<8) |
                    (std::uint32_t(bytes[2])<<16) | (std::uint32_t(bytes[3])<<24));
}
// 0x14000fb00, direct hexadecimal address calling convention only. Every
// recovered feature call passes an empty INI path and an absolute hex address.
// No module root or pointer chain is substituted for the unresolved registers.
bool Trainer::writeMemory(Address address, const Bytes& bytes, bool changeProtection) {
    if (address == 0 || address < 0x10000) return false;
    std::uint32_t old = 0, ignored = 0;
    if (changeProtection && processHandle) p.protect(processHandle,address,processIs64 ? 8 : 4,0x40,old);
    bool ok = p.write(processHandle,address,bytes,false);
    if (changeProtection && processHandle) p.protect(processHandle,address,processIs64 ? 8 : 4,old,ignored);
    return ok;
}
bool Trainer::writeValue(Address address, const char* format, const std::optional<std::string>& value) {
    // Address rejected BEFORE parsing; preserves the T[1]==0 REP initializer.
    if (address == 0 || address < 0x10000) return false;
    return writeMemory(address,p.numericBytes(format,value));
}

// OpenProcess wrapper 0x14000d9f0. Process privileges are an external contract,
// never invoked by this library during compilation/static validation.
bool Trainer::openProcessWrapper(int target) {
    if (target < 1) { p.processOpenError(target); return false; }
    if (!contextValid) throw std::runtime_error("UNRESOLVED CLR null-context failure after failed OpenProcess; no invented retry context");
    if (hasProcessObject && cachedPid == target) return true;
    cachedPid = target; hasProcessObject = true;
    if (!p.processResponding(target)) { p.processOpenError(target); return false; }
    processHandle = p.openProcess(0x1f0fff,true,target);
    p.setDebugPrivilege(2); // Historical ordering: AFTER OpenProcess.
    if (processHandle == 0) {
        p.processOpenError(target);
        p.setDebugPrivilege(0);
        contextValid = false; // Native wrapper invalidates its entire context.
        return false;
    }
    bool wow64 = false;
    processIs64 = p.isWow64(processHandle,wow64) && !wow64;
    (void)p.firstModule(target); // Native wrapper obtains/caches first module.
    return true;
}
// GetProcIdFromName 0x14000dcc0 and OpenGame 0x140016ee0. Only the actual
// fixed target name is needed here; unrelated general .exe/.bin normalization
// grammar remains in the retained native pseudocode.
void Trainer::openGame() {
    pid = 0;
    for (const auto& process : p.processes()) {
        if (p.processNameEqualsComparison1(process.name,"NASCAR25_Steam-Win64-Shipping")) {
            pid = process.id; break;
        }
    }
    if (pid < 1) {
        S.fill(0); T.fill(0); pid = 0;
        processGate = moduleGate = false;
        reserved20 = moduleStart = moduleEnd = 0;
        return; // No added TClose/handle disposal on disappearance.
    }
    processGate = openProcessWrapper(pid);
    if (processGate && !moduleGate) {
        moduleStart = p.firstModule(pid).base;
        Address base = p.firstModule(pid).base;
        moduleEnd = base + static_cast<Address>(p.firstModule(pid).size);
        if (signed64(moduleStart)>0 && signed64(moduleEnd)>0) moduleGate = true;
    }
    // Deliberately no refresh when moduleGate was already true and PID changes.
}

// Common state-machine scan prefix. Scan callbacks preserve explicit await
// boundaries; CLR scheduling/exception behavior is not claimed reconstructed.
void Trainer::scanSlot(int slot, const char* aob, unsigned displacement, Done complete) {
    S.at(slot) = T.at(slot) = 0;
    // Native closure captures bounds/pattern and the memory-helper object;
    // its handle is looked up when each query/read occurs, not snapshotted here.
    auto start = moduleStart, end = moduleEnd;
    p.runScan([this,start,end,aob] {
        return scanExecutable(p,[this] { return processHandle; },start,end,aob);
    }, [this,slot,displacement,complete](std::vector<Address> matches) {
        // The worker returns ascending addresses. TryGetFirst(empty) -> 0.
        S.at(slot) = slot==11&&matches.size()!=1?0:(matches.empty() ? 0 : matches.front()) + displacement;
        complete();
    });
}
// ChOfflineOnly 0x140017640 -> 0x14002f2c0. Sentinel set even if write fails.
void Trainer::prerequisite13(Done complete) {
    scanSlot(13,PrerequisiteAob13,3,[this,complete] {
        if (signed64(S[13])<4) {
            p.scanError(13,moduleStart,moduleEnd,PrerequisiteAob13); complete(); return;
        }
        (void)writeMemory(S[13],PrerequisitePatch13);
        T[13] = 1; complete();
    });
}
// ChAcBoardOff 0x1400175f0 -> 0x14002d860. Names are recovered method names;
// claimed anti-cheat/offline *effect* remains a semantic inference.
void Trainer::prerequisite12(Done complete) {
    scanSlot(12,PrerequisiteAob12,1,[this,complete] {
        if (signed64(S[12])<2) {
            p.scanError(12,moduleStart,moduleEnd,PrerequisiteAob12); complete(); return;
        }
        Done after = [this,complete] {
            if (T[13] != 0) { (void)writeMemory(S[12],PrerequisitePatch12); T[12] = 1; }
            complete();
        };
        if (T[13] == 0) prerequisite13(after); else after();
    });
}
void Trainer::initializeHook(int slot, Done complete) {
    const auto& h = hookFor(slot);
    scanSlot(slot,h.aob,slot==11?21:0,[this,slot,complete] {
        const auto& hook = hookFor(slot);
        if (signed64(S.at(slot))<1) {
            p.scanError(slot,moduleStart,moduleEnd,hook.aob); complete(); return;
        }
        // Velocity goes directly through PlayerPtr; PlayerPtr in turn requires
        // ChAcBoardOff. Do not move the prerequisite scan ahead of PlayerPtr.
        if(slot==11){finishInitialization(slot,complete);return;}
        int prerequisite = slot == 10 ? 9 : 12;
        Done afterPrerequisite = [this,slot,prerequisite,complete] {
            if (T.at(prerequisite) != 0) finishInitialization(slot,complete); else complete();
        };
        if (T.at(prerequisite) != 0) afterPrerequisite();
        else if (prerequisite == 9) initializeHook(9,afterPrerequisite);
        else prerequisite12(afterPrerequisite);
    });
}
void Trainer::finishInitialization(int slot, Done complete) {
    const auto& hook = hookFor(slot);
    Bytes instructions = hook.instructions;
    if (slot == 10) {
        // 0x140030070. Leave the low immediate byte 0x1C intact. Copy only
        // T[9] bytes 1..7 into template offsets 4..10; no "fix" to full pointer.
        for (unsigned i = 1; i < 8; ++i) instructions[3+i] = std::uint8_t(T[9]>>(8*i));
    }
    if (T.at(slot) == 0) {
        T.at(slot) = createCodeCave(p,processHandle,processIs64,S.at(slot),instructions,hook.extraNops);
        if (signed64(T.at(slot))>0) {
            for (const auto& value : InitializationWrites) {
                if (value.testedSlot == slot)
                    (void)writeValue(T.at(value.destinationSlot)+value.offset,value.format,std::string(value.value));
            }
        }
    }
    complete();
}

void Trainer::initializeUiDefaultsAndHotkeys() {
    for (const auto& editor : Editors) p.initializeEditor(editor.formField,editor.initialText);
    for (const auto& option : Options) p.registerHotkey(option.number-1,0x4000,option.virtualKey);
    // Key-file overrides and the original window implementation are separate
    // recovered presentation/configuration artifacts. This entry sets defaults.
}
// 18 MyCh handlers: retained VAs in Options and SOURCE_EVIDENCE.json.
void Trainer::invokeOption(unsigned number) {
    const auto& option = Options.at(number-1);
    if (!processGate || !moduleGate) return; // native early exit does not reset busy
    if (T.at(option.slot) == 0) {
        initializeHook(option.slot,[this,number] { optionAfterInitialization(Options.at(number-1)); });
    } else optionAfterInitialization(option);
}
void Trainer::optionAfterInitialization(const Option& option) {
    if (signed64(T.at(option.slot))>0) {
        if(option.number==19)writeValue(T.at(option.slot)+0x3b,"int",p.editorText(0x508));
        if (option.toggle) {
            if (readInt(T.at(option.slot)+option.flagOffset) == 0) {
                (void)writeMemory(T.at(option.slot)+option.flagOffset,little32(1));
                p.optionVisual(option.number,0x100a6);
                if (!mute) p.playOptionBeep(true,true);
            } else if (readInt(T.at(option.slot)+option.flagOffset) == 1) {
                // A second read, not an else branch using the first read's value.
                (void)writeMemory(T.at(option.slot)+option.flagOffset,little32(0));
                p.optionVisual(option.number,0x100a4);
                if (!mute) p.playOptionBeep(false,true);
            }
        } else {
            (void)writeMemory(T.at(option.slot)+option.flagOffset,little32(option.firstCommand));
            p.optionVisual(option.number,0x100a6);
            if (!mute) p.playOptionBeep(true,false);
            p.delay(option.delayMs,[this,option] {
                // Re-read T after the await. In particular Decrease writes 2
                // AGAIN after 500 ms. No invented clear, cancellation or lock.
                (void)writeMemory(T.at(option.slot)+option.flagOffset,little32(option.secondCommand));
                p.optionVisual(option.number,0x100a4); // No second beep in timed handlers.
                busy.at(option.number-1) = false;
            });
            return;
        }
    }
    busy.at(option.number-1) = false;
}
// WndProc 0x14001b780. Default handling is retained after the normal path.
void Trainer::wndProc(unsigned message, std::int64_t wparam) {
    if (message == 0x312) {
        if (wparam < std::numeric_limits<std::int32_t>::min() || wparam > std::numeric_limits<std::int32_t>::max())
            throw std::overflow_error("native IntPtr.ToInt32 overflow");
        int id = static_cast<int>(wparam);
        if (processGate && moduleGate && id >= 0 && id < 19 && (allHotkeys || id == 6) && !busy.at(id)) {
            busy.at(id) = true; invokeOption(static_cast<unsigned>(id)+1);
        }
    }
    p.baseWndProc(message,wparam);
}

// Attached-state editor loop 0x140036b60. Text is fetched again at the write,
// preserving the native getter ordering instead of caching all UI values.
void Trainer::updateIteration() {
    openGame();
    if (!processGate) {
        busy.fill(false); p.resetOptionVisuals();
    } else {
        for (const auto& editor : Editors) {
            if (editor.skipEmpty) {
                auto check = p.editorText(editor.formField);
                if (check && check->empty()) continue; // native null is NOT empty
            }
            if (signed64(T.at(editor.slot))<=0 || readInt(T.at(editor.slot)+editor.flagOffset)!=1) continue;
            auto text = p.editorText(editor.formField);
            if (*editor.strip) {
                if (!text) throw std::runtime_error("native null receiver on String.Replace");
                std::string pattern(editor.strip);
                for (std::size_t at = 0; (at = text->find(pattern,at)) != std::string::npos;)
                    text->erase(at,pattern.size());
            }
            if (editor.divisor != 1.0f) text = p.scaleFloatText(text,editor.divisor);
            (void)writeValue(T.at(editor.slot)+editor.valueOffset,editor.format,text);
        }
    }
    p.delay(processGate ? 1000 : 500,[this] { updateIteration(); });
}

// TClose 0x140016860. Fixed restore strings, not a backup of live game bytes.
void Trainer::shutdown() {
    for (int slot : RestoreOrder) {
        if (signed64(T.at(slot))<=0) continue;
        const Bytes& original = slot==13 ? PrerequisiteRestore13 :
                                slot==12 ? PrerequisiteRestore12 : hookFor(slot).restore;
        (void)writeMemory(S.at(slot),original);
    }
    for (Address allocation : T) {
        // Includes 1-valued prerequisite sentinels. Do not silently exclude them.
        if (signed64(allocation)>0) (void)p.free(processHandle,allocation,0,0x8000);
    }
    // No arrays cleared here, no original game values restored, no pending
    // handler cancellation and no extra cache flush or handle close invented.
}
// Dealloc 0x14001c700 is separate from TClose.
void Trainer::deallocate() {
    shutdown(); S.fill(0); T.fill(0); busy.fill(false); p.resetOptionVisuals();
}
}
