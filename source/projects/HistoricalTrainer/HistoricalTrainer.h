#pragma once
// Readable reconstruction, not the original C# source. See SOURCE_RECONSTRUCTION.md.
// Addresses in evidence comments are trainer VAs, never absolute game addresses.
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace historical {
using Address = std::uint64_t;
using Bytes = std::vector<std::uint8_t>;
using Done = std::function<void()>;
using ScanDone = std::function<void(std::vector<Address>)>;
std::int64_t signed64(Address bits);
std::int32_t signed32(std::uint32_t bits);
Bytes little32(std::uint32_t bits);

struct Hook {
    int slot;
    const char* id;
    Address initializerBody;
    Address aobObject;
    const char* aob;
    Address templateVA;
    Bytes instructions;
    unsigned extraNops;
    Bytes restore;
};
struct Option {
    unsigned number;
    const char* caption;
    const char* hotkeyCaption;
    std::uint32_t virtualKey;
    int slot;
    unsigned flagOffset;
    bool toggle;
    std::uint32_t firstCommand, delayMs, secondCommand;
    Address nativeBody;
};
struct ValueWrite {
    int testedSlot, destinationSlot;
    unsigned offset;
    const char* format;
    const char* value;
};
struct Editor {
    int slot;
    unsigned flagOffset, valueOffset, formField;
    const char* format;
    const char* initialText;
    bool skipEmpty;
    const char* strip;
    float divisor;
};
extern const std::array<Hook, 13> Hooks; // 11 feature groups + player capture
extern const std::array<Option, 19> Options;
extern const std::array<ValueWrite, 7> InitializationWrites;
extern const std::array<Editor, 7> Editors;
extern const std::array<int, 15> RestoreOrder;
extern const char* const PrerequisiteAob12;
extern const char* const PrerequisiteAob13;
extern const Bytes PrerequisitePatch12, PrerequisitePatch13;
extern const Bytes PrerequisiteRestore12, PrerequisiteRestore13;
const Hook& hookFor(int slot);

struct Region {
    Address base, size;
    std::uint32_t state, protect, type;
};
struct SystemInfo { Address minimum, maximum; std::uint32_t granularity; };
struct Process { int id; std::string name; };
struct Module { Address base; std::int32_t size; };

// External contracts, deliberately no live OS/.NET adapter or main(). Methods
// describe recovered calls; an adapter must supply their native semantics.
// UNRESOLVED adaptation: CLR exceptions, culture/provider state, callback
// scheduling/interleavings and huge native scan buffers. See UNRESOLVED.md.
struct Ports {
    virtual ~Ports() = default;
    virtual SystemInfo systemInfo() = 0;
    virtual bool query(Address process, Address at, Region& out) = 0;
    virtual Address allocate(Address process, Address at, std::uint32_t size,
                             std::uint32_t allocationType, std::uint32_t protection) = 0;
    virtual bool free(Address process, Address at, Address size, std::uint32_t kind) = 0;
    virtual bool read(Address process, Address at, std::uint8_t* into, std::size_t size) = 0;
    virtual bool write(Address process, Address at, const Bytes& bytes, bool bytesWrittenPointer) = 0;
    virtual bool protect(Address process, Address at, unsigned size, std::uint32_t newProtection,
                         std::uint32_t& previous) = 0;
    // CompareScan 0x14000f800: AllocHGlobal((int)size), ReadProcessMemory with
    // full size; bool ignored, low 32 bits of bytesRead passed to FindPattern.
    // Returning those bytes keeps platform/native buffer ownership outside C++.
    virtual Bytes readScanBuffer(Address process, Address at, Address nativeSize) = 0;
    virtual std::vector<Process> processes() = 0;
    virtual bool processNameEqualsComparison1(const std::string&, const std::string&) = 0;
    virtual bool processResponding(int pid) = 0;
    virtual Address openProcess(std::uint32_t access, bool inheritHandle, int pid) = 0;
    virtual void setDebugPrivilege(unsigned attribute) = 0;
    virtual bool isWow64(Address process, bool& wow64) = 0;
    virtual Module firstModule(int pid) = 0;
    virtual void processOpenError(int pid) = 0;
    // Dispatch worker and resume on the original captured context. It may
    // complete synchronously. There is intentionally no invented lock/cancel.
    virtual void runScan(std::function<std::vector<Address>()> work, ScanDone complete) = 0;
    virtual std::vector<Address> parallelScanRegions(std::vector<std::function<std::vector<Address>()>> workers) = 0;
    virtual void delay(unsigned milliseconds, Done complete) = 0;
    // Implement original CLR conversions, NOT locale-independent std::stoi.
    // int: Convert.ToInt32 (null -> zero). float: retained provider/current-
    // culture parse/format/reparse route from WriteMemory 0x14000fb00.
    virtual Bytes numericBytes(const char* format, const std::optional<std::string>& text) = 0;
    virtual std::string scaleFloatText(const std::optional<std::string>& text, float divisor) = 0;
    virtual std::optional<std::string> editorText(unsigned formField) = 0;
    virtual void initializeEditor(unsigned formField, const char* text) = 0;
    virtual void registerHotkey(unsigned id, unsigned modifiers, unsigned virtualKey) = 0;
    virtual void optionVisual(unsigned number, std::uint32_t colorToken) = 0;
    virtual void playOptionBeep(bool on, bool synchronous) = 0;
    virtual void resetOptionVisuals() = 0;
    virtual void scanError(int slot, Address start, Address end, const char* aob) = 0;
    virtual void baseWndProc(unsigned message, std::int64_t wparam) = 0;
};

struct MaskByte { std::uint8_t value, mask; };
std::vector<MaskByte> parsePattern(const std::string& text);
std::int32_t findPattern(const Bytes&, const std::vector<MaskByte>&, std::int32_t start);
std::vector<Address> scanExecutable(Ports&, std::function<Address()> process, Address start, Address end,
                                    const std::string& aob);
Address findFreeBlock(Ports&, Address process, bool is64, Address near, std::uint32_t size);
Address createCodeCave(Ports&, Address process, bool is64, Address source,
                       const Bytes& instructions, unsigned extraNops);

class Trainer {
public:
    explicit Trainer(Ports& ports) : p(ports) {}
    // E+0x10 and E+0x18 arrays: array object +0x10+8*slot in native evidence.
    std::array<Address, 15> S{}, T{};
    std::array<bool, 19> busy{}; // Form+0x218, indexed by MyCh number
    bool processGate = false, moduleGate = false; // E+0xac,+0xad
    bool allHotkeys = false; // Form+0x506; false still permits MyCh6
    bool mute = false; // Form+0x505
    Address moduleStart = 0, moduleEnd = 0, reserved20 = 0;
    Address processHandle = 0;
    int pid = 0;
    bool processIs64 = false;
    void initializeUiDefaultsAndHotkeys();
    void openGame();
    void initializeHook(int slot, Done complete);
    void invokeOption(unsigned number); // UI/delegate entry, numbered 1..18
    void wndProc(unsigned message, std::int64_t wparam);
    void updateIteration(); // schedules next iteration; externally start once
    void shutdown(); // TClose; does not zero arrays or cancel continuations
    void deallocate(); // Dealloc; TClose followed by arrays/UI reset
    std::int32_t readInt(Address address);
    bool writeValue(Address address, const char* format, const std::optional<std::string>& value);
    bool writeMemory(Address address, const Bytes& bytes, bool changeProtection = true);
private:
    Ports& p;
    int cachedPid = 0;
    bool hasProcessObject = false;
    bool contextValid = true;
    bool openProcessWrapper(int target);
    void scanSlot(int slot, const char* aob, unsigned displacement, Done complete);
    void prerequisite12(Done complete);
    void prerequisite13(Done complete);
    void finishInitialization(int slot, Done complete);
    void optionAfterInitialization(const Option& option);
};
}
