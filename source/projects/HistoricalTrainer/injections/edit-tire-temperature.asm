; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
edit_tire_temperature LABEL BYTE
    db 083h,03Dh,04Ch,000h,000h,000h,000h ; T+0x cmp        dword ptr [rip + 0x4c], 0 ; RIP target 0x53
    db 00Fh,084h,03Ch,000h,000h,000h ; T+0x7 je         0x49
    db 068h,050h,055h,0E5h,03Fh ; T+0xD push       0x3fe55550
    db 0F3h,00Fh,010h,005h,03Dh,000h,000h,000h ; T+0x12 movss      xmm0, dword ptr [rip + 0x3d] ; RIP target 0x57
    db 0F3h,00Fh,05Eh,004h,024h ; T+0x1A divss      xmm0, dword ptr [rsp]
    db 048h,083h,0C4h,008h ; T+0x1F add        rsp, 8
    db 068h,000h,000h,07Eh,043h ; T+0x23 push       0x437e0000
    db 0F3h,00Fh,058h,004h,024h ; T+0x28 addss      xmm0, dword ptr [rsp]
    db 0F3h,00Fh,011h,087h,044h,003h,000h,000h ; T+0x2D movss      dword ptr [rdi + 0x344], xmm0
    db 0F3h,00Fh,011h,087h,05Ch,003h,000h,000h ; T+0x35 movss      dword ptr [rdi + 0x35c], xmm0
    db 0F3h,00Fh,011h,087h,074h,003h,000h,000h ; T+0x3D movss      dword ptr [rdi + 0x374], xmm0
    db 048h,083h,0C4h,008h ; T+0x45 add        rsp, 8
    db 0F3h,041h,00Fh,058h,0FDh ; T+0x49 addss      xmm7, xmm13
END
