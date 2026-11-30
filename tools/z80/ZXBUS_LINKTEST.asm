; Project131 continuous ATM710 <-> PCem ZXBus link test.
; TR-DOS image with Project137-style BOOT.B autostart.
; PCem DOS peer: build/ZXBLINK.COM (tools/dos/zxbus_linktest.asm).
        DEVICE ZXSPECTRUM128
        EMPTYTRD "ZXBUS_LINKTEST.TRD"
        ORG $8000
START:
        DI
        XOR A
        OUT (254),A
        LD A,2
        OUT (64),A
        XOR A
        OUT (73),A
        IN A,(74)
        CP 90
        JP NZ,FAIL_ID
        IN A,(75)
        CP 88
        JP NZ,FAIL_ID
        IN A,(76)
        CP 66
        JP NZ,FAIL_ID
        IN A,(77)
        CP 1
        JP NZ,FAIL_ID
        LD HL,MSG_START
        CALL PRINT

WAIT_SESSION:
        LD A,$32
        LD B,0
        LD HL,0
        CALL SEND_COMMAND
        JP C,FAIL_SESSION
        IN A,(71)
        LD (SESSION_STATE),A
        CALL ACK
        LD A,(SESSION_STATE)
        CP 3
        JP NZ,WAIT_SESSION
        LD HL,MSG_READY
        CALL PRINT
        XOR A
        LD (ITERATION),A

LINK_LOOP:
WAIT_PC_READY:
        LD A,$20
        LD B,4
        LD HL,READ_MARKER_PAYLOAD
        CALL SEND_COMMAND
        JP C,FAIL_READ
        IN A,(71)
        LD (MARKER),A
        CALL ACK
        LD A,(MARKER)
        OR A
        JR NZ,MARKER_NONZERO
        XOR A
        LD (ITERATION),A
        JP WAIT_PC_READY
MARKER_NONZERO:
        LD C,A
        LD A,(ITERATION)
        CP C
        JP Z,WAIT_PC_READY
        LD A,C
        LD (ITERATION),A

        LD A,$20
        LD B,4
        LD HL,READ_PC_PAYLOAD
        CALL SEND_COMMAND
        JP C,FAIL_READ
        LD HL,PC_PATTERN
        LD B,16
READ_PC_LOOP:
        IN A,(71)
        LD C,A
        LD A,(HL)
        LD D,A
        LD A,(ITERATION)
        ADD A,D
        CP C
        JP NZ,FAIL_DATA
        INC HL
        DJNZ READ_PC_LOOP
        CALL ACK

        LD HL,ATM_PATTERN
        LD DE,WRITE_ATM_PAYLOAD+4
        LD B,16
BUILD_ATM_LOOP:
        LD A,(HL)
        LD C,A
        LD A,(ITERATION)
        ADD A,C
        LD (DE),A
        INC HL
        INC DE
        DJNZ BUILD_ATM_LOOP
        LD A,$21
        LD B,20
        LD HL,WRITE_ATM_PAYLOAD
        CALL SEND_COMMAND
        JP C,FAIL_WRITE
        IN A,(71)
        CP 16
        JP NZ,FAIL_WRITE
        IN A,(71)
        OR A
        JP NZ,FAIL_WRITE
        CALL ACK

        LD A,(ITERATION)
        LD (WRITE_ACK_PAYLOAD+4),A
        LD A,$21
        LD B,5
        LD HL,WRITE_ACK_PAYLOAD
        CALL SEND_COMMAND
        JP C,FAIL_WRITE
        IN A,(71)
        CP 1
        JP NZ,FAIL_WRITE
        IN A,(71)
        OR A
        JP NZ,FAIL_WRITE
        CALL ACK

        ; Heartbeat via border colour: never print per-cycle characters.
        ; This keeps the Spectrum screen fixed during an unlimited run.
        LD A,(ITERATION)
        AND 1
        JR Z,HEARTBEAT_GREEN
        LD A,1
        JR HEARTBEAT_SET
HEARTBEAT_GREEN:
        LD A,4
HEARTBEAT_SET:
        OUT (254),A
        JP LINK_LOOP

; A=opcode, B=payload length, HL=payload.
SEND_COMMAND:
        LD (COMMAND_OPCODE),A
        LD A,B
        OUT (69),A
        XOR A
        OUT (70),A
        LD A,B
        OR A
        JR Z,SEND_DISPATCH
SEND_PAYLOAD:
        LD A,(HL)
        OUT (71),A
        INC HL
        DJNZ SEND_PAYLOAD
SEND_DISPATCH:
        LD A,(TX_SEQUENCE)
        OUT (68),A
        INC A
        LD (TX_SEQUENCE),A
        LD A,(COMMAND_OPCODE)
        OUT (66),A
        JP WAIT_RESPONSE

WAIT_RESPONSE:
        LD DE,$FFFF
WAIT_RESPONSE_LOOP:
        IN A,(65)
        LD (LAST_STATUS),A
        BIT 3,A
        JR NZ,WAIT_RESPONSE_BAD
        BIT 2,A
        JR NZ,WAIT_RESPONSE_READY
        DEC DE
        LD A,D
        OR E
        JR NZ,WAIT_RESPONSE_LOOP
        SCF
        RET
WAIT_RESPONSE_BAD:
        IN A,(67)
        LD (LAST_RESULT),A
        SCF
        RET
WAIT_RESPONSE_READY:
        IN A,(67)
        OR A
        RET Z
        LD (LAST_RESULT),A
        SCF
        RET
ACK:
        LD A,4
        OUT (64),A
        RET
PRINT:
        LD A,(HL)
        OR A
        RET Z
        RST $10
        INC HL
        JR PRINT

FAIL_ID:
        LD HL,MSG_ID_FAIL
        JP FAIL
FAIL_SESSION:
        LD HL,MSG_SESSION_FAIL
        JP FAIL
FAIL_READ:
        LD HL,MSG_READ_FAIL
        JP FAIL
FAIL_WRITE:
        LD HL,MSG_WRITE_FAIL
        JP FAIL
FAIL_DATA:
        CALL ACK
        LD HL,MSG_DATA_FAIL
FAIL:
        LD A,2
        OUT (254),A
        CALL PRINT
FAIL_HALT:
        JP FAIL_HALT

TX_SEQUENCE:        DB 1
ITERATION:          DB 1
MARKER:             DB 0
COMMAND_OPCODE:     DB 0
SESSION_STATE:      DB 0
LAST_STATUS:        DB 0
LAST_RESULT:        DB 0
READ_MARKER_PAYLOAD: DB $F0,$4F,1,0
READ_PC_PAYLOAD:     DB $00,$50,16,0
WRITE_ATM_PAYLOAD:   DB $00,$60,16,0
                     DS 16,0
WRITE_ACK_PAYLOAD:   DB $F1,$4F,1,0,0
PC_PATTERN: DB 49,62,75,88,101,114,127,140,153,166,179,192,205,218,231,244
ATM_PATTERN: DB 167,160,169,178,187,132,141,150,159,152,225,234,243,252,197,206
MSG_START:        DB 13,10,"PROJECT131 ATM LINK TEST",13,10,0
MSG_READY:        DB "SESSION_READY - LIVE TRANSFER RUNNING",13,10,0
MSG_ID_FAIL:      DB 13,10,"ZXBUS ID/VERSION FAIL",13,10,0
MSG_SESSION_FAIL: DB 13,10,"ZXBUS SESSION COMMAND FAIL",13,10,0
MSG_READ_FAIL:    DB 13,10,"ZXBUS BLOCK_READ FAIL",13,10,0
MSG_WRITE_FAIL:   DB 13,10,"ZXBUS BLOCK_WRITE FAIL",13,10,0
MSG_DATA_FAIL:    DB 13,10,"ZXBUS DATA VERIFY FAIL",13,10,0

        ASSERT $ <= $B000
ProgramEnd:

; Project137-style TR-DOS BASIC autostart.
        ORG     $B000
CLEAR       EQU $FD
LOAD        EQU $EF
REM         EQU $EA
RANDOMIZE   EQU $F9
USR         EQU $C0
OUT_CMD     EQU $DF

basic_loader:
        DB      0,10
        DW      l10_len
l10:    DB      OUT_CMD, "239", $0E, $00, $00, $EF, $00, $00, ",", "1", $0E, $00, $00, $01, $00, $00, ":", CLEAR, "32767", $0E, $00, $00, $7F, $FF, $00, $0D
l10_len EQU     $-l10

        DB      0,20
        DW      l20_len
l20:    DB      RANDOMIZE, USR, "15619", $0E, $00, $00
        DW      15619
        DB      0, $3A, REM, $3A, "LOAD ", 34, "ZXBUS_LT", 34, " CODE 32768", $0D
l20_len EQU     $-l20

        DB      0,30
        DW      l30_len
l30:    DB      RANDOMIZE, USR, "32768", $0E, $00, $00
        DW      32768
        DB      $0D
l30_len EQU     $-l30

        DB      $80
basic_loader_end:

        SAVETRD "ZXBUS_LINKTEST.TRD","boot.B",basic_loader,basic_loader_end-basic_loader,10
        SAVETRD "ZXBUS_LINKTEST.TRD","ZXBUS_LT.C",$8000,ProgramEnd-$8000
