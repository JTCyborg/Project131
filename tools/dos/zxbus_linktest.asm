; Project131 continuous PCem DOS guest <-> ATM710 ZXBus link test.
BITS 16
ORG 100h
IO_BASE equ 0300h
REG_CONTROL equ 0
REG_STATUS equ 1
REG_COMMAND equ 2
REG_RESULT equ 3
REG_SEQUENCE equ 4
REG_LENGTH_LO equ 5
REG_LENGTH_HI equ 6
REG_DATA equ 7
APERTURE_SEG equ 0D000h
READY_OFF equ 04FF0h
ACK_OFF equ 04FF1h
PC_DATA_OFF equ 05000h
ATM_DATA_OFF equ 06000h

start:
    push cs
    pop ds
    push cs
    pop es
    call check_device
    jc device_error
    mov dx, IO_BASE + 9
    xor al, al
    out dx, al
    in al, dx
    or al, al
    jnz bank_error
    mov dx, IO_BASE + REG_CONTROL
    mov al, 2
    out dx, al
    mov dx, IO_BASE + REG_STATUS
    in al, dx
    test al, 1
    jz mailbox_error
    call send_hello
    jc hello_error
    mov dx, waiting_message
    call print

.wait_session:
    call read_session
    jc session_error
    cmp byte [session_state], 3
    je .session_ready
    cmp byte [session_state], 2
    jne .wait_for_peer
    test byte [session_buffer + 11], 8
    jnz .wait_for_peer
    call send_pc_confirm
    jc confirm_error
    jmp .wait_session

.wait_for_peer:
    call check_escape
    jc user_exit
    jmp .wait_session

.session_ready:
    mov dx, ready_message
    call print
    mov ax, APERTURE_SEG
    mov es, ax
    mov byte [iteration], 0
    mov byte [es:READY_OFF], 0
    mov byte [es:ACK_OFF], 0

main_loop:
    inc byte [iteration]
    jnz .sequence_ok
    mov byte [iteration], 1
.sequence_ok:
    xor bx, bx
    mov di, PC_DATA_OFF
    mov cx, 16
.write_pc:
    mov al, [pc_pattern + bx]
    add al, [iteration]
    mov [es:di], al
    inc bx
    inc di
    loop .write_pc
    mov al, [iteration]
    mov [es:READY_OFF], al

.wait_ack:
    mov al, [iteration]
    cmp [es:ACK_OFF], al
    je .got_ack
    call check_escape
    jc user_exit
    jmp .wait_ack

.got_ack:
    xor bx, bx
    mov di, ATM_DATA_OFF
    mov cx, 16
.check_atm:
    mov al, [atm_pattern + bx]
    add al, [iteration]
    cmp [es:di], al
    jne data_error
    inc bx
    inc di
    loop .check_atm
    inc word [pass_count]
    mov dx, dot_message
    call print
    call check_escape
    jnc main_loop

user_exit:
    mov dx, stop_message
    call print
    mov ax, 4C00h
    int 21h

check_device:
    mov dx, IO_BASE + 10
    in al, dx
    cmp al, 'Z'
    jne .bad
    inc dx
    in al, dx
    cmp al, 'X'
    jne .bad
    inc dx
    in al, dx
    cmp al, 'B'
    jne .bad
    inc dx
    in al, dx
    cmp al, 1
    jne .bad
    clc
    ret
.bad:
    stc
    ret

send_hello:
    mov si, hello_payload
    mov cx, 9
    mov al, 030h
    call send_command
    jc .bad
    call acknowledge
    clc
    ret
.bad:
    stc
    ret

read_session:
    xor si, si
    xor cx, cx
    mov al, 032h
    call send_command
    jc .bad
    mov dx, IO_BASE + REG_LENGTH_LO
    in al, dx
    cmp al, 12
    jne .bad_ack
    mov dx, IO_BASE + REG_DATA
    mov di, session_buffer
    mov cx, 12
.read:
    in al, dx
    stosb
    loop .read
    call acknowledge
    mov al, [session_buffer]
    mov [session_state], al
    clc
    ret
.bad_ack:
    call acknowledge
.bad:
    stc
    ret

send_pc_confirm:
    mov si, session_buffer + 1
    mov di, confirm_payload
    mov cx, 4
    rep movsb
    mov al, [session_buffer + 6]
    mov [confirm_payload + 4], al
    mov si, confirm_payload
    mov cx, 5
    mov al, 031h
    call send_command
    jc .bad
    call acknowledge
    clc
    ret
.bad:
    stc
    ret

; AL=opcode, DS:SI=payload, CX=payload length.
send_command:
    mov [command_opcode], al
    mov dx, IO_BASE + REG_LENGTH_LO
    mov al, cl
    out dx, al
    inc dx
    mov al, ch
    out dx, al
    mov dx, IO_BASE + REG_DATA
    jcxz .dispatch
.write_payload:
    lodsb
    out dx, al
    loop .write_payload
.dispatch:
    mov dx, IO_BASE + REG_SEQUENCE
    mov al, [tx_sequence]
    out dx, al
    inc byte [tx_sequence]
    mov dx, IO_BASE + REG_COMMAND
    mov al, [command_opcode]
    out dx, al
    call wait_completion
    jc .bad
    mov dx, IO_BASE + REG_RESULT
    in al, dx
    or al, al
    jnz .bad
    clc
    ret
.bad:
    stc
    ret

wait_completion:
    mov dx, IO_BASE + REG_STATUS
    mov cx, 0FFFFh
.wait:
    in al, dx
    test al, 2
    jz .not_busy
    loop .wait
    stc
    ret
.not_busy:
    test al, 8
    jnz .bad
    test al, 4
    jz .bad
    clc
    ret
.bad:
    stc
    ret

acknowledge:
    mov dx, IO_BASE + REG_CONTROL
    mov al, 4
    out dx, al
    ret

check_escape:
    mov ah, 01h
    int 16h
    jz .no_key
    xor ah, ah
    int 16h
    cmp al, 27
    jne .no_key
    stc
    ret
.no_key:
    clc
    ret

print:
    mov ah, 09h
    int 21h
    ret

device_error:
    mov dx, no_device_message
    jmp fatal
bank_error:
    mov dx, bank_message
    jmp fatal
mailbox_error:
    mov dx, mailbox_message
    jmp fatal
hello_error:
    mov dx, hello_message
    jmp fatal
session_error:
    mov dx, session_message
    jmp fatal
confirm_error:
    mov dx, confirm_message
    jmp fatal
data_error:
    mov dx, data_message
fatal:
    call print
    mov ax, 4C01h
    int 21h

hello_payload:
    db 043h,050h,1,0,0Fh,0,0,0,3
confirm_payload:
    times 5 db 0
session_buffer:
    times 12 db 0
command_opcode db 0
tx_sequence db 1
iteration db 0
pass_count dw 0
pc_pattern:
    db 49,62,75,88,101,114,127,140,153,166,179,192,205,218,231,244
atm_pattern:
    db 167,160,169,178,187,132,141,150,159,152,225,234,243,252,197,206
no_device_message db 'Project131: ISA ZXBus device/version not found.',13,10,'$'
bank_message db 'Project131: cannot select bridge aperture bank zero.',13,10,'$'
mailbox_message db 'Project131: PC mailbox is not READY.',13,10,'$'
hello_message db 'Project131: PC HELLO failed.',13,10,'$'
session_message db 'Project131: SESSION_STATUS failed.',13,10,'$'
confirm_message db 'Project131: PC ROLE_CONFIRM failed.',13,10,'$'
waiting_message db 'Project131: PC endpoint registered; waiting for ATM710.',13,10,' continuous transfer test running. ESC stops.',13,10,'$'
data_message db 13,10,'Project131: ATM-to-PC data verification FAILED.',13,10,'$'
dot_message db '.', '$'
stop_message db 13,10,'Project131: link test stopped by user.',13,10,'$'

ready_message db 'Project131: SESSION_READY; continuous transfer test running. ESC stops.',13,10,'$'
data_message db 13,10,'Project131: ATM-to-PC data verification FAILED.',13,10,'$'
dot_message db '.', '$'
stop_message db 13,10,'Project131: link test stopped by user.',13,10,'$'
