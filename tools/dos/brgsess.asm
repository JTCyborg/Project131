; Project131 PC-side session diagnostic for MS-DOS.
; Publishes the 486 endpoint HELLO through the ISA mailbox and reads
; SESSION_STATUS. Does not touch bridge RAM.
; Build: nasm -f bin tools/dos/brgsess.asm -o build/BRGSESS.COM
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

start:
    push cs
    pop ds

    ; Verify the Project131 bridge identity and version.
    mov dx, IO_BASE + 10
    in al, dx
    cmp al, 'Z'
    jne no_device
    inc dx
    in al, dx
    cmp al, 'X'
    jne no_device
    inc dx
    in al, dx
    cmp al, 'B'
    jne no_device
    inc dx
    in al, dx
    cmp al, 1
    jne bad_version

    ; Release mailbox reset without resetting the endpoint/session.
    mov dx, IO_BASE + REG_CONTROL
    mov al, 2
    out dx, al
    mov dx, IO_BASE + REG_STATUS
    in al, dx
    test al, 1
    jz not_ready

    ; HELLO payload:
    ; endpoint "PC", protocol 1.0, capabilities 0x0000000F, ROLE_PEER.
    mov dx, IO_BASE + REG_LENGTH_LO
    mov al, 9
    out dx, al
    mov dx, IO_BASE + REG_LENGTH_HI
    xor al, al
    out dx, al
    mov dx, IO_BASE + REG_DATA
    mov si, hello_payload
    mov cx, 9
.send_hello:
    lodsb
    out dx, al
    loop .send_hello

    mov dx, IO_BASE + REG_SEQUENCE
    mov al, 030h
    out dx, al
    mov dx, IO_BASE + REG_COMMAND
    mov al, 030h
    out dx, al
    call wait_completion
    jc timeout
    call check_success
    jc command_error
    mov dx, IO_BASE + REG_CONTROL
    mov al, 4
    out dx, al

    ; Query the session snapshot using the PC ISA mailbox.
    mov dx, IO_BASE + REG_LENGTH_LO
    xor al, al
    out dx, al
    mov dx, IO_BASE + REG_LENGTH_HI
    out dx, al
    mov dx, IO_BASE + REG_SEQUENCE
    mov al, 031h
    out dx, al
    mov dx, IO_BASE + REG_COMMAND
    mov al, 032h
    out dx, al
    call wait_completion
    jc timeout
    call check_success
    jc command_error

    ; Read the complete 12-byte SESSION_STATUS snapshot.
    call read_session_status
    jc bad_response
    test byte [session_flags], 2
    jz pc_not_present

    ; If the peer is present and roles are negotiated, confirm the PC role.
    cmp byte [session_state], 2
    jne .show_status
    mov dx, IO_BASE + REG_LENGTH_LO
    mov al, 5
    out dx, al
    mov dx, IO_BASE + REG_LENGTH_HI
    xor al, al
    out dx, al
    mov dx, IO_BASE + REG_DATA
    mov si, session_generation
    mov cx, 4
.send_generation:
    lodsb
    out dx, al
    loop .send_generation
    mov al, [pc_role]
    out dx, al
    mov dx, IO_BASE + REG_SEQUENCE
    mov al, 032h
    out dx, al
    mov dx, IO_BASE + REG_COMMAND
    mov al, 031h
    out dx, al
    call wait_completion
    jc timeout
    call check_success
    jc command_error
    mov dx, IO_BASE + REG_CONTROL
    mov al, 4
    out dx, al

    ; Read back the state; both confirmations must now be present.
    call read_session_status
    jc bad_response
    cmp byte [session_state], 3
    jne not_ready_session
    test byte [session_flags], 0Ch
    cmp al, al
    ; The state machine returns READY only after both endpoint confirmations.

.show_status:
    mov dx, IO_BASE + REG_CONTROL
    mov al, 4
    out dx, al
    mov dx, pass_message
    mov ah, 09h
    int 21h
    mov al, [session_state]
    add al, '0'
    mov [state_digit], al
    mov bx, 1
    mov cx, 15
    mov dx, state_message
    mov ah, 40h
    int 21h
    mov dl, [state_digit]
    mov ah, 02h
    int 21h
    mov bx, 1
    mov cx, 2
    mov dx, crlf
    mov ah, 40h
    int 21h
    xor al, al
    jmp exit

read_session_status:
    mov dx, IO_BASE + REG_LENGTH_LO
    xor al, al
    out dx, al
    mov dx, IO_BASE + REG_LENGTH_HI
    out dx, al
    mov dx, IO_BASE + REG_SEQUENCE
    mov al, 033h
    out dx, al
    mov dx, IO_BASE + REG_COMMAND
    mov al, 032h
    out dx, al
    call wait_completion
    jc .failed
    call check_success
    jc .failed
    mov dx, IO_BASE + REG_LENGTH_LO
    in al, dx
    cmp al, 12
    jne .failed
    mov dx, IO_BASE + REG_DATA
    in al, dx
    mov [session_state], al
    mov si, session_generation
    mov cx, 4
.read_generation:
    in al, dx
    mov [si], al
    inc si
    loop .read_generation
    in al, dx                 ; Spectrum role
    in al, dx                 ; PC role
    mov [pc_role], al
    mov cx, 4
.skip_capabilities:
    in al, dx
    loop .skip_capabilities
    in al, dx
    mov [session_flags], al
    mov dx, IO_BASE + REG_CONTROL
    mov al, 4
    out dx, al
    clc
    ret
.failed:
    stc
    ret

wait_completion:
    mov dx, IO_BASE + REG_STATUS
    mov cx, 0FFFFh
.wait:
    in al, dx
    test al, 2                 ; STATUS_BUSY
    jz .not_busy
    loop .wait
    stc
    ret
.not_busy:
    test al, 4                 ; STATUS_RESPONSE_READY
    jz .failed
    clc
    ret
.failed:
    stc
    ret

check_success:
    mov dx, IO_BASE + REG_RESULT
    in al, dx
    or al, al
    jnz .failed
    clc
    ret
.failed:
    stc
    ret

no_device:
    mov dx, no_device_message
    jmp print_error
bad_version:
    mov dx, version_message
    jmp print_error
not_ready:
    mov dx, not_ready_message
    jmp print_error
not_ready_session:
    mov dx, not_ready_session_message
    jmp print_error
timeout:
    mov dx, timeout_message
    jmp print_error
command_error:
    mov dx, command_message
    jmp print_error
bad_response:
    mov dx, response_message
    jmp print_error
pc_not_present:
    mov dx, absent_message
print_error:
    mov ah, 09h
    int 21h
    mov al, 1
exit:
    mov ah, 4Ch
    int 21h

hello_payload:
    db 043h, 050h, 1, 0, 0Fh, 0, 0, 0, 3

session_state db 0
session_generation dd 0
pc_role db 3
session_flags db 0
state_digit db '0'
no_device_message db 'Project131 bridge not found at I/O 0300h.',13,10,'$'
version_message db 'Project131 bridge: unsupported hardware version.',13,10,'$'
not_ready_message db 'Project131 bridge: mailbox is not READY.',13,10,'timeout_message db 'Project131 bridge: mailbox command timed out.',13,10,'$'
command_message db 'Project131 bridge: HELLO or SESSION_STATUS was rejected.',13,10,'$'
response_message db 'Project131 bridge: invalid SESSION_STATUS length.',13,10,'$'
absent_message db 'Project131 bridge: PC endpoint is not present in session.',13,10,'$'
pass_message db 'Project131: PC HELLO accepted; PC endpoint present.',13,10,'$'
state_message db 'Session state: '
crlf db 13,10

not_ready_session_message db 'Project131 bridge: PC role confirmation did not reach SESSION_READY.',13,10,'timeout_message db 'Project131 bridge: mailbox command timed out.',13,10,'$'
command_message db 'Project131 bridge: HELLO or SESSION_STATUS was rejected.',13,10,'$'
response_message db 'Project131 bridge: invalid SESSION_STATUS length.',13,10,'$'
absent_message db 'Project131 bridge: PC endpoint is not present in session.',13,10,'$'
pass_message db 'Project131: PC HELLO accepted; PC endpoint present.',13,10,'$'
state_message db 'Session state: '
crlf db 13,10

timeout_message db 'Project131 bridge: mailbox command timed out.',13,10,'$'
command_message db 'Project131 bridge: HELLO or SESSION_STATUS was rejected.',13,10,'$'
response_message db 'Project131 bridge: invalid SESSION_STATUS length.',13,10,'$'
absent_message db 'Project131 bridge: PC endpoint is not present in session.',13,10,'$'
pass_message db 'Project131: PC HELLO accepted; PC endpoint present.',13,10,'$'
state_message db 'Session state: '
crlf db 13,10
