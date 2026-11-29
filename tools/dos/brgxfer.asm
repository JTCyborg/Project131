; Project131 live bidirectional bridge-aperture transfer diagnostic.
; PC writes a known pattern into bridge RAM, pauses for the Windows IPC
; client to read it and write the reverse pattern, then verifies that pattern.
; Build: nasm -f bin tools/dos/brgxfer.asm -o build/BRGXFER.COM
BITS 16
ORG 100h

IO_BASE equ 0300h
MEM_SEGMENT equ 0D000h
PC_OFFSET equ 05000h
SP_OFFSET equ 06000h
TEST_SIZE equ 16

start:
    push cs
    pop ds

    ; Verify bridge identity/version.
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

    ; Select bank zero and access the 64 KiB PC aperture at D000:0000.
    mov dx, IO_BASE + 9
    xor al, al
    out dx, al
    in al, dx
    or al, al
    jnz bank_error

    mov ax, MEM_SEGMENT
    mov es, ax
    mov di, PC_OFFSET
    xor bx, bx
.write_pc_pattern:
    mov ax, bx
    imul ax, ax, 13
    add al, 031h
    mov [es:di], al
    inc di
    inc bx
    cmp bx, TEST_SIZE
    jb .write_pc_pattern

    mov dx, written_message
    mov ah, 09h
    int 21h
    xor ah, ah
    int 16h

    ; Verify the pattern written by the Spectrum-side IPC client.
    mov di, SP_OFFSET
    xor bx, bx
.check_spectrum_pattern:
    mov ax, bx
    imul ax, ax, 7
    xor al, 0A7h
    cmp [es:di], al
    jne data_error
    inc di
    inc bx
    cmp bx, TEST_SIZE
    jb .check_spectrum_pattern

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
bank_error:
    mov dx, bank_message
    jmp print_error
data_error:
    mov dx, data_message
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
bank_message db 'Project131 bridge: cannot select bank zero.',13,10,'$'
data_message db 'Project131: Spectrum-to-PC transfer verification FAILED.',13,10,'$'
written_message db 'Project131: PC-to-Spectrum pattern written. Run PCEM_IPC_TEST --transfer-test in Windows, then press any key.',13,10,'$'
pass_message db 'Project131: bidirectional live bridge-aperture transfer PASS.',13,10,'$'
