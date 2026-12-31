; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
edit_work_points LABEL BYTE
    db 048h,08Bh,081h,0B8h,000h,000h,000h ; T+0x mov        rax, qword ptr [rcx + 0xb8]
    db 083h,03Dh,018h,000h,000h,000h,000h ; T+0x7 cmp        dword ptr [rip + 0x18], 0 ; RIP target 0x26
    db 00Fh,084h,00Dh,000h,000h,000h ; T+0xE je         0x21
    db 056h ; T+0x14 push       rsi
    db 048h,08Bh,035h,00Eh,000h,000h,000h ; T+0x15 mov        rsi, qword ptr [rip + 0xe] ; RIP target 0x2a
    db 048h,089h,070h,050h ; T+0x1C mov        qword ptr [rax + 0x50], rsi
    db 05Eh ; T+0x20 pop        rsi
END
