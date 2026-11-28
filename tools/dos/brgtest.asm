; Project131 ZXBus bridge diagnostic for MS-DOS.
; Build: nasm -f bin tools/dos/brgtest.asm -o build/BRGTEST.COM
BITS 16
ORG 100h
IO_BASE equ 0300h
MEM_SEGMENT equ 0D000h

start:
    push cs
    pop ds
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

    mov dx, IO_BASE + 2
    mov al, 2                  ; CONTROL_RELEASE
    out dx, al
    mov dx, IO_BASE + 1
    in al, dx
    test al, 1                 ; STATUS_READY
    jz not_ready

    mov ax, MEM_SEGMENT
    mov es, ax
    xor bx, bx                 ; bank 0..15
.next_bank:
    mov dx, IO_BASE + 9
    mov al, bl
    out dx, al
    in al, dx
    cmp al, bl
    jne bank_select_error

    xor di, di
    xor cx, cx                 ; CX=0 means 65536 LOOP iterations
.write_loop:
    mov ax, di
    xor al, bl
    mov [es:di], al
    inc di
    loop .write_loop

    xor di, di
    xor cx, cx
.read_loop:
    mov ax, di
    xor al, bl
    mov ah, [es:di]
    cmp ah, al
    jne memory_error
    inc di
    loop .read_loop

    inc bl
    cmp bl, 16
    jb .next_bank

    mov dx, IO_BASE + 9
    xor al, al
    out dx, al
    mov dx, pass_message
    mov ah, 09h
    int 21h
    xor al, al
    jmp exit

no_device:
    mov dx, no_device_message
    jmp print_error
bad_version:
    mov dx, version_message
    jmp print_error
not_ready:
    mov dx, not_ready_message
    jmp print_error
bank_select_error:
    mov dx, bank_message
    jmp print_error
memory_error:
    mov dx, memory_message
    jmp print_error
print_error:
    mov ah, 09h
    int 21h
    mov al, 1
exit:
    mov ah, 4Ch
    int 21h

no_device_message db 'Project131 bridge not found at I/O 0300h.',13,10,'$'
version_message db 'Project131 bridge: unsupported hardware version.',13,10,'$'
not_ready_message db 'Project131 bridge: device did not enter READY state.',13,10,'$'
bank_message db 'Project131 bridge: bank selector readback failed.',13,10,'$'
memory_message db 'Project131 bridge: 64 KiB bank memory verification failed.',13,10,'$'
pass_message db 'Project131 bridge: ID OK, READY, all 16 x 64 KiB banks PASS.',13,10,'$'
