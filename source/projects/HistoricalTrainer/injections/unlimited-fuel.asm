; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
unlimited_fuel LABEL BYTE
    db 083h,03Dh,022h,000h,000h,000h,000h ; T+0x cmp        dword ptr [rip + 0x22], 0 ; RIP target 0x29
    db 00Fh,084h,010h,000h,000h,000h ; T+0x7 je         0x1d
    db 0F3h,00Fh,010h,08Bh,07Ch,01Bh,000h,000h ; T+0xD movss      xmm1, dword ptr [rbx + 0x1b7c]
    db 0F3h,00Fh,011h,08Bh,0E8h,01Fh,000h,000h ; T+0x15 movss      dword ptr [rbx + 0x1fe8], xmm1
    db 0F3h,00Fh,05Eh,0C8h ; T+0x1D divss      xmm1, xmm0
    db 00Fh,028h,0C1h ; T+0x21 movaps     xmm0, xmm1
END
