; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
edit_grip_rate LABEL BYTE
    db 083h,03Dh,020h,000h,000h,000h,000h ; T+0x cmp        dword ptr [rip + 0x20], 0 ; RIP target 0x27
    db 00Fh,084h,00Dh,000h,000h,000h ; T+0x7 je         0x1a
    db 0F3h,00Fh,059h,005h,016h,000h,000h,000h ; T+0xD mulss      xmm0, dword ptr [rip + 0x16] ; RIP target 0x2b
    db 0E9h,008h,000h,000h,000h ; T+0x15 jmp        0x22
    db 0F3h,00Fh,059h,087h,08Ch,003h,000h,000h ; T+0x1A mulss      xmm0, dword ptr [rdi + 0x38c]
END
