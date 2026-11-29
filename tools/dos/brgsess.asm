; Project131 PC-side session diagnostic for MS-DOS.
; Publishes PC HELLO through the ISA mailbox. If a peer is present,
; confirms the negotiated PC role. Does not touch bridge RAM.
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

    ; PC HELLO: endpoint ID 0x5043, protocol 1.0, caps 0x0F, ROLE_PEER.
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
    call acknowledge

    ; Read the shared session snapshot.
    call read_session_status
    jc bad_response
    test byte [session_flags], 2
    jz pc_not_present

    ; If both HELLO records exist, confirm the role assigned to PC.
    cmp byte [session_state], 2
    jne .check_ready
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
    call acknowledge

    call read_session_status
    jc bad_response

.check_ready:
    cmp byte [session_state], 3
    je .success
    cmp byte [session_state], 1
    je .waiting_peer
    cmp byte [session_state], 4
    je role_conflict
    jmp not_ready_session

.waiting_peer:
    mov dx, waiting_message
    mov ah, 09h
    int 21h
    mov al, 0
    jmp exit

.success:
    mov dx, ready_message
    mov ah, 09h
    int 21h
    mov al, 0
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
    jne .bad_length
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
    call acknowledge
    clc
    ret
.bad_length:
    call acknowledge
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

acknowledge:
    mov dx, IO_BASE + REG_CONTROL
    mov al, 4
    out dx, al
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
    jmp print_error
role_conflict:
    mov dx, conflict_message
    jmp print_error
not_ready_session:
    mov dx, session_error_message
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
no_device_message db 'Project131 bridge not found at I/O 0300h.',13,10,'$'
version_message db 'Project131 bridge: unsupported hardware version.',13,10,'$'
not_ready_message db 'Project131 bridge: mailbox is not READY.',13,10,'$'
timeout_message db 'Project131 bridge: mailbox command timed out.',13,10,'$'
command_message db 'Project131 bridge: HELLO or ROLE_CONFIRM was rejected.',13,10,'$'
response_message db 'Project131 bridge: invalid SESSION_STATUS response.',13,10,'$'
absent_message db 'Project131 bridge: PC endpoint is not present.',13,10,'$'
conflict_message db 'Project131 bridge: endpoint role conflict.',13,10,'$'
session_error_message db 'Project131 bridge: session did not reach SESSION_READY.',13,10,'$'
waiting_message db 'Project131: PC HELLO accepted; waiting for Spectrum endpoint.',13,10,'$'
ready_message db 'Project131: SESSION_READY; both endpoints confirmed.',13,10,'$'
