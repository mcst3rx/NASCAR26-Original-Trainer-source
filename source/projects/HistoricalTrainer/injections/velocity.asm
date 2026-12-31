; Byte-exact MASM data source for the remote instruction template.
; Mnemonics on each line are the recovered instructions, at T-relative offsets.
; The installer appends E9 rel32; following flag/value cells are zero-filled allocation.
; Velocity bytes 4..10 are replaced by T[9] bytes 1..7 at installation.
; No structure names or game object identity are asserted.
.const
velocity LABEL BYTE
    db 056h ; T+0x push       rsi
    db 048h,0BEh,01Ch,000h,000h,000h,000h,000h,000h,000h ; T+0x1 movabs     rsi, 0x1c
    db 083h,03Dh,04Ch,001h,000h,000h,001h ; T+0xB cmp        dword ptr [rip + 0x14c], 1 ; RIP target 0x15e
    db 00Fh,084h,02Ch,000h,000h,000h ; T+0x12 je         0x44
    db 083h,03Dh,043h,001h,000h,000h,001h ; T+0x18 cmp        dword ptr [rip + 0x143], 1 ; RIP target 0x162
    db 00Fh,084h,07Fh,000h,000h,000h ; T+0x1F je         0xa4
    db 083h,03Dh,03Ah,001h,000h,000h,001h ; T+0x25 cmp        dword ptr [rip + 0x13a], 1 ; RIP target 0x166
    db 00Fh,084h,0A8h,000h,000h,000h ; T+0x2C je         0xda
    db 083h,03Dh,031h,001h,000h,000h,001h ; T+0x32 cmp        dword ptr [rip + 0x131], 1 ; RIP target 0x16a
    db 00Fh,084h,0D1h,000h,000h,000h ; T+0x39 je         0x110
    db 0E9h,00Dh,001h,000h,000h ; T+0x3F jmp        0x151
    db 048h,039h,01Eh ; T+0x44 cmp        qword ptr [rsi], rbx
    db 00Fh,085h,004h,001h,000h,000h ; T+0x47 jne        0x151
    db 0F3h,00Fh,010h,083h,0ECh,000h,000h,000h ; T+0x4D movss      xmm0, dword ptr [rbx + 0xec]
    db 0F3h,00Fh,058h,083h,0ECh,000h,000h,000h ; T+0x55 addss      xmm0, dword ptr [rbx + 0xec]
    db 0F3h,00Fh,011h,083h,0ECh,000h,000h,000h ; T+0x5D movss      dword ptr [rbx + 0xec], xmm0
    db 0F3h,00Fh,010h,093h,0E8h,000h,000h,000h ; T+0x65 movss      xmm2, dword ptr [rbx + 0xe8]
    db 0F3h,00Fh,058h,093h,0E8h,000h,000h,000h ; T+0x6D addss      xmm2, dword ptr [rbx + 0xe8]
    db 0F3h,00Fh,011h,093h,0E8h,000h,000h,000h ; T+0x75 movss      dword ptr [rbx + 0xe8], xmm2
    db 0F3h,00Fh,010h,08Bh,0F0h,000h,000h,000h ; T+0x7D movss      xmm1, dword ptr [rbx + 0xf0]
    db 0F3h,00Fh,058h,08Bh,0F0h,000h,000h,000h ; T+0x85 addss      xmm1, dword ptr [rbx + 0xf0]
    db 0F3h,00Fh,011h,08Bh,0F0h,000h,000h,000h ; T+0x8D movss      dword ptr [rbx + 0xf0], xmm1
    db 0C7h,005h,0BFh,000h,000h,000h,000h,000h,000h,000h ; T+0x95 mov        dword ptr [rip + 0xbf], 0 ; RIP target 0x15e
    db 0E9h,0ADh,000h,000h,000h ; T+0x9F jmp        0x151
    db 048h,039h,01Eh ; T+0xA4 cmp        qword ptr [rsi], rbx
    db 00Fh,085h,0A4h,000h,000h,000h ; T+0xA7 jne        0x151
    db 0C7h,083h,0E8h,000h,000h,000h,000h,000h,000h,000h ; T+0xAD mov        dword ptr [rbx + 0xe8], 0
    db 0C7h,083h,0ECh,000h,000h,000h,000h,000h,000h,000h ; T+0xB7 mov        dword ptr [rbx + 0xec], 0
    db 0C7h,083h,0F0h,000h,000h,000h,000h,000h,000h,000h ; T+0xC1 mov        dword ptr [rbx + 0xf0], 0
    db 0C7h,005h,08Dh,000h,000h,000h,000h,000h,000h,000h ; T+0xCB mov        dword ptr [rip + 0x8d], 0 ; RIP target 0x162
    db 0E9h,077h,000h,000h,000h ; T+0xD5 jmp        0x151
    db 048h,039h,01Eh ; T+0xDA cmp        qword ptr [rsi], rbx
    db 00Fh,085h,06Eh,000h,000h,000h ; T+0xDD jne        0x151
    db 068h,000h,040h,01Ch,046h ; T+0xE3 push       0x461c4000
    db 0F3h,00Fh,010h,08Bh,0F0h,000h,000h,000h ; T+0xE8 movss      xmm1, dword ptr [rbx + 0xf0]
    db 0F3h,00Fh,058h,00Ch,024h ; T+0xF0 addss      xmm1, dword ptr [rsp]
    db 0F3h,00Fh,011h,08Bh,0F0h,000h,000h,000h ; T+0xF5 movss      dword ptr [rbx + 0xf0], xmm1
    db 048h,083h,0C4h,008h ; T+0xFD add        rsp, 8
    db 0C7h,005h,05Bh,000h,000h,000h,000h,000h,000h,000h ; T+0x101 mov        dword ptr [rip + 0x5b], 0 ; RIP target 0x166
    db 0E9h,041h,000h,000h,000h ; T+0x10B jmp        0x151
    db 048h,039h,00Eh ; T+0x110 cmp        qword ptr [rsi], rcx
    db 00Fh,084h,038h,000h,000h,000h ; T+0x113 je         0x151
    db 068h,0D7h,0A3h,080h,03Fh ; T+0x119 push       0x3f80a3d7
    db 0F3h,00Fh,010h,083h,0E8h,000h,000h,000h ; T+0x11E movss      xmm0, dword ptr [rbx + 0xe8]
    db 0F3h,00Fh,05Eh,004h,024h ; T+0x126 divss      xmm0, dword ptr [rsp]
    db 0F3h,00Fh,011h,083h,0E8h,000h,000h,000h ; T+0x12B movss      dword ptr [rbx + 0xe8], xmm0
    db 0F3h,00Fh,010h,093h,0ECh,000h,000h,000h ; T+0x133 movss      xmm2, dword ptr [rbx + 0xec]
    db 0F3h,00Fh,05Eh,014h,024h ; T+0x13B divss      xmm2, dword ptr [rsp]
    db 0F3h,00Fh,011h,093h,0ECh,000h,000h,000h ; T+0x140 movss      dword ptr [rbx + 0xec], xmm2
    db 048h,083h,0C4h,008h ; T+0x148 add        rsp, 8
    db 0E9h,000h,000h,000h,000h ; T+0x14C jmp        0x151
    db 05Eh ; T+0x151 pop        rsi
    db 00Fh,028h,0D3h ; T+0x152 movaps     xmm2, xmm3
    db 0F3h,00Fh,059h,0D3h ; T+0x155 mulss      xmm2, xmm3
END
