; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
car_condition_group LABEL BYTE
    db 083h,03Dh,093h,000h,000h,000h,000h ; T+0x cmp        dword ptr [rip + 0x93], 0 ; RIP target 0x9a
    db 00Fh,084h,028h,000h,000h,000h ; T+0x7 je         0x35
    db 0C7h,083h,0A0h,01Ch,000h,000h,000h,000h,000h,000h ; T+0xD mov        dword ptr [rbx + 0x1ca0], 0
    db 0C7h,083h,0A4h,01Ch,000h,000h,000h,000h,000h,000h ; T+0x17 mov        dword ptr [rbx + 0x1ca4], 0
    db 0C7h,083h,0A8h,01Ch,000h,000h,000h,000h,000h,000h ; T+0x21 mov        dword ptr [rbx + 0x1ca8], 0
    db 0C7h,083h,0ACh,01Ch,000h,000h,000h,000h,000h,000h ; T+0x2B mov        dword ptr [rbx + 0x1cac], 0
    db 083h,03Dh,062h,000h,000h,000h,000h ; T+0x35 cmp        dword ptr [rip + 0x62], 0 ; RIP target 0x9e
    db 00Fh,084h,014h,000h,000h,000h ; T+0x3C je         0x56
    db 0C7h,083h,09Ch,01Ch,000h,000h,000h,000h,000h,000h ; T+0x42 mov        dword ptr [rbx + 0x1c9c], 0
    db 0C7h,083h,084h,013h,000h,000h,000h,000h,000h,000h ; T+0x4C mov        dword ptr [rbx + 0x1384], 0
    db 083h,03Dh,045h,000h,000h,000h,000h ; T+0x56 cmp        dword ptr [rip + 0x45], 0 ; RIP target 0xa2
    db 00Fh,084h,00Ah,000h,000h,000h ; T+0x5D je         0x6d
    db 0C7h,083h,098h,01Ch,000h,000h,000h,000h,000h,000h ; T+0x63 mov        dword ptr [rbx + 0x1c98], 0
    db 083h,03Dh,032h,000h,000h,000h,000h ; T+0x6D cmp        dword ptr [rip + 0x32], 0 ; RIP target 0xa6
    db 00Fh,084h,014h,000h,000h,000h ; T+0x74 je         0x8e
    db 0C7h,083h,014h,013h,000h,000h,000h,000h,092h,043h ; T+0x7A mov        dword ptr [rbx + 0x1314], 0x43920000
    db 0C7h,083h,0ECh,013h,000h,000h,000h,000h,092h,043h ; T+0x84 mov        dword ptr [rbx + 0x13ec], 0x43920000
    db 00Fh,057h,0C0h ; T+0x8E xorps      xmm0, xmm0
    db 0F3h,00Fh,05Fh,0C8h ; T+0x91 maxss      xmm1, xmm0
END
