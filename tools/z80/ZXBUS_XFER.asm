; Project131 ATM710 ZXBus bidirectional transfer test
; Build: tools\\sjasmplus.exe --dirbol --lst=ZXBUS_XFER.lst --sym=ZXBUS_XFER.map tools\\z80\\ZXBUS_XFER.asm
; Project137-style TR-DOS image: BOOT.B autostarts ZXBUS_XF.C at 8000h.
; Manual fallback from TR-DOS: LOAD \"ZXBUS_XF\" CODE 32768 : RANDOMIZE USR 32768
        DEVICE ZXSPECTRUM128
        EMPTYTRD "ZXBUS_XFER.TRD"
        ORG $8000
START:
        xor a
        out (254),a
        ld a,2
        out (64),a
        xor a
        out (73),a
        ld a,1
        out (68),a
        ld a,4
        out (69),a
        xor a
        out (70),a
        xor a
        out (71),a
        ld a,0x50
        out (71),a
        ld a,16
        out (71),a
        xor a
        out (71),a
        ld a,0x20
        out (66),a
        call WAIT_RESPONSE
        jr c,READ_ERROR
        in a,(67)
        or a
        jr nz,READ_ERROR
        ld hl,EXPECTED_PC
        ld b,16
READ_COMPARE:
        in a,(71)
        cp (hl)
        jr nz,READ_ERROR
        inc hl
        djnz READ_COMPARE
        ld a,4
        out (64),a
        ld a,2
        out (68),a
        ld a,20
        out (69),a
        xor a
        out (70),a
        xor a
        out (71),a
        ld a,0x60
        out (71),a
        ld a,16
        out (71),a
        xor a
        out (71),a
        ld hl,EXPECTED_SPECTRUM
        ld b,16
WRITE_DATA:
        ld a,(hl)
        out (71),a
        inc hl
        djnz WRITE_DATA
        ld a,0x21
        out (66),a
        call WAIT_RESPONSE
        jr c,WRITE_ERROR
        in a,(67)
        or a
        jr nz,WRITE_ERROR
        ld a,4
        out (64),a
        ld a,4                 ; green = both transfers passed
        out (254),a
        ld hl,MSG_READ
        call PRINT
        ld hl,MSG_WRITE
        call PRINT
        ld hl,MSG_DONE
        call PRINT
SUCCESS_HALT:
        jr SUCCESS_HALT
READ_ERROR:
        in a,(67)
        ld (SAVED_RESULT),a
        ld a,2
        out (64),a
        ld a,2
        out (254),a
        ld hl,MSG_READ_FAIL
        call PRINT
        ld hl,MSG_STATUS
        call PRINT
        ld a,(SAVED_STATUS)
        call PRINT_HEX
        ld hl,MSG_RESULT
        call PRINT
        ld a,(SAVED_RESULT)
        call PRINT_HEX
READ_FAIL_HALT:
        jr READ_FAIL_HALT
WRITE_ERROR:
        ld a,4
        out (64),a
        ld a,2
        out (254),a
        ld hl,MSG_WRITE_FAIL
        call PRINT
WRITE_FAIL_HALT:
        jr WRITE_FAIL_HALT
WAIT_RESPONSE:
        ld de,0xFFFF
WAIT_LOOP:
        in a,(65)
        ld (SAVED_STATUS),a
        bit 3,a
        jr nz,WAIT_BAD
        bit 2,a
        jr nz,WAIT_READY
        dec de
        ld a,d
        or e
        jr nz,WAIT_LOOP
        scf
        ret
WAIT_BAD:
        scf
        ret
WAIT_READY:
        or a
        ret
PRINT:
        ld a,(hl)
        or a
        ret z
        rst 0x10
        inc hl
        jr PRINT
PRINT_HEX:
        push af
        rrca
        rrca
        rrca
        rrca
        and 0x0F
        call PRINT_NIBBLE
        pop af
        and 0x0F
        call PRINT_NIBBLE
        ret
PRINT_NIBBLE:
        cp 10
        jr c,PRINT_DIGIT
        add a,7
PRINT_DIGIT:
        add a,'0'
        rst 0x10
        ret
SAVED_STATUS:
        db 0
SAVED_RESULT:
        db 0
EXPECTED_PC:
        db 49,62,75,88,101,114,127,140,153,166,179,192,205,218,231,244
EXPECTED_SPECTRUM:
        db 167,160,169,178,187,132,141,150,159,152,225,234,243,252,197,206
MSG_READ:
        db 13,10,"SPECTRUM BLOCK_READ PASS",13,10,0
MSG_WRITE:
        db "SPECTRUM BLOCK_WRITE PASS",13,10,0
MSG_DONE:
        db "RETURN TO DOS: CONTINUE BRGXFER",13,10,0
MSG_READ_FAIL:
        db 13,10,"SPECTRUM BLOCK_READ FAIL",13,10,0
MSG_STATUS:
        db "STATUS=$",0
MSG_RESULT:
        db " RESULT=$",0
MSG_WRITE_FAIL:
        db 13,10,"SPECTRUM BLOCK_WRITE FAIL",13,10,0
        ASSERT $ <= 65536
ProgramEnd:

; =========================================================================
; TR-DOS BASIC loader — copied from Project137's proven SAVETRD method.
; =========================================================================
        ORG     $B000
CLEAR       EQU $FD
LOAD        EQU $EF
CODE        EQU $AF
REM         EQU $EA
RANDOMIZE   EQU $F9
USR         EQU $C0
OUT_CMD     EQU $DF
VAL         EQU $B0

basic_loader:
        DB      0,10
        DW      l10_len
l10:    DB      OUT_CMD, "239", $0E, $00, $00, $EF, $00, $00, ",", "1", $0E, $00, $00, $01, $00, $00, ":", CLEAR, "32767", $0E, $00, $00, $7F, $FF, $00, $0D
l10_len EQU     $-l10

        DB      0,20
        DW      l20_len
l20:    DB      RANDOMIZE, USR, "15619", $0E, $00, $00
        DW      15619
        DB      0, $3A, REM, $3A, "LOAD ", 34, "ZXBUS_XF", 34, " CODE 32768", $0D
l20_len EQU     $-l20

        DB      0,30
        DW      l30_len
l30:    DB      RANDOMIZE, USR, "32768", $0E, $00, $00
        DW      32768
        DB      $0D
l30_len EQU     $-l30

        DB      $80
basic_loader_end:

        SAVETRD "ZXBUS_XFER.TRD","boot.B",basic_loader,basic_loader_end-basic_loader,10
        SAVETRD "ZXBUS_XFER.TRD","ZXBUS_XF.C",$8000,ProgramEnd-$8000
