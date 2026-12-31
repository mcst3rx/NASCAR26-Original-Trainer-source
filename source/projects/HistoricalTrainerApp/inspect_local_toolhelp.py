"""Read-only inspection of the caller's Windows API code; no target process.
Uses the existing local Capstone wheel. Saves bounded diagnostic disassembly.
"""
from pathlib import Path
import zipfile,sys,ctypes as c,json
ROOT=Path(__file__).resolve().parents[2]
wheel=ROOT.parent/'Source-Recovery/analysis/tools/ghidra_12.1.3_PUBLIC/Ghidra/Debug/Debugger-agent-dbgeng/pypkg/dist/capstone-5.0.6-py3-none-win_amd64.whl'
dest=ROOT/'build/phase4-stage1-psapi/local-disassembler';dest.mkdir(exist_ok=True)
with zipfile.ZipFile(wheel) as z:
    for name in z.namelist():
        if name.startswith('capstone/'):
            assert (dest/name).resolve().is_relative_to(dest.resolve());z.extract(name,dest)
sys.path.insert(0,str(dest));import capstone
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64);md.detail=True
kernel=c.WinDLL('kernel32');nt=c.WinDLL('ntdll')
named={}
for dll,names in [(kernel,['CreateToolhelp32Snapshot','OpenProcess','GetCurrentProcessId']), (nt,['NtOpenProcess','NtQueryInformationProcess','RtlCreateQueryDebugBuffer','RtlQueryProcessDebugInformation','RtlDestroyQueryDebugBuffer','RtlNtStatusToDosError','NtCreateSection','NtMapViewOfSection'])]:
    for name in names:named[c.cast(getattr(dll,name),c.c_void_p).value]=name
output=[]
snapshot_at=c.cast(kernel.CreateToolhelp32Snapshot,c.c_void_p).value
snapshot_helper=next(i.operands[0].imm for i in md.disasm(c.string_at(snapshot_at,0x200),snapshot_at) if i.mnemonic=='call' and i.operands[0].type==capstone.x86.X86_OP_IMM)
lookup=nt.RtlLookupFunctionEntry;lookup.argtypes=[c.c_uint64,c.POINTER(c.c_uint64),c.c_void_p];lookup.restype=c.POINTER(c.c_uint32)
rtl_at=c.cast(nt.RtlQueryProcessDebugInformation,c.c_void_p).value
# Diagnostic helper identified from the recorded module branch. Validate the
# direct-call target in the installed image before reading its function range.
module_helper=rtl_at+0x1594
assert any(i.mnemonic=='call' and i.operands[0].type==capstone.x86.X86_OP_IMM and i.operands[0].imm==module_helper for i in md.disasm(c.string_at(rtl_at,0x991),rtl_at))
module_reader=next(i.operands[0].imm for i in md.disasm(c.string_at(module_helper+0x101,5),module_helper+0x101) if i.mnemonic=='call')
for name,at in [('CreateToolhelp32Snapshot',snapshot_at),('snapshot_first_helper',snapshot_helper),('RtlQueryProcessDebugInformation',rtl_at),('rtl_module_query_helper',module_helper),('rtl_module_reader',module_reader)]:
    output.append(f'\n{name} local address={at:#x}')
    base=c.c_uint64();entry=lookup(at,c.byref(base),None)
    assert entry
    end=base.value+entry[1];assert 0<end-at<0x10000
    output.append(f'image_base={base.value:#x} rva={at-base.value:#x} unwind_function_end={end:#x}')
    for ins in md.disasm(c.string_at(at,end-at),at):
        annotation=''
        if ins.mnemonic in ['call','jmp'] and ins.operands:
            op=ins.operands[0]
            if op.type==capstone.x86.X86_OP_IMM:annotation=named.get(op.imm,'')
            elif op.type==capstone.x86.X86_OP_MEM and op.mem.base==capstone.x86.X86_REG_RIP:
                slot=ins.address+ins.size+op.mem.disp;pointer=c.c_void_p.from_address(slot).value;annotation=named.get(pointer,hex(pointer or 0))
        output.append(f'{ins.address:#x} {ins.bytes.hex():<28} {ins.mnemonic:<8} {ins.op_str} {annotation}')
path=ROOT/'analysis/PHASE4_LOCAL_TOOLHELP_DISASSEMBLY.txt';path.write_text('\n'.join(output)+'\n')
print(path)
