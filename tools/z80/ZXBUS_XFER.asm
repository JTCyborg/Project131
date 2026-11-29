; Project131 ATM710 ZXBus bidirectional transfer test
; Assemble: sjasmplus --raw=tools/z80/ZXBUS_XFER.bin tools/z80/ZXBUS_XFER.asm
; Normal launch: BOOT.B in ZXBUS_XFER.SCL loads ZXBUS_XF.C at 8000h and runs it.
; Manual fallback from TR-DOS: LOAD "ZXBUS_XF" CODE 32768 : RANDOMIZE USR 32768
        DEVICE ZXSPECTRUM48
        ORG 32768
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
        ld a,2
        out (254),a
        ld hl,MSG_READ
        call PRINT
        ld hl,MSG_WRITE
        call PRINT
        ld hl,MSG_DONE
        call PRINT
        ret
READ_ERROR:
        ld a,2
        out (64),a
        ld a,2
        out (254),a
        ld hl,MSG_READ_FAIL
        call PRINT
        ret
WRITE_ERROR:
        ld a,4
        out (64),a
        ld a,2
        out (254),a
        ld hl,MSG_WRITE_FAIL
        call PRINT
        ret
WAIT_RESPONSE:
        ld de,0xFFFF
WAIT_LOOP:
        in a,(65)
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
MSG_WRITE_FAIL:
        db 13,10,"SPECTRUM BLOCK_WRITE FAIL",13,10,0
        ASSERT $ <= 65536
