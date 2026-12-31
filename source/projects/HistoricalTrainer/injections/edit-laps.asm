; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
edit_laps LABEL BYTE
    db 083h,03Dh,021h,000h,000h,000h,001h ; T+0x cmp        dword ptr [rip + 0x21], 1 ; RIP target 0x28
    db 00Fh,084h,005h,000h,000h,000h ; T+0x7 je         0x12
    db 0E9h,00Ch,000h,000h,000h ; T+0xD jmp        0x1e
    db 051h ; T+0x12 push       rcx
    db 048h,08Bh,00Dh,012h,000h,000h,000h ; T+0x13 mov        rcx, qword ptr [rip + 0x12] ; RIP target 0x2c
    db 048h,089h,00Ah ; T+0x1A mov        qword ptr [rdx], rcx
    db 059h ; T+0x1D pop        rcx
    db 039h,0C1h ; T+0x1E cmp        ecx, eax
    db 00Fh,04Fh,0C1h ; T+0x20 cmovg      eax, ecx
END
