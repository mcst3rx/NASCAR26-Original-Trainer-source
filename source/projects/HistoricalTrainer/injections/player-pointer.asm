; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
player_pointer LABEL BYTE
    db 048h,08Bh,049h,010h ; T+0x mov        rcx, qword ptr [rcx + 0x10]
    db 048h,085h,0C9h ; T+0x4 test       rcx, rcx
    db 056h ; T+0x7 push       rsi
    db 048h,08Dh,0B1h,0C8h,0FEh,0FFh,0FFh ; T+0x8 lea        rsi, [rcx - 0x138]
    db 048h,089h,035h,006h,000h,000h,000h ; T+0xF mov        qword ptr [rip + 6], rsi ; RIP target 0x1c
    db 05Eh ; T+0x16 pop        rsi
END
