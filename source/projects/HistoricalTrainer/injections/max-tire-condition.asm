; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
max_tire_condition LABEL BYTE
    db 083h,03Dh,01Ah,000h,000h,000h,000h ; T+0x cmp        dword ptr [rip + 0x1a], 0 ; RIP target 0x21
    db 00Fh,084h,00Ah,000h,000h,000h ; T+0x7 je         0x17
    db 0C7h,087h,0FCh,003h,000h,000h,000h,000h,080h,03Fh ; T+0xD mov        dword ptr [rdi + 0x3fc], 0x3f800000
    db 0F3h,041h,00Fh,05Ch,0D3h ; T+0x17 subss      xmm2, xmm11
END
