; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
lap_timer_group LABEL BYTE
    db 083h,03Dh,06Bh,000h,000h,000h,001h ; T+0x cmp        dword ptr [rip + 0x6b], 1 ; RIP target 0x72
    db 00Fh,084h,012h,000h,000h,000h ; T+0x7 je         0x1f
    db 083h,03Dh,05Eh,000h,000h,000h,002h ; T+0xD cmp        dword ptr [rip + 0x5e], 2 ; RIP target 0x72
    db 00Fh,084h,01Eh,000h,000h,000h ; T+0x14 je         0x38
    db 0E9h,049h,000h,000h,000h ; T+0x1A jmp        0x68
    db 0C7h,005h,049h,000h,000h,000h,000h,000h,000h,000h ; T+0x1F mov        dword ptr [rip + 0x49], 0 ; RIP target 0x72
    db 081h,081h,020h,00Ch,000h,000h,0E0h,093h,004h,000h ; T+0x29 add        dword ptr [rcx + 0xc20], 0x493e0
    db 0E9h,030h,000h,000h,000h ; T+0x33 jmp        0x68
    db 0C7h,005h,030h,000h,000h,000h,000h,000h,000h,000h ; T+0x38 mov        dword ptr [rip + 0x30], 0 ; RIP target 0x72
    db 068h,000h,000h,020h,041h ; T+0x42 push       0x41200000
    db 0F3h,00Fh,010h,00Ch,024h ; T+0x47 movss      xmm1, dword ptr [rsp]
    db 048h,083h,0C4h,008h ; T+0x4C add        rsp, 8
    db 00Fh,02Fh,0C1h ; T+0x50 comiss     xmm0, xmm1
    db 00Fh,086h,00Fh,000h,000h,000h ; T+0x53 jbe        0x68
    db 081h,0A9h,020h,00Ch,000h,000h,0E0h,093h,004h,000h ; T+0x59 sub        dword ptr [rcx + 0xc20], 0x493e0
    db 0E9h,000h,000h,000h,000h ; T+0x63 jmp        0x68
    db 0F3h,00Fh,011h,047h,020h ; T+0x68 movss      dword ptr [rdi + 0x20], xmm0
END
