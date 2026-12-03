; disassembled by Martin1 (backtozx@gmail.com)
; 2023 - 2026
;
; for licence and usage please ask author Miguel Guerreiro - lordcoxis (miguel@zxmail.org)
;
; for educational purposes only
;
; comments may contain errors
;

org	0000h

; ZX Spectrum 48K system variables
KSTATE		equ	$5C00
LAST_K		equ	$5C08
REPDEL		equ	$5C09
REPPER		equ	$5C0A
DEFADD		equ	$5C0B
K_DATA		equ	$5C0D
TVDATA		equ	$5C0E
STRMS		equ	$5C16
CHARS		equ	$5C36
RASP		equ	$5C38
PIP		equ	$5C39
ERR_NR		equ	$5C3A
FLAGS		equ	$5C3B
TV_FLAG 	equ	$5C3C
ERR_SP		equ	$5C3D
LIST_SP 	equ	$5C3F
MODE		equ	$5C41
NEWPPC		equ	$5C42
NSPPC		equ	$5C44
PPC		equ	$5C45
SUBPPC		equ	$5C47
BORDCR		equ	$5C48
E_PPC		equ	$5C49
VARS		equ	$5C4B
DEST		equ	$5C4D
CHANS		equ	$5C4F
CURCHL		equ	$5C51
PROG		equ	$5C53
NXTLIN		equ	$5C55
DATADD		equ	$5C57
E_LINE		equ	$5C59
K_CUR		equ	$5C5B
CH_ADD		equ	$5C5D
X_PTR		equ	$5C5F
WORKSP		equ	$5C61
STKBOT		equ	$5C63
STKEND		equ	$5C65
BREG		equ	$5C67
MEM		equ	$5C68
FLAGS2		equ	$5C6A
DF_SZ		equ	$5C6B
S_TOP		equ	$5C6C
OLDPPC		equ	$5C6E
OSPCC		equ	$5C70
FLAGX		equ	$5C71
STRLEN		equ	$5C72
T_ADDR		equ	$5C74
SEED		equ	$5C76
FRAMES		equ	$5C78
UDG		equ	$5C7B
COORDS		equ	$5C7D
P_POSN		equ	$5C7F
PR_CC		equ	$5C80
ECHO_E		equ	$5C82
DF_CC		equ	$5C84
DF_CCL		equ	$5C86
S_POSN		equ	$5C88
SPOSNL		equ	$5C8A
SCR_CT		equ	$5C8C
ATTR_P		equ	$5C8D
MASK_P		equ	$5C8E
ATTR_T		equ	$5C8F
MASK_T		equ	$5C90
P_FLAG		equ	$5C91
MEMBOT		equ	$5C92
NMIADD		equ	$5CB0
RAMTOP		equ	$5CB2
P_RAMT		equ	$5CB4



; External addresses
byte_201A	equ	$201A
unk_2201F	equ	$201F
unk_22014	equ	$2014
unk_22017	equ	$2017
unk_2201E	equ	$201E
unk_2202E	equ	$202E
unk_22030	equ	$2030
sub_2426	equ	$2426
loc_26E5	equ	$26E5
loc_26E9	equ	$26E9
sub_12686	equ	$2686
byte_24B4	equ	$24B4
loc_2686	equ	$2686
loc_2000	equ	$2000
sub_2499	equ	$2499
loc_2011	equ	$2011
loc_200E	equ	$200E
unk_2017	equ	$2017
loc_2014	equ	$2014
unk_3138	equ	$3138
unk_3000	equ	$3000
unk_305E	equ	$305E
unk_30DE	equ	$30DE
unk_337F	equ	$337F
unk_34DF	equ	$34DF
unk_318E	equ	$318E
unk_36B3	equ	$36B3
unk_3104	equ	$3104
DRVDATA 	equ	$2D00
sub_12652	equ	$2652
sub_12643	equ	$2643
loc_26A0	equ	$26A0
loc_26B0	equ	$26B0

; ---------------------------------------------------------------------------

; RAM data

; 2000	#100 partition 1 descriptor
; 2100	#100 partition 2 descriptor
; 2200	#100 partition 3 descriptor
; 2300	#100 partition 4 descriptor

; partition parameters iy+#nn (#2000/#2100/#2200/#2300)
; +#00 =#40 #40
; +#01 1 =#80 #81 partition code in format x2C00; +#00
; +#02 2 address of partition procedure table =x0DF6
; +#04 5 string FAT16/FAT32
;      4 for image: image size in sectors
;      1 for image: page number
; +#09
; +#0C 8 volume label
; +#14 4 current directory cluster
; +#18 4 sectors per partition
; +#1C 1 =#00/#01 FAT16/FAT32
; +#1D 2 number of boot sectors
; +#1F 4 FAT size in sectors
; +#23 2 offset to start of root directory
; +#25 1 cluster size
; +#26 4 first cluster of root directory
; +#2A 4 offset to start of data
; +#2E 4 first cluster of current directory???
; +#32
; +#33 1 attribute mask
; +#34 1 flags
;	0,=0/1 search path from root/from current directory
;	1,=0/1
;	2,=1 last FAT sector
;	7,=
; +#35 4 first free cluster number
; +#39 4 free cluster count from FS-Info
; +#3D 1 FS-Info present
; +#3E 4 data area size in clusters
; +#42 1 root directory size in sectors FAT16
;	 temporary: cluster size FAT32
; +#43 1 temporary: high byte of FAT32 pointer increment
;	 temporary: =#00/#01 FAT16
; +#44 1 cluster size code
; +#7F 1 offset to last character of path
; +#80 n

;------------------------------------------------------------------------------
; parameters ix+#nn
; 2400,#200
; +#00 1 device letter
; +#01 1 flags???
;	0,=1 for reading
;	1,=1 for writing
;	2,=0/1 read/write
;	3,=1 file size changed
;	4,=
;	5,=0/1 on read: work with previous/current page
;	6,=1 this is for ; +3DOS
;	7,=
; +#02 4 SecDir sector number of directory containing this file
; +#06 1	reverse record number in directory sector [1..16]
; +#07 4 FirstCls	first cluster of file/directory
; +#0B 4 Size	file/directory size in bytes
; +#0F 4 Offcet pointer in file/directory
;			copy of ; +#14
; +#13 1 LenCls sectors in directory cluster/root directory size for FAT16
; +#14 4 CurCls current file/directory cluster
; +#18 4 CurSec current file/directory sector number
; +#1C 2 address of directory entry descriptor in sector buffer
       ; +#1C =1 ???
       ; +#1D =0 root directory
; +#1E 1 copy of ; +#06
; +#1F 1 copy of ; +#13


;------------------------------------------------------------------------------
; 2600	ds	#200	;directory sector
; 2800	ds	#200	;FAT table buffer
; 2A00	ds	#200	;file sector buffer
; 2C00	ds	#80	;file path
; 2C80	ds	#80	;for temporary path saving
; 2D00	ds	#200	;partition B2B sector
			;#20 file descriptor
; 2F00
; 2D2B	db	0	;for empty volume label

; 2F00

; 3000	ESXDOS.SYS 


; 3C01	db	0	;file open mode
; 3C04	dw	0	;address of name mask
; 3C06	ds	8+3	;name in 8+3 format
; 3C11	dd	0	;FAT sector number in buffer ; 2800
; 3C15	dd	0	;temp: FAT sector number in buffer ; 2800
; 3C19	dw	0	;temp: address of FAT sector buffer
; 3C1B	dd	0	;temp: for temporary saving of current sector number
; 3C1F	dd	0	;temp: for temporary saving of first file cluster number
; 3C23	db	0	;temp: reverse record number in directory sector [1..16]
; 3C24
; 3C25	db	0	;current device code
; 3C26	db	0	;current device code (; 2D00+#00)
; 3C27	dd	0	;sector number in buffer ; 2A00
; 3C2B	db	0	;=#00 no changes in FAT table



; for each page
; 3D30	ret
; 3DEA	dw	0	;address for path restoration
; 3DEC	dw	0	;address of saved path

; 3DF9	db	#00	;page number
; 3DFB	dw	x0397
; 3DFD	ret


; 3E00	ds	#200	;FS-Info sector
; 3FFF	end

; ---------------------------------------------------------------------------

; enum PORTS
ZXMEMH: 	 equ 7Fh		; ZX128 memory mapping port (upper
					; byte)
MEMPAGE:	 equ 0E3h		; DIVMMC memory control register
					; bit7=CONMEM, bit6=MAPRAM, low bits select DivMMC RAM bank
SDCS:		 equ 0E7h		; SD card CS signal, SPI speed
SPI:		 equ 0EBh		; SD card SPI data
ZXOUT:		 equ 0FEh		; standard ZX output port 254
ZXIN:		 equ 0FEh		; standard ZX input port 254
NONZXMEM:	 equ 1FFDh		; +2A/+2B/+3 memory-control/paging port
ZXMEM:		 equ 7FFEh		; ZX128 ????
AYDATA: 	 equ 0BFFDh		; ZX128 sound chip data
AYSEL:		 equ 0FFFDh		; ZX128 sound chip register

; =============== S U B R O U T I N E =======================================

RST00:

		di			; disable int				; $0000 ; $F3

RST00_1:
		ld	sp, 5E00h	; entry point, set stack		; $0001 ; $31,$00,$5E
		jp	BOOT		; forward to booting code		; $0004 ; $C3,$01,$01

; ---------------------------------------------------------------------------

		db	0FFh		; dummy 				; $0007 ; $FF

; =============== S U B R O U T I N E =======================================

; DivMMC API call

RST08:					; CODE REF: OPENFILE+4 DEV_MMC+3
		jp	APICALL 	; API call				; $0008 ; $C3,$98,$09

; =============== S U B R O U T I N E =======================================

; DIVMMC entry point 0008

ENT0008:

		ld	hl, (CH_ADD)	; repeat instruction from ZX ROM as HL	; $000B ; $2A,$5D,$5C
					; contains bad value
					; anyway it is not needed as HL is
					; discarded immediately?????
		jr	ZX08		; no space for long "JUMP"		; $000E ; $18,$05

; =============== S U B R O U T I N E =======================================

RST10:					; CODE REF: RST00+1E2 RST00+204
					; ...
		jp	RST10A		; redirect to ZX ROM RTS10 pritning	; $0010 ; $C3,$56,$08
					; routine

; ---------------------------------------------------------------------------

		db	0FFh		; dummy 				; $0013 ; $FF
		db	0FFh							; $0014 ; $FF

; ---------------------------------------------------------------------------

ZX08:					; CODE REF: ENT0008+3
		jp	ZX08B		; 0008 entry point final redirection	; $0015 ; $C3,$E4,$0C

; =============== S U B R O U T I N E =======================================

RST18:					; CODE REF: NEXTCHAR SYNTAXZ ...
		jp	RST18A		; call to ZX ROM			; $0018 ; $C3,$CD,$0C

; ---------------------------------------------------------------------------

RST20A: 				; CODE REF: RST20+6
		jp	RST20B		; RST20 second redirection		; $001B ; $C3,$1D,$0C
		

; ---------------------------------------------------------------------------

		db	0FFh							; $001E ; $FF
RST38A: 	db	18h		; CODE REF: RST38			; $001F ; $18
					; invisible instruction JR 04Bh

; =============== S U B R O U T I N E =======================================

RST20:					; CODE REF: ZX08B+32 ROM:0D9C ...

		ld	hl, (CH_ADD)	; CH-ADD				; $0022 ; $5C
		ld	(X_PTR), hl	; copy to X-PTR 			; $0023 ; $22,$5F,$5C
		jr	RST20A		; redirect				; $0026 ; $18,$F3

; =============== S U B R O U T I N E =======================================

; procedure call, address saved at 3DEE

RST28:					; CODE REF: sub_1A68+1C ROM:1BDD

		push	hl		; save HL				; $0028 ; $E5

RST28A: 				; get address from ESX RAM
		ld	hl, (3DEEh)						; $0029 ; $2A,$EE,$3D
		ex	(sp), hl	; swap with HL				; $002C ; $E3

locret_2D:				; jump to that address
		ret								; $002D ; $C9

; ---------------------------------------------------------------------------

unk_2E: 	db	0FFh		; unused				; $002E ; $FF
unk_2F: 	db	0FFh							; $002F ; $FF

; =============== S U B R O U T I N E =======================================

RST30:					; CODE REF: ROM:02A9 PRN_DRV+1
					; ...
		jr	RST30A		; redirect				; $0030 ; $18,$54

; ---------------------------------------------------------------------------

TXT_BIN:	db	2Fh		; "BIN" directory			; $0037 ; $FF
		db	42h							; $0033 ; $42	; 'B'
		db	49h							; $0034 ; $49	; 'I'
		db	4Eh							; $0035 ; $4E	; 'N'
		db	2Fh							; $0036 ; $2F	; '/'
		db	0FFh							; $0037 ; $FF

; =============== S U B R O U T I N E =======================================

; RST38 hack
; from DIVMMC :
; 0038: JR 1Fh (18h, E5h)
; from ZX ROM :
; 0038: (ZX ROM) PUSH AF
; 0039: (DIVMMC) PUSH HL (E5h)

RST38:					; CODE REF: RAM001:26E4
		jr	RST38A		; redirect (DIVMMC)			; $0038 ; $18,$E5

; ---------------------------------------------------------------------------

		ld	hl, 39h 	; ZX ROM "INT38" routine		; $003A ; $21,$39,$00
		jp	JMP2ZX		; jump to ZX ROM to HL with original	; $003D ; $C3,$F4,$1F
					; HL restored

; ---------------------------------------------------------------------------

TXT_PLUS:	db	50h							; $0040 ; $50	; 'P'
		db	4Ch							; $0041 ; $4C	; 'L'
		db	55h							; $0042 ; $55	; 'U'
		db	53h							; $0043 ; $53	; 'S'
		db	33h							; $0044 ; $33	; '3'
		db	44h							; $0045 ; $44	; 'D'
		db	4Fh							; $0046 ; $4F	; 'O'
		db	53h							; $0047 ; $53	; 'S'
		db	1Ah							; $0048 ; $1A
		db	1							; $0049 ; $01
		db	0							; $004A ; $00

; =============== S U B R O U T I N E =======================================

; after maskable int from DIVMMC

RST38B:
		ei			; just finish interrupt
		ret			; end of INT38				; $004C ; $C9

; ---------------------------------------------------------------------------

TXT_SYS:	db	2Fh		; DATA REF: ADDSYSDIR+4 		; $004D ; $2F	; '/'
					; "SYS" directory or extension
TXT_SYS1:	db	53h		; DATA REF: BUILDUFN+3			; $004E ; $53	; 'S'
		db	59h							; $004F ; $59	; 'Y'
		db	53h							; $0050 ; $53	; 'S'
		db	0							; $0051 ; $00

; ---------------------------------------------------------------------------

		ret			; just RET				; $0052 ; $C9

; =============== S U B R O U T I N E =======================================

; copy null-terminated text

NAMECOPY:				; CODE REF: NAMECOPY+6
					; BUILDUFN:ADDEXT ...
		ld	a, (hl) 	; take one char 			; $0053 ; $7E
		and	a		; null? 				; $0054 ; $A7
		ret	z		; finish				; $0055 ; $C8
		ld	(de), a 	; copy to dest				; $0056 ; $12
		inc	hl		; inc pointers				; $0057 ; $23
		inc	de							; $0058 ; $13
		jr	NAMECOPY	; one more char to copy 		; $0059 ; $18,$F8

; =============== S U B R O U T I N E =======================================

; return to ZX ROM from NMI

EXIT:					; DATA REF: RST00+1C6

		ei								; $005B ; $FB
		push	af		; save ACC for a while			; $005C ; $F5
		ld	a, (2E7Bh)	; remap correct memory page		; $005D ; $3A,$7B,$2E

loc_60: 				; DIVMMC memory mapping port
		out	(MEMPAGE), a						; $0060 ; $D3,$E3
		pop	af							; $0062 ; $F1
		jp	RET2ZX		; return to ZX				; $0063 ; $C3,$FA,$1F

; ---------------------------------------------------------------------------

NMI:					; no NMI after remap to ESXDOS
		ret								; $0066 ; $C9

; =============== S U B R O U T I N E =======================================

NMIDOWN:

		nop								; $0067 ; $00
		ld	(3DF4h), hl	; store HL				; $0068 ; $22,$F4,$3D
		ld	hl, (3DF9h)	; mem ctrl reg				; $006B ; $2A,$F9,$3D
		ld	h, a							; $006E ; $67
		ld	a, 0		; map page 00				; $006F ; $3E,$00
		out	(MEMPAGE), a	; remap RAM				; $0071 ; $D3,$E3
		ld	(2E7Bh), hl						; $0073 ; $22,$7B,$2E
		ld	a, l		; remap RAM page back			; $0076 ; $7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0077 ; $D3,$E3
		ld	hl, (3DF4h)	; restore HL				; $0079 ; $2A,$F4,$3D

NMIDOWN1:				; map page 00 again
		ld	a, 0							; $007C ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $007E ; $D3,$E3
		ld	a, (2E7Ch)	; restore ACC				; $0080 ; $3A,$7C,$2E
		jp	byte_201A+4	; jump to RAM (ESX.SYS) 		; $0083 ; $C3,$1E,$20

; =============== S U B R O U T I N E =======================================

; read service code and jump to address associated with code

RST30A: 				; CODE REF: RST30
		ld	(3DF4h), hl	; store HL				; $0086 ; $22,$F4,$3D
		pop	hl		; get return address			; $0089 ; $E1
		inc	hl		; one byte forward			; $008A ; $23
		push	hl		; back to stack 			; $008B ; $E5
		dec	hl		; original ret address			; $008C ; $2B
		push	de		; save DE				; $008D ; $D5
		ld	d, 0		; byte after RST30 to DE		; $008E ; $16,$00
		ld	e, (hl) 	; use it as offset			; $0090 ; $5E
		ld	hl, TABLE	; call table				; $0091 ; $21,$B2,$05
		add	hl, de		; add offset				; $0094 ; $19
		add	hl, de		; twice 				; $0095 ; $19
		ld	e, (hl) 	; read addr from table			; $0096 ; $5E
		inc	hl		; two bytes				; $0097 ; $23
		ld	h, (hl) 	; to HL 				; $0098 ; $66
		ld	l, e							; $0099 ; $6B
		pop	de		; restore DE				; $009A ; $D1
		push	hl		; address to stack			; $009B ; $E5
		ld	hl, (3DF4h)	; restore HL				; $009C ; $2A,$F4,$3D
		ret			; jump to address			; $009F ; $C9

; ---------------------------------------------------------------------------

		db	0FFh		; dummy 				; $00A0 ; $FF

; ---------------------------------------------------------------------------

TXT_DIV:	db	13h		; DATA REF: RST00+197			; $00A1 ; $13
		db	1							; $00A2 ; $01
		db	17h							; $00A3 ; $17
		db	13h							; $00A4 ; $13
		db	1							; $00A5 ; $01
		db	13h							; $00A6 ; $13
		db	0							; $00A7 ; $00
		db	76h							; $00A8 ; $76	; 'v'
		db	30h							; $00A9 ; $30	; '0'
		db	2Eh							; $00AA ; $2E	; '.'
		db	38h							; $00AB ; $38	; '8'
		db	2Eh							; $00AC ; $2E	; '.'
		db	39h							; $00AD ; $39	; '9'
		db	2Dh							; $00AE ; $2D	; '-'
		db	44h							; $00AF ; $44	; 'D'
		db	69h							; $00B0 ; $69	; 'i'
		db	76h							; $00B1 ; $76	; 'v'
		db	4Dh							; $00B2 ; $4D	; 'M'
		db	4Dh							; $00B3 ; $4D	; 'M'
		db	43h							; $00B4 ; $43	; 'C'
		db	0Dh							; $00B5 ; $0D
		db	13h							; $00B6 ; $13
		db	1							; $00B7 ; $01
		db	17h							; $00B8 ; $17
		db	15h							; $00B9 ; $15
		db	1							; $00BA ; $01
		db	13h							; $00BB ; $13
		db	0							; $00BC ; $00
		db	7Fh							; $00BD ; $7F	; ''
TXT_YEARS:	db	20h		; DATA REF: RST00+19D			; $00BE ; $20	; ' '
		db	32h							; $00BF ; $32	; '2'
		db	30h							; $00C0 ; $30	; '0'
		db	30h							; $00C1 ; $30	; '0'
		db	35h							; $00C2 ; $35	; '5'
		db	2Dh							; $00C3 ; $2D	; '-'
		db	32h							; $00C4 ; $32	; '2'
		db	30h							; $00C5 ; $30	; '0'
		db	32h							; $00C6 ; $32	; '2'
		db	31h							; $00C7 ; $31	; '1'
		db	0Dh							; $00C8 ; $0D
		db	13h							; $00C9 ; $13
		db	1							; $00CA ; $01
		db	17h							; $00CB ; $17
		db	13h							; $00CC ; $13
		db	1							; $00CD ; $01
		db	13h							; $00CE ; $13
		db	0							; $00CF ; $00
		db	50h							; $00D0 ; $50	; 'P'
		db	61h							; $00D1 ; $61	; 'a'
		db	70h							; $00D2 ; $70	; 'p'
		db	61h							; $00D3 ; $61	; 'a'
		db	79h							; $00D4 ; $79	; 'y'
		db	61h							; $00D5 ; $61	; 'a'
		db	20h							; $00D6 ; $20	; ' '
		db	44h							; $00D7 ; $44	; 'D'
		db	65h							; $00D8 ; $65	; 'e'
		db	7Ah							; $00D9 ; $7A	; 'z'
		db	69h							; $00DA ; $69	; 'i'
		db	67h							; $00DB ; $67	; 'g'
		db	6Eh							; $00DC ; $6E	; 'n'
		db	0Dh							; $00DD ; $0D
		db	8Dh							; $00DE ; $8D

; =============== S U B R O U T I N E =======================================

INIT128:				; CODE REF: RST00+110 RAM001:23AC
		ld	bc, NONZXMEM	; non-ZX mapping port (russian clones)	; $00DF ; $01,$FD,$1F
		ld	a, 4		; page 04				; $00E2 ; $3E,$04
		out	(c), a		; remap 				; $00E4 ; $ED,$79
		ld	b, ZXMEMH	; ZX128 mapping port			; $00E6 ; $06,$7F
		ld	a, 10h		; set ROM1				; $00E8 ; $3E,$10
		out	(c), a		; remap 				; $00EA ; $ED,$79
		ret								; $00EC ; $C9

; =============== S U B R O U T I N E =======================================

; open system file (used for loading *.SYS files when booting

OPENFILE:				; CODE REF: LOAD_BETA LOAD_NMI
					; ...
		ld	a, 24h							; $00ED ; $3E,$24
		ld	b, 1							; $00EF ; $06,$01
		rst	08h							; $00F1 ; $CF
		db	9Ah		; open file				; $00F2 ; $9A
		ret								; $00F3 ; $C9

; =============== S U B R O U T I N E =======================================

; wait 3343*DE

WAIT:					; CODE REF: WAIT+7 RST00+255
		ld	b, 0FFh 	; B to max				; $00F4 ; $06,$FF

WAIT1:					; CODE REF: WAIT:WAIT1
		djnz	$		; short cycle				; $00F6 ; $10,$FE
		dec	de		; dec counter				; $00F8 ; $1B
		ld	a, d		; no more waiting?			; $00F9 ; $7A
		or	e							; $00FA ; $B3
		jr	nz, WAIT	; wait more				; $00FB ; $20,$F7
		ret								; $00FD ; $C9

; ---------------------------------------------------------------------------

		db	0		; dummy 				; $00FE ; $00
		db	5Ah							; $00FF ; $5A	; 'Z'
		db	3Dh							; $0100 ; $3D	; '='

; ---------------------------------------------------------------------------

BOOT:					; CODE REF: RST00+4
		ld	bc, 2A30h	; time const				; $0101 ; $01,$30,$2A
		xor	a		; CONMEM=0, MAPRAM=0, RAM page 0	; $0104 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0105 ; $D3,$E3

BOOT_WAIT:				; CODE REF: RST00+10E
		dec	bc		; dec counter				; $0107 ; $0B
		nop			; wait more				; $0108 ; $00
		nop			; nops are here to be same length as	; $0109 ; $00
					; for DIVIDE
		nop			; where are two "in a,(ATA_REG_DATA)"	; $010A ; $00
					; instr.
		nop								; $010B ; $00
		ld	a, b		; check counter 			; $010C ; $78
		or	c							; $010D ; $B1
		jr	nz, BOOT_WAIT	; wait much more			; $010E ; $20,$F7
		call	INIT128 	; initialize ZX128			; $0110 ; $CD,$DF,$00
		call	INITAY		; initialze sound chip			; $0113 ; $CD,$FF,$04
		ld	a, 0Fh							; $0116 ; $3E,$0F
		ld	(unk_2201F), a						; $0118 ; $32,$1F,$20
		ld	a, (2D42h)						; $011B ; $3A,$42,$2D
		cp	0AAh							; $011E ; $FE,$AA
		jr	nz, BOOT_INIT						; $0120 ; $20,$08
		ld	a, 7Fh							; $0122 ; $3E,$7F
		in	a, (0FEh)						; $0124 ; $DB,$FE
		rra								; $0126 ; $1F
		jp	c, BOOT_SKIP						; $0127 ; $DA,$62,$02

BOOT_INIT:				; CODE REF: RST00+120 RAM001:236F
		xor	a		; black border				; $012A ; $AF
		out	(ZXOUT), a	; standard ZX output port 254		; $012B ; $D3,$FE
		ld	hl, 5EFFh	; clear screen				; $012D ; $21,$FF,$5E
		ld	de, 5EFEh	; 4000 - 5EFF				; $0130 ; $11,$FE,$5E
		ld	bc, 1EFFh						; $0133 ; $01,$FF,$1E
		ld	(hl), a 						; $0136 ; $77
		lddr			; fill with zeros			; $0137 ; $ED,$B8
		ld	a, 4		; map page 04				; $0139 ; $3E,$04

BOOT_CLRMEM:				; CODE REF: RST00+159
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $013B ; $D3,$E3
		ld	hl, 2000h	; clear DIVMMC RAM			; $013D ; $21,$00,$20
		ld	de, 2001h						; $0140 ; $11,$01,$20
		ld	bc, 1FFFh						; $0143 ; $01,$FF,$1F
		ld	(hl), l 						; $0146 ; $75
		ldir			; fill with zeros			; $0147 ; $ED,$B0
		ld	(3DF9h), a	; save mempage number			; $0149 ; $32,$F9,$3D
		ld	hl, 3DFDh						; $014C ; $21,$FD,$3D
		ld	(hl), 0C9h	; insert RET instr.			; $014F ; $36,$C9
		ld	hl, 3D30h	; to 3DFD and 3D30			; $0151 ; $21,$30,$3D
		ld	(hl), 0C9h						; $0154 ; $36,$C9
		dec	a		; do the same				; $0156 ; $3D
		cp	0FFh		; with pages 00 - 03			; $0157 ; $FE,$FF
		jr	nz, BOOT_CLRMEM 					; $0159 ; $20,$E0
		ld	a, 4		; set page 04 again			; $015B ; $3E,$04
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $015D ; $D3,$E3
		ld	l, 0		; address 3D00				; $015F ; $2E,$00
		ld	a, (hl) 	; read byte				; $0161 ; $7E
		inc	(hl)		; change origin 			; $0162 ; $34
		cp	(hl)		; test if the same			; $0163 ; $BE
		jr	nz, BOOT_SET	; RAM page works! More than 32kB RAM	; $0164 ; $20,$02
		ld	l, 1Ch		; 32kB only				; $0166 ; $2E,$1C

BOOT_SET:				; CODE REF: RST00+164
		xor	a		; page 00				; $0168 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0169 ; $D3,$E3
		ld	a, l		; mem size				; $016B ; $7D
		ld	(2E93h), a	; save to ESX vars			; $016C ; $32,$93,$2E
		ld	a, 0AAh 	; flag					; $016F ; $3E,$AA
		ld	(2D42h), a						; $0171 ; $32,$42,$2D
		ld	hl, 9F4h						; $0174 ; $21,$F4,$09
		ld	(CHANS), hl						; $0177 ; $22,$4F,$5C
		ld	hl, 5C4Fh	; CHANS 				; $017A ; $21,$4F,$5C
		ld	(CURCHL), hl						; $017D ; $22,$51,$5C
		ld	a, 7		; color 				; $0180 ; $3E,$07
		ld	(ATTR_T), a						; $0182 ; $32,$8F,$5C
		ld	hl, 4000h	; top-left of screen area		; $0185 ; $21,$00,$40
		ld	(DF_CC), hl						; $0188 ; $22,$84,$5C
		ld	hl, 1821h	; column, line				; $018B ; $21,$21,$18
		ld	(S_POSN), hl						; $018E ; $22,$88,$5C
		ld	hl, 3C00h	; character set 			; $0191 ; $21,$00,$3C
		ld	(CHARS), hl						; $0194 ; $22,$36,$5C
		ld	hl, TXT_DIV	; DIV MMC label 			; $0197 ; $21,$A1,$00
		call	PRN_STRING						; $019A ; $CD,$A0,$0C
		ld	hl, TXT_YEARS	; 2005-2021				; $019D ; $21,$BE,$00
		call	PRN_STRING						; $01A0 ; $CD,$A0,$0C
		call	LOGO							; $01A3 ; $CD,$6B,$04
		call	INITPNTR						; $01A6 ; $CD,$2F,$03
		call	sub_3BA 						; $01A9 ; $CD,$BA,$03
		ld	hl, 2007h	; this call moves 4 bytes to RAM page	; $01AC ; $21,$07,$20
					; at (HL)
		call	COPY4		; LD A, ENOSYS + SCF + RET		; $01AF ; $CD,$89,$1B
		ld	(unk_22014), a						; $01B2 ; $32,$14,$20
		ld	hl, TXT_NOSYS	; "No system"				; $01B5 ; $21,$23,$08
		ld	(unk_22017), hl 					; $01B8 ; $22,$17,$20
		ld	a, 18h		; read only				; $01BB ; $3E,$18
		ld	(unk_2201E), a						; $01BD ; $32,$1E,$20
		ld	hl, 0C3F1h	; POP AF, JP nnnn			; $01C0 ; $21,$F1,$C3
		ld	(unk_2202E), hl 					; $01C3 ; $22,$2E,$20
		ld	hl, EXIT	; exit to ZX ROM			; $01C6 ; $21,$5B,$00
		ld	(unk_22030), hl 					; $01C9 ; $22,$30,$20
		ld	a, 0C9h 	; RET					; $01CC ; $3E,$C9
		ld	(2F00h), a						; $01CE ; $32,$00,$2F
		ld	hl, 0C937h	; SCF + RET				; $01D1 ; $21,$37,$C9
		ld	(sub_2426), hl						; $01D4 ; $22,$26,$24
		ld	(loc_26E5+2), hl					; $01D7 ; $22,$E7,$26
		ld	hl, TXT_DETCT	; "Detecting devices"			; $01DA ; $21,$5C,$1B
		call	PRN_NSTR						; $01DD ; $CD,$4F,$08
		ld	a, 0Dh		; new line				; $01E0 ; $3E,$0D
		rst	10h							; $01E2 ; $D7
		ld	a, 80h		; device 1				; $01E3 ; $3E,$80
		call	DEV_MMC 	; call API 80				; $01E5 ; $CD,$A1,$02
		ld	a, 88h		; device 2				; $01E8 ; $3E,$88
		call	DEV_MMC 	; call API 80				; $01EA ; $CD,$A1,$02
		ld	hl, TXT_MOUNT	; "Mounting devices"			; $01ED ; $21,$82,$06
		call	PRN_NSTR	; print string				; $01F0 ; $CD,$4F,$08
		call	GETDRVS 	; API 84 and API 98			; $01F3 ; $CD,$F1,$06
		ld	a, (2D01h)	; drive data, byte 1			; $01F6 ; $3A,$01,$2D
		ld	(2D46h), a						; $01F9 ; $32,$46,$2D
		ld	(2D4Ah), a						; $01FC ; $32,$4A,$2D
		call	DRIVES							; $01FF ; $CD,$31,$04
		ld	a, 0Dh		; new line				; $0202 ; $3E,$0D
		rst	10h		; print 				; $0204 ; $D7
		ld	hl, TXT_ESX	; "ESXDOS"				; $0205 ; $21,$C4,$06
		call	LOADING 	; "Loading"				; $0208 ; $CD,$7B,$02
		call	LOAD_ESX	; load to RAM				; $020B ; $CD,$DF,$02
		push	af							; $020E ; $F5
		call	STATUS		; "OK" or "ERROR"			; $020F ; $CD,$96,$02
		pop	af							; $0212 ; $F1
		jr	c, BOOT_ERR	; binary file not found, continue to	; $0213 ; $38,$55
					; BASIC
		call	loc_26E9						; $0215 ; $CD,$E9,$26
		ld	hl, 2700h						; $0218 ; $21,$00,$27
		call	COPY4							; $021B ; $CD,$89,$1B
		ld	hl, TXT_RTC	; "RTC" 				; $021E ; $21,$81,$05

loc_221:				; DATA REF: RAM001:2302w
		call	LOADING 	; print "loading..."			; $0221 ; $CD,$7B,$02
		call	LOAD_RTC	; load to RAM				; $0224 ; $CD,$85,$05
		call	STATUS		; "OK" or "ERROR"			; $0227 ; $CD,$96,$02
		ld	hl, TXT_NMI						; $022A ; $21,$E9,$06
		call	LOADING 	; print "loading..."			; $022D ; $CD,$7B,$02
		call	LOAD_NMI	; load NMI.SYS				; $0230 ; $CD,$CD,$02
		call	STATUS		; "OK" or "ERROR"			; $0233 ; $CD,$96,$02
		jr	nz, BOOT_START						; $0236 ; $20,$17
		ld	a, (2E93h)	; get RAM size				; $0238 ; $3A,$93,$2E
		and	a		; more than 32kB?			; $023B ; $A7
		jr	nz, BOOT_START	; not enough RAM			; $023C ; $20,$11
		ld	hl, TXT_BETA	; "BETADISK"				; $023E ; $21,$A9,$05
		call	LOADING 	; print "loading..."			; $0241 ; $CD,$7B,$02
		call	LOAD_BETA	; load BETADISK.SYS			; $0244 ; $CD,$BB,$02
		push	af							; $0247 ; $F5
		call	nc, CALL_BETA	; initialize if loaded successfully	; $0248 ; $D4,$D7,$03
		pop	af							; $024B ; $F1
		call	STATUS							; $024C ; $CD,$96,$02

BOOT_START:				; CODE REF: RST00+236 RST00+23C
		call	KBD_SPACE						; $024F ; $CD,$73,$02
		ld	de, 7D0h	; time const				; $0252 ; $11,$D0,$07
		call	WAIT		; wait					; $0255 ; $CD,$F4,$00
		call	sub_12686						; $0258 ; $CD,$86,$26
		and	1		; test result				; $025B ; $E6,$01
		call	nz, byte_24B4+1B8h					; $025D ; $C4,$6C,$26
		jr	BOOT_ERR						; $0260 ; $18,$08

; ---------------------------------------------------------------------------

BOOT_SKIP:				; CODE REF: RST00+127 RAM001:2374
		call	loc_2686						; $0262 ; $CD,$86,$26
		and	2							; $0265 ; $E6,$02
		call	nz, byte_24B4+1B8h					; $0267 ; $C4,$6C,$26

BOOT_ERR:				; CODE REF: RST00+213 RST00+260
		call	KBD_SPACE						; $026A ; $CD,$73,$02
		ld	hl, 1							; $026D ; $21,$01,$00
		jp	JUMP2ZX 						; $0270 ; $C3,$FB,$1F

; =============== S U B R O U T I N E =======================================

KBD_SPACE:				; CODE REF: RST00:BOOT_START
					; RST00:BOOT_ERR ...
		ld	a, 7Fh							; $0273 ; $3E,$7F
		in	a, (ZXIN)	; standard ZX input port 254		; $0275 ; $DB,$FE
		rra								; $0277 ; $1F
		ret	c							; $0278 ; $D8
		jr	KBD_SPACE						; $0279 ; $18,$F8

; =============== S U B R O U T I N E =======================================

LOADING:				; CODE REF: RST00+208
					; RST00:loc_221 ...
		ex	de, hl		; pointer to DE 			; $027B ; $EB
		ld	hl, TXT_LOADING ; print "LOADING"			; $027C ; $21,$E0,$06
		call	PRN_NSTR	; print 				; $027F ; $CD,$4F,$08
		ex	de, hl		; restore pointer			; $0282 ; $EB
		call	BUILDUFN	; create UFN				; $0283 ; $CD,$02,$03
		push	hl							; $0286 ; $E5
		ld	de, 5		; add five				; $0287 ; $11,$05,$00
		add	hl, de							; $028A ; $19
		call	PRN_NSTR	; print 				; $028B ; $CD,$4F,$08
		ld	hl, TXT_DOTS	; add dots "..."			; $028E ; $21,$ED,$06
		call	PRN_NSTR	; print 				; $0291 ; $CD,$4F,$08
		pop	hl							; $0294 ; $E1
		ret								; $0295 ; $C9

; =============== S U B R O U T I N E =======================================

STATUS: 				; CODE REF: RST00+20F RST00+227
					; ...
		ld	hl, TXT_OK	; "OK"					; $0296 ; $21,$D7,$06
		jr	nc, STATUS1						; $0299 ; $30,$03
		ld	hl, TXT_ERR	; "ERROR"				; $029B ; $21,$CB,$06

STATUS1:				; CODE REF: STATUS+3
		jp	PRN_NSTR						; $029E ; $C3,$4F,$08

; =============== S U B R O U T I N E =======================================

DEV_MMC:				; CODE REF: RST00+1E5 RST00+1EA
		ld	de, 2DF2h	; esxvars: filename			; $02A1 ; $11,$F2,$2D
		rst	08h		; API					; $02A4 ; $CF
		db	80h							; $02A5 ; $80
		ret	c		; error 				; $02A6 ; $D8
		and	0F8h							; $02A7 ; $E6,$F8
		rst	30h							; $02A9 ; $F7
		db	0Eh		; device name				; $02AA ; $0E
		ld	a, 3Ah		; ":"					; $02AA ; $0E,$3E
		rst	10h		; print 				; $02AD ; $D7
		ld	a, 20h		; " "					; $02AC ; $3A,$D7,$3E
		rst	10h		; print 				; $02B0 ; $D7
		ld	hl, 2DF2h						; $02B1 ; $21,$F2,$2D
		call	PRN_NSTR	; print null-terminated string		; $02B4 ; $CD,$4F,$08
		ld	a, 0Dh		; new line				; $02B7 ; $3E,$0D
		rst	10h		; print 				; $02B9 ; $D7
		ret								; $02BA ; $C9

; =============== S U B R O U T I N E =======================================

LOAD_BETA:				; CODE REF: RST00+244
		call	OPENFILE	; open file				; $02BB ; $CD,$ED,$00
		ret	c		; report error				; $02BE ; $D8
		push	af							; $02BF ; $F5
		ld	a, 3		; page 03				; $02C0 ; $3E,$03
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $02C2 ; $D3,$E3
		pop	af							; $02C4 ; $F1
		ld	hl, 2000h	; dest address				; $02C5 ; $21,$00,$20
		ld	bc, 1C00h	; length				; $02C8 ; $01,$00,$1C
		jr	LOAD_NMI1	; load file				; $02CB ; $18,$0A

; =============== S U B R O U T I N E =======================================

LOAD_NMI:				; CODE REF: RST00+230
		call	OPENFILE	; open file				; $02CD ; $CD,$ED,$00
		ret	c		; report error				; $02D0 ; $D8
		ld	hl, 2F00h	; file position in RAM			; $02D1 ; $21,$00,$2F
		ld	bc, 0E00h	; length				; $02D4 ; $01,$00,$0E

LOAD_NMI1:				; CODE REF: LOAD_BETA+10
					; LOAD_RTC+A
		ld	e, a							; $02D7 ; $5F
		push	de							; $02D8 ; $D5
		rst	08h		; API					; $02D9 ; $CF
		db	9Dh		; read file				; $02DA ; $9D
		pop	de							; $02DB ; $D1
		ld	a, e							; $02DC ; $7B
		jr	CLOSEFILE	; close file				; $02DD ; $18,$1C

; =============== S U B R O U T I N E =======================================

LOAD_ESX:				; CODE REF: RST00+20B
		call	OPENFILE	; open file				; $02DF ; $CD,$ED,$00
		ret	c		; report error				; $02E2 ; $D8
		push	af							; $02E3 ; $F5
		ld	hl, 2000h	; RAM segment				; $02E4 ; $21,$00,$20
		ld	bc, 7FBh	; 2043 bytes to page 00 		; $02E7 ; $01,$FB,$07
		rst	08h		; API					; $02EA ; $CF
		db	9Dh		; file read				; $02EB ; $9D
		ld	a, 1		; page 01				; $02EC ; $3E,$01
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $02EE ; $D3,$E3
		pop	af							; $02F0 ; $F1
		push	af							; $02F1 ; $F5
		ld	hl, 3000h	; RAM segment				; $02F2 ; $21,$00,$30
		ld	bc, 7FFh	; 2047 bytes				; $02F5 ; $01,$FF,$07
		rst	08h		; API					; $02F8 ; $CF
		db	9Dh		; file read				; $02F9 ; $9D
		pop	af							; $02FA ; $F1

CLOSEFILE:				; CODE REF: LOAD_NMI+10
		rst	08h		; API					; $02FB ; $CF
		db	9Bh		; close file				; $02FC ; $9B
		ld	a, 0		; page 00				; $02FD ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $02FF ; $D3,$E3
		ret								; $0301 ; $C9

; =============== S U B R O U T I N E =======================================

; create filename

BUILDUFN:				; CODE REF: LOADING+8
		call	ADDSYSDIR	; "/SYS/" + filename			; $0302 ; $CD,$18,$03
		ld	hl, TXT_SYS1	; point to "SYS" as extension		; $0305 ; $21,$4E,$00

ADDEXT: 				; CODE REF: sub_310+6
		call	NAMECOPY	; add extension 			; $0308 ; $CD,$53,$00
		ld	(de), a 	; add terminator (00)			; $030B ; $12
		ld	hl, 2DCEh	; point to UFN				; $030C ; $21,$CE,$2D
		ret								; $030F ; $C9

; =============== S U B R O U T I N E =======================================

sub_310:				; CODE REF: sub_2426+E
		call	ADDSYSDIR	; UFN					; $0310 ; $CD,$18,$03
		ld	hl, 201Bh						; $0313 ; $21,$1B,$20
		jr	ADDEXT		; copy extension			; $0316 ; $18,$F0

; =============== S U B R O U T I N E =======================================

; combine dirname with filename and ext

ADDSYSDIR:				; CODE REF: BUILDUFN sub_310
		push	hl		; store name pointer			; $0318 ; $E5
		ld	de, 2DCEh	; space for filename			; $0319 ; $11,$CE,$2D
		ld	hl, TXT_SYS	; "/SYS"				; $031C ; $21,$4D,$00
		call	NAMECOPY	; copy to dest				; $031F ; $CD,$53,$00
		ld	a, 2Fh		; add slash				; $0322 ; $3E,$2F
		ld	(de), a 						; $0324 ; $12
		inc	de		; next byte				; $0325 ; $13
		pop	hl		; restore name pointer			; $0326 ; $E1
		call	NAMECOPY	; copy name				; $0327 ; $CD,$53,$00
		ld	a, 2Eh		; add dot				; $032A ; $3E,$2E
		ld	(de), a 						; $032C ; $12
		inc	de		; next byte (ext)			; $032D ; $13
		ret								; $032E ; $C9

; =============== S U B R O U T I N E =======================================

; insert pointer to SD init routine

INITPNTR:				; CODE REF: RST00+1A6
		ld	hl, 2D24h						; $032F ; $21,$24,$2D
		ld	de, 1CF0h						; $0332 ; $11,$F0,$1C
		ld	(hl), e 						; $0335 ; $73
		inc	hl							; $0336 ; $23
		ld	(hl), d 						; $0337 ; $72
		inc	hl							; $0338 ; $23
		ld	de, 2617h						; $0339 ; $11,$17,$26
		ld	(hl), e 						; $033C ; $73
		inc	hl							; $033D ; $23
		ld	(hl), d 						; $033E ; $72
		inc	hl							; $033F ; $23
		ret								; $0340 ; $C9

; =============== S U B R O U T I N E =======================================

DEV_ADD:				; CODE REF: SD_ADDDEV
		ld	c, a		; save ACC				; $0341 ; $4F
		ld	a, (2D47h)	; device count				; $0342 ; $3A,$47,$2D
		cp	6		; only six possible			; $0345 ; $FE,$06
		scf			; no room for more than six		; $0347 ; $37
		ret	z		; return with CF set			; $0348 ; $C8
		ld	hl, 2C00h	; device handlers			; $0349 ; $21,$00,$2C

DEV_ADD1:				; CODE REF: DEV_ADD+13
		ld	a, (hl) 	; read byte				; $034C ; $7E
		and	a		; zero? 				; $034D ; $A7
		jr	z, DEV_ADD2	; zero found				; $034E ; $28,$06
		ld	a, 28h		; 40bytes higher			; $0350 ; $3E,$28
		add	a, l		; add 40 to pointer			; $0352 ; $85
		ld	l, a							; $0353 ; $6F
		jr	DEV_ADD1	; read next receord			; $0354 ; $18,$F6

; ---------------------------------------------------------------------------

DEV_ADD2:				; CODE REF: DEV_ADD+D
		ld	(hl), c 	; device ID				; $0356 ; $71
		push	hl		; IY points to devdata			; $0357 ; $E5
		pop	iy							; $0358 ; $FD,$E1
		ld	hl, 2D47h	; pointer to DEVCOUNT			; $035A ; $21,$47,$2D
		inc	(hl)		; one more device			; $035D ; $34
		ret								; $035E ; $C9

; =============== S U B R O U T I N E =======================================

; close device, free device handler

DEV_REM:				; CODE REF: FILEMAP+1B
		call	DEV_SRCH	; search devdata			; $035F ; $CD,$76,$03
		ret	c		; no such device			; $0362 ; $D8
		xor	a		; zero					; $0363 ; $AF
		ld	(hl), a 	; set device handler as free		; $0364 ; $77
		ld	hl, 2D47h	; one less device			; $0365 ; $21,$47,$2D
		dec	(hl)							; $0368 ; $35
		or	a		; flag "successful"			; $0369 ; $B7
		ret								; $036A ; $C9

; =============== S U B R O U T I N E =======================================

; device data pointer to IY
; A: device

DEV_PNTR:				; CODE REF: SWAPREG+8 DISKINFO+4
		push	hl							; $036B ; $E5
		push	bc							; $036C ; $C5
		call	DEV_SRCH						; $036D ; $CD,$76,$03
		push	hl							; $0370 ; $E5
		pop	iy							; $0371 ; $FD,$E1
		pop	bc							; $0373 ; $C1
		pop	hl							; $0374 ; $E1
		ret								; $0375 ; $C9

; =============== S U B R O U T I N E =======================================

; get device data
; devdata are stored from 2C00, 40 bytes per each device
; first byte is deviceID
; A: device

DEV_SRCH:				; CODE REF: DEV_REM DEV_PNTR+2
					; ...
		ld	c, a		; save ACC				; $0376 ; $4F
		ld	b, 6		; max six devices			; $0377 ; $06,$06
		ld	hl, 2C00h	; device table pointer			; $0379 ; $21,$00,$2C

DEV_SRCH1:				; CODE REF: DEV_SRCH+10
		ld	a, (hl) 	; read first byte			; $037C ; $7E
		xor	c		; device wanted?			; $037D ; $A9
		and	0F8h		; clear partition index 		; $037E ; $E6,$F8
		jr	z, DEV_SRCH2	; device found				; $0380 ; $28,$08
		ld	a, 28h		; next device				; $0382 ; $3E,$28
		add	a, l		; pointer				; $0384 ; $85
		ld	l, a							; $0385 ; $6F
		djnz	DEV_SRCH1	; try next record			; $0386 ; $10,$F4
		scf			; no such device			; $0388 ; $37
		ret								; $0389 ; $C9

; ---------------------------------------------------------------------------

DEV_SRCH2:				; CODE REF: DEV_SRCH+A
		ld	a, (hl) 	; first byte again			; $038A ; $7E
		cp	c		; device wanted?			; $038B ; $B9
		ret	c		; not match, error			; $038C ; $D8
		ld	a, c		; create partitionID			; $038D ; $79
		and	7		; (lowest 3 bits)			; $038E ; $E6,$07
		ret								; $0390 ; $C9

; =============== S U B R O U T I N E =======================================

JUMP3DFB:				; CODE REF: sub_422+9 FSOPER+30
		push	hl		; save HL				; $0391 ; $E5
		ld	hl, (3DFBh)	; read jump address			; $0392 ; $2A,$FB,$3D
		ex	(sp), hl	; move to stack, restore HL		; $0395 ; $E3
		ret			; jump					; $0396 ; $C9

; ---------------------------------------------------------------------------

; get partition descriptor and newfile addresses

		push	de							; $0397 ; $D5
		push	hl							; $0398 ; $E5
		ld	a, iyl							; $0399 ; $FD,$7D
		ld	ixl, a							; $039B ; $DD,$6F
		ld	de, 2400h						; $039D ; $11,$00,$24
		ld	h, 0							; $03A0 ; $26,$00
		ld	a, ixh							; $03A2 ; $DD,$7C
		add	a, a		; multiply by 32			; $03A4 ; $87
		add	a, a							; $03A5 ; $87
		add	a, a							; $03A6 ; $87
		add	a, a							; $03A7 ; $87
		add	a, a							; $03A8 ; $87
		ld	l, a							; $03A9 ; $6F
		rl	h		; adjust H				; $03AA ; $CB,$14
		add	hl, de							; $03AC ; $19
		ld	a, iyh							; $03AD ; $FD,$7C
		call	MATCH							; $03AF ; $CD,$E7,$03
		ld	a, ixl							; $03B2 ; $DD,$7D
		push	hl							; $03B4 ; $E5
		pop	ix							; $03B5 ; $DD,$E1
		pop	hl							; $03B7 ; $E1
		pop	de							; $03B8 ; $D1
		ret								; $03B9 ; $C9

; =============== S U B R O U T I N E =======================================

;set SD driver procedure-table address

sub_3BA:				; CODE REF: RST00+1A9
		ld	hl, 2D2Ah						; $03BA ; $21,$2A,$2D
		ld	de, 0DF6h						; $03BD ; $11,$F6,$0D
		ld	bc, 397h						; $03C0 ; $01,$97,$03
		ld	a, 1		; LD BC, 0DF6h				; $03C3 ; $3E,$01
		ld	(hl), a 						; $03C5 ; $77
		inc	hl							; $03C6 ; $23
		ld	(hl), e 						; $03C7 ; $73
		inc	hl							; $03C8 ; $23
		ld	(hl), d 						; $03C9 ; $72
		inc	hl							; $03CA ; $23
		ld	(hl), 0FFh	; RST38 				; $03CB ; $36,$FF
		out	(MEMPAGE), a	; map page 01				; $03CD ; $D3,$E3
		ld	(3DFBh), bc	; save address				; $03CF ; $ED,$43,$FB,$3D
		xor	a		; map page 00				; $03D3 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $03D4 ; $D3,$E3
		ret								; $03D6 ; $C9

; =============== S U B R O U T I N E =======================================

; initialze BETADISK

CALL_BETA:				; CODE REF: RST00+248
		nop								; $03D7 ; $00
		nop								; $03D8 ; $00
		nop								; $03D9 ; $00
		nop								; $03DA ; $00
		nop								; $03DB ; $00
		ld	a, 3		; page 03				; $03DC ; $3E,$03
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $03DE ; $D3,$E3
		call	loc_2000	; call to BETADISK init routine 	; $03E0 ; $CD,$00,$20
		xor	a		; remap page 00 back			; $03E3 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $03E4 ; $D3,$E3
		ret								; $03E6 ; $C9

; =============== S U B R O U T I N E =======================================

; search partition descriptor
; check if value match with one stored at 2000, 2100, 2200, 2300

MATCH:					; CODE REF: ROM:03AF
		push	bc		; save BC				; $03E7 ; $C5
		ld	iy, 2000h	; first address to check		; $03E8 ; $FD,$21,$00,$20
		ld	b, 4		; 4 tries				; $03EC ; $06,$04

MATCH1: 				; CODE REF: MATCH+E
		cp	(iy+0)		; check byte				; $03EE ; $FD,$BE,$00
		jr	z, MATCH2	; match!				; $03F1 ; $28,$07
		inc	iyh		; try another address (+100h)		; $03F3 ; $FD,$24
		djnz	MATCH1		; repeat				; $03F5 ; $10,$F7
		pop	bc		; restore BC				; $03F7 ; $C1
		scf			; no one match, error			; $03F8 ; $37
		ret								; $03F9 ; $C9

; ---------------------------------------------------------------------------

MATCH2: 				; CODE REF: MATCH+A
		or	a		; match, flag OK			; $03FA ; $B7
		pop	bc		; restore BC				; $03FB ; $C1
		ret								; $03FC ; $C9

; =============== S U B R O U T I N E =======================================

; initialize devices

sub_3FD:				; CODE REF: MOUNT+39
		ld	b, a							; $03FD ; $47
		ld	hl, 2D2Ah						; $03FE ; $21,$2A,$2D

loc_401:				; CODE REF: sub_3FD+1F
		call	FREEHNDL	; is any file handle available? 	; $0401 ; $CD,$E7,$04
		ld	ixh, a		; save free file handle 		; $0404 ; $DD,$67
		ld	a, (hl) 						; $0406 ; $7E
		cp	0FFh							; $0407 ; $FE,$FF
		jr	z, FS_UNKNOWN	; unknown filesystem			; $0409 ; $28,$13
		ld	e, a							; $040B ; $5F
		push	de							; $040C ; $D5
		inc	hl							; $040D ; $23
		ld	e, (hl) 						; $040E ; $5E
		inc	hl							; $040F ; $23
		ld	d, (hl) 						; $0410 ; $56
		inc	hl							; $0411 ; $23
		push	hl							; $0412 ; $E5
		push	bc							; $0413 ; $C5
		call	sub_422 						; $0414 ; $CD,$22,$04
		pop	bc							; $0417 ; $C1
		pop	hl							; $0418 ; $E1
		pop	ix							; $0419 ; $DD,$E1
		ret	nc							; $041B ; $D0
		jr	loc_401 						; $041C ; $18,$E3

; ---------------------------------------------------------------------------

FS_UNKNOWN:				; CODE REF: sub_3FD+C
		ld	a, 1Eh		; "unknown filesystem"			; $041E ; $3E,$1E
		scf			; error flag				; $0420 ; $37
		ret								; $0421 ; $C9

; =============== S U B R O U T I N E =======================================

; call driver procedure

sub_422:				; CODE REF: sub_3FD+17
		push	hl							; $0422 ; $E5
		push	hl							; $0423 ; $E5
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0424 ; $D3,$E3
		ld	(3DF8h), a						; $0426 ; $32,$F8,$3D
		ld	h, d							; $0429 ; $62
		ld	l, e							; $042A ; $6B
		call	JUMP3DFB						; $042B ; $CD,$91,$03
		jp	FSOPER3 						; $042E ; $C3,$6C,$0B

; =============== S U B R O U T I N E =======================================

; print information about all devices

DRIVES: 				; CODE REF: RST00+1FF
		ld	hl, 2DF2h						; $0431 ; $21,$F2,$2D
		push	hl							; $0434 ; $E5
		rst	08h		; API					; $0435 ; $CF
		db	8Ah		; get drives				; $0436 ; $8A
		pop	hl							; $0437 ; $E1
		ld	b, a		; number of drives			; $0438 ; $47
		and	a		; no drive?				; $0439 ; $A7
		ret	z		; ret if no one 			; $043A ; $C8

DRIVES1:				; CODE REF: DRIVES+F
		push	bc		; save drive counter			; $043B ; $C5
		call	PRN_DRV 	; print drive info			; $043C ; $CD,$43,$04
		pop	bc							; $043F ; $C1
		djnz	DRIVES1 	; for every drive			; $0440 ; $10,$F9
		ret								; $0442 ; $C9

; =============== S U B R O U T I N E =======================================

; print information about one device

PRN_DRV:				; CODE REF: DRIVES+B
		ld	a, (hl) 	; drive ID				; $0443 ; $7E
		rst	30h		; service call				; $0444 ; $F7
		db	9		; print drive name			; $0445 ; $09
		ld	a, 20h		; " "					; $0446 ; $3E,$20
		rst	10h		; print 				; $0448 ; $D7
		inc	hl		; skip 3 bytes				; $0449 ; $23
		inc	hl							; $044A ; $23
		inc	hl							; $044B ; $23
		rst	30h		; service call				; $044C ; $F7
		db	1		; read BCDE				; $044C ; $F7
		push	bc		; save capacity
		push	hl		; save pointer				; $044D ; $01,$C5,$E5
		ld	bc, 0FFh	; search dor 00 			; $0450 ; $01,$FF,$00
		xor	a		; to skip filesystem			; $0453 ; $AF
		cpir								; $0454 ; $ED,$B1
		call	PRN_NSTRC	; print drive name			; $0456 ; $CD,$51,$1B
		ld	b, h		; pointer to BC 			; $0459 ; $44
		ld	c, l							; $045A ; $4D
		pop	hl		; back to filesystem			; $045B ; $E1
		call	PRN_NSTRC	; print filesystem			; $045C ; $CD,$51,$1B
		ld	l, e		; capacity lower word			; $045F ; $6B
		ld	h, d							; $0460 ; $62
		pop	de		; capacity higher word			; $0461 ; $D1
		push	bc		; save pointer				; $0462 ; $C5
		call	PRN_CAP 	; print disk capacity			; $0463 ; $CD,$AB,$08
		ld	a, 0Dh		; new line				; $0466 ; $3E,$0D
		rst	10h		; print 				; $0468 ; $D7
		pop	hl		; restore pointer			; $0469 ; $E1
		ret								; $046A ; $C9

; =============== S U B R O U T I N E =======================================

; show ESXDOS logo

LOGO:					; CODE REF: RST00+1A3
		ld	hl, ESXGR	; data pointer				; $046B ; $21,$C3,$1B
		ld	de, 4000h	; screen top				; $046E ; $11,$00,$40
		ld	c, 10h							; $0471 ; $0E,$10

LOGO1:					; CODE REF: LOGO+1D
		ld	a, (hl) 	; read byte				; $0473 ; $7E
		inc	b							; $0474 ; $04
		and	0F0h		; upper nibble				; $0475 ; $E6,$F0
		cp	0A0h		; repeat prefix 			; $0477 ; $FE,$A0
		ld	a, (hl) 	; read again				; $0479 ; $7E
		inc	hl		; next byte				; $047A ; $23
		jr	nz, LOGO3	; ZF not set, print			; $047B ; $20,$05
		and	0Fh		; repeat factor 			; $047D ; $E6,$0F
		ret	z		; zero, return				; $047F ; $C8
		ld	b, a		; set new length			; $0480 ; $47

LOGO2:					; CODE REF: LOGO+1B
		xor	a		; erase byte				; $0481 ; $AF

LOGO3:					; CODE REF: LOGO+10
		ld	(de), a 	; show on screen			; $0482 ; $12
		call	LOGO_NEXT	; next screen position			; $0483 ; $CD,$92,$05
		djnz	LOGO2		; repeat				; $0486 ; $10,$F9
		jr	LOGO1							; $0488 ; $18,$E9

; =============== S U B R O U T I N E =======================================

; print device name
;
; if ACC is lower than 32 it is decoded and printed
; upper three bits are device type, bits3-5 are device number (bit5 is used in
; both)
; 20h-3Fh are printed as "fd"+n
; 60h-7Fh are printed as "vd"+n
; 80h-9Fh are printed as "sd"+m
; rest is printed as "hd"+m

DEVNAME:				; DATA REF: ROM:05CE

		ld	l, a		; save device ID			; $048A ; $6F
		and	0E0h		; highest bits				; $048B ; $E6,$E0
		ret	z		; zero, return				; $048D ; $C8
		ld	e, 30h		; "0" as numbers			; $048E ; $1E,$30
		ld	c, 66h		; "f" as floppy?			; $0490 ; $0E,$66
		cp	20h		; " "					; $0492 ; $FE,$20
		jr	z, DEVNAME1	; print "fd"				; $0494 ; $28,$10
		ld	c, 76h							; $0496 ; $0E,$76
		cp	60h							; $0498 ; $FE,$60
		jr	z, DEVNAME1	; print "vd"				; $049A ; $28,$0A
		ld	e, 61h		; "a" as alphabet			; $049C ; $1E,$61
		cp	80h							; $049E ; $FE,$80
		ld	c, 73h		; "s"					; $04A0 ; $0E,$73
		jr	z, DEVNAME1	; print "sd"				; $04A2 ; $28,$02
		ld	c, 68h		; otherwise print "hd"			; $04A4 ; $0E,$68

DEVNAME1:				; CODE REF: DEVNAME+A DEVNAME+10
					; ...
		ld	a, c		; "f", "v", "s" or "h"			; $04A6 ; $79
		rst	10h		; print 				; $04A7 ; $D7
		ld	a, 64h		; "d"					; $04A8 ; $3E,$64
		rst	10h		; print 				; $04AA ; $D7
		ld	a, l		; restore device ID			; $04AB ; $7D
		rrca			; decode device number			; $04AC ; $0F
		rrca								; $04AD ; $0F
		rrca								; $04AE ; $0F
		and	3							; $04AF ; $E6,$03
		add	a, e		; add "0" or "a" to create ascii	; $04B1 ; $83
		rst	10h		; print 				; $04B2 ; $D7
		ld	a, l		; restore device ID			; $04B3 ; $7D
		and	7		; lowest bits				; $04B4 ; $E6,$07
		ret	z							; $04B6 ; $C8
		add	a, 30h		; number of device			; $04B7 ; $C6,$30
		rst	10h		; print 				; $04B9 ; $D7
		ret								; $04BA ; $C9

; ---------------------------------------------------------------------------

		nop			; free space before entry point 	; $04BB ; $00
		nop								; $04BC ; $00
		nop								; $04BD ; $00
		nop								; $04BE ; $00
		nop								; $04BF ; $00
		nop								; $04C0 ; $00
		nop								; $04C1 ; $00
		nop								; $04C2 ; $00
		nop								; $04C3 ; $00
		nop								; $04C4 ; $00
		nop								; $04C5 ; $00

; =============== S U B R O U T I N E =======================================

; SAVE entry point

SAVE:

		ld	hl, 1F80h	; copied from ZX ROM			; $04C6 ; $21,$80,$1F

SAVE1:					; DATA REF: SAVE:SAVE2
		push	hl		; SAVE entry point			; $04C9 ; $E5
		ld	b, a		; save flag				; $04CA ; $47
		xor	a		; page 00				; $04CB ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $04CC ; $D3,$E3
		ld	a, (2D4Ch)	; flag: tape or fast device		; $04CE ; $3A,$4C,$2D
		and	a		; tape? 				; $04D1 ; $A7
		ld	a, b		; restore flag				; $04D2 ; $78
		jr	z, SAVE2	; tape					; $04D3 ; $28,$0C
		push	de		; save regs				; $04D5 ; $D5
		push	bc							; $04D6 ; $C5
		call	sub_2499	; save to SD				; $04D7 ; $CD,$99,$24
		pop	bc		; restore regs				; $04DA ; $C1
		pop	de							; $04DB ; $D1
		pop	hl							; $04DC ; $E1
		ld	a, b							; $04DD ; $78
		jp	nc, loc_2011						; $04DE ; $D2,$11,$20

SAVE2:					; CODE REF: SAVE+D
		ld	hl, SAVE1						; $04E1 ; $21,$C9,$04
		jp	JMP2ZX		; jump to ZX ROM			; $04E4 ; $C3,$F4,$1F

; =============== S U B R O U T I N E =======================================

; searching free file handler
; return value 00 - 0E if found
; SCF set if no free handler available, error code 0C

FREEHNDL:				; CODE REF: sub_3FD:loc_401
					; FSOPER
		push	hl		; save regs				; $04E7 ; $E5
		push	bc							; $04E8 ; $C5
		ld	hl, 2CF1h	; file handles area			; $04E9 ; $21,$F1,$2C
		ld	bc, 0Fh 	; 15 bytes				; $04EC ; $01,$0F,$00
		xor	a		; search for 00 (empty record), reset	; $04EF ; $AF
					; ZF if found
		cpir			; search				; $04F0 ; $ED,$B1
		ld	a, 0Ch		; "Too many open files" 		; $04F2 ; $3E,$0C
		scf			; set error flag			; $04F4 ; $37
		call	z, FREEHNDL1	; first free handle			; $04F5 ; $CC,$FB,$04
		pop	bc		; restore regs				; $04F8 ; $C1
		pop	hl							; $04F9 ; $E1
		ret			; not found				; $04FA ; $C9

; ---------------------------------------------------------------------------

FREEHNDL1:				; CODE REF: FREEHNDL+E
		ld	a, 0Fh		; 15 as max handle number		; $04FB ; $3E,$0F
		sub	c		; minus counter 			; $04FD ; $91
		ret			; ret with CF=0 			; $04FE ; $C9

; =============== S U B R O U T I N E =======================================

; init AY sound chip

INITAY: 				; CODE REF: RST00+113
		ld	bc, 0FFFDh						; $04FF ; $01,$FD,$FF
		out	(c), b							; $0502 ; $ED,$41
		ld	a, 7							; $0504 ; $3E,$07
		out	(c), a							; $0506 ; $ED,$79
		ld	b, 0BFh 						; $0508 ; $06,$BF
		out	(c), b							; $050A ; $ED,$41
		ret								; $050C ; $C9

; =============== S U B R O U T I N E =======================================

; RST30 05
; copy 127 bytes or less from one page (3DF8) to another (3DF9)
; HL: source pointer
; DE: dest pointer

COPY127:				; DATA REF: ROM:05BC
		push	af		; save regs				; $050D ; $F5
		push	ix							; $050E ; $DD,$E5
		push	hl							; $0510 ; $E5
		pop	ix		; source pointer			; $0511 ; $DD,$E1
		ld	hl, (3DF8h)	; L: MEMCTRL1, H: MEMCTRL2		; $0513 ; $2A,$F8,$3D
		ld	c, MEMPAGE	; DIVMMC memory mapping port		; $0516 ; $0E,$E3
		ld	b, 7Fh		; 127 bytes or null-terminated		; $0518 ; $06,$7F

COPY127A:				; CODE REF: COPY127+1B
		out	(c), l		; map page				; $051A ; $ED,$69
		ld	a, (ix+0)	; read byte				; $051C ; $DD,$7E,$00
		out	(c), h		; map another page			; $051F ; $ED,$61
		ld	(de), a 	; store that byte			; $0521 ; $12
		inc	ix		; source pointer			; $0522 ; $DD,$23
		inc	de		; dest pointer				; $0524 ; $13
		and	a		; null? 				; $0525 ; $A7
		jr	z, COPY127B	; finish if null			; $0526 ; $28,$02
		djnz	COPY127A	; repeat, 127 bytes at all		; $0528 ; $10,$F0

COPY127B:				; CODE REF: COPY127+19
					; RCOPY127+22
		push	ix		; source pointer back to HL		; $052A ; $DD,$E5
		pop	hl		; restore regs				; $052C ; $E1
		pop	ix							; $052D ; $DD,$E1
		pop	af							; $052F ; $F1
		ret								; $0530 ; $C9

; =============== S U B R O U T I N E =======================================

; print drive identification

DRVNAME:				; DATA REF: ROM:05C4
		push	bc							; $0531 ; $C5
		cp	2Ah							; $0532 ; $FE,$2A
		jr	nz, DRVNAME1						; $0534 ; $20,$10
		ld	a, (3DF9h)						; $0536 ; $3A,$F9,$3D
		ld	b, a		; store page				; $0539 ; $47
		ld	a, 0		; map page 00				; $053A ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $053C ; $D3,$E3
		ld	a, (2D46h)						; $053E ; $3A,$46,$2D
		ld	c, a		; store while remapping 		; $0541 ; $4F
		ld	a, b		; restore actual page			; $0542 ; $78
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0543 ; $D3,$E3
		ld	a, c							; $0545 ; $79

DRVNAME1:				; CODE REF: DRVNAME+3
		push	af							; $0546 ; $F5
		and	0F8h		; remove drive number			; $0547 ; $E6,$F8
		srl	a		; div by 8				; $0549 ; $CB,$3F
		srl	a							; $054B ; $CB,$3F
		srl	a							; $054D ; $CB,$3F
		or	60h		; lowercase				; $054F ; $F6,$60
		rst	10h		; print 				; $0551 ; $D7
		ld	a, 64h		; "d"					; $0552 ; $3E,$64
		rst	10h		; print 				; $0554 ; $D7
		pop	af							; $0555 ; $F1
		push	af							; $0556 ; $F5
		and	7		; extract number			; $0557 ; $E6,$07
		add	a, 30h		; create ascii				; $0559 ; $C6,$30
		rst	10h		; print 				; $055B ; $D7
		ld	a, 3Ah		; ":"					; $055C ; $3E,$3A
		rst	10h		; print 				; $055E ; $D7
		pop	af							; $055F ; $F1
		pop	bc							; $0560 ; $C1
		ret								; $0561 ; $C9

; =============== S U B R O U T I N E =======================================

; LOAD entry point

LOAD:

		in	a, (ZXIN)	; LD entry point			; $0562 ; $DB,$FE

LOAD_ENTRY:				; DATA REF: LOAD+D
		ld	a, 0		; map page 00				; $0564 ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0566 ; $D3,$E3
		ld	a, (2D4Bh)	; LOAD flag				; $0568 ; $3A,$4B,$2D
		and	a		; is zero?				; $056B ; $A7
		jr	nz, LOAD1						; $056C ; $20,$09

LOAD_TAPE:				; CODE REF: LOAD+1A
		push	hl		; save HL = SA_LD_RET (will be		; $056E ; $E5
					; restored before remapping to ZX ROM)
		ld	hl, LOAD_ENTRY	; ZX ROM return address 		; $056F ; $21,$64,$05
		in	a, (ZXIN)	; standard ZX input port 254		; $0572 ; $DB,$FE
		jp	JMP2ZX		; jump to ZX ROM			; $0574 ; $C3,$F4,$1F

; ---------------------------------------------------------------------------

LOAD1:					; CODE REF: LOAD+A
		push	de							; $0577 ; $D5
		call	sub_2499						; $0578 ; $CD,$99,$24
		pop	de							; $057B ; $D1
		jr	c, LOAD_TAPE	; try from tape 			; $057C ; $38,$F0
		jp	loc_200E						; $057E ; $C3,$0E,$20

; ---------------------------------------------------------------------------

TXT_RTC:	db	52h		; DATA REF: RST00+21E			; $0581 ; $52	; 'R'
		db	54h							; $0582 ; $54	; 'T'
		db	43h							; $0583 ; $43	; 'C'
		db	0							; $0584 ; $00

; =============== S U B R O U T I N E =======================================

LOAD_RTC:				; CODE REF: RST00+224
		call	OPENFILE	; load RTC binary to RAM		; $0585 ; $CD,$ED,$00
		ret	c							; $0588 ; $D8
		ld	hl, 2700h						; $0589 ; $21,$00,$27
		ld	bc, 100h						; $058C ; $01,$00,$01
		jp	LOAD_NMI1						; $058F ; $C3,$D7,$02

; =============== S U B R O U T I N E =======================================

; compute position for next byte while printing ESXDOS logo

LOGO_NEXT:				; CODE REF: LOGO+18
		inc	e							; $0592 ; $1C
		dec	c							; $0593 ; $0D
		ret	nz							; $0594 ; $C0
		ld	c, 10h							; $0595 ; $0E,$10
		ld	a, e							; $0597 ; $7B
		sub	c							; $0598 ; $91
		ld	e, a							; $0599 ; $5F
		inc	d							; $059A ; $14
		ld	a, d							; $059B ; $7A
		and	7							; $059C ; $E6,$07
		ret	nz							; $059E ; $C0
		ld	a, e							; $059F ; $7B
		add	a, 20h							; $05A0 ; $C6,$20
		ld	e, a							; $05A2 ; $5F
		ret	c							; $05A3 ; $D8
		ld	a, d							; $05A4 ; $7A
		sub	8							; $05A5 ; $D6,$08
		ld	d, a							; $05A7 ; $57
		ret								; $05A8 ; $C9

; ---------------------------------------------------------------------------

TXT_BETA:	dm	"BETADISK"
		db	0
TABLE:		dw	WR_BCDE 	; DATA REF: RST30A+B			; $05B2 ; $BB,$06
		dw	RD_BCDE 						; $05B4 ; $98,$06
		dw	NEXTCHAR						; $05B6 ; $05,$06
		dw	SYNTAXZ 						; $05B8 ; $B7,$06
		dw	RCOPY127						; $05BA ; $5D,$06
		dw	COPY127 						; $05BC ; $0D,$05
		dw	MEMCOPY2						; $05BE ; $55,$06
		dw	MEMCOPY 						; $05C0 ; $2B,$06
		dw	COMP_BCDE						; $05C2 ; $A6,$06
		dw	DRVNAME 						; $05C4 ; $31,$05
		dw	COPYDATA	; copy data to RAM 2000 		; $05C6 ; $D0,$05
		dw	GETDATA 	; copy data from RAM 2000		; $05C8 ; $D5,$05
		dw	RST30S0C						; $05CA ; $EF,$05
		dw	CHCK_BCDE						; $05CC ; $A1,$06
		dw	DEVNAME 						; $05CE ; $8A,$04

; ---------------------------------------------------------------------------

; copy data from DE to RAM:2000

COPYDATA:				; DATA REF: ROM:05C6
		ld	de, 2000h						; $05D0 ; $11,$00,$20
		jr	COPY2PG04						; $05D3 ; $18,$05

; ---------------------------------------------------------------------------

; copy data from RAM:2000 to HL

GETDATA:				; DATA REF: ROM:05C8
		ld	hl, 2000h						; $05D5 ; $21,$00,$20
		jr	COPY2PG04						; $05D8 ; $18,$00

; ---------------------------------------------------------------------------

; copy data from PG:04,RAM:2000 to DE

COPY2PG04:				; CODE REF: ROM:05D3 ROM:05D8
		call	CHCKSIZE	; more than 32kB?			; $05DA ; $CD,$E8,$05
		ret	z							; $05DD ; $C8
		ld	a, 4		; page 04				; $05DE ; $3E,$04
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $05E0 ; $D3,$E3
		ldir								; $05E2 ; $ED,$B0
		xor	a		; page 00				; $05E4 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $05E5 ; $D3,$E3
		ret								; $05E7 ; $C9

; =============== S U B R O U T I N E =======================================

; check if RAM is more than 32kB

CHCKSIZE:				; CODE REF: ROM:COPY2PG04
					; RST30S0C+1
		ld	a, (2E93h)	; check RAMSIZE variable		; $05E8 ; $3A,$93,$2E
		cp	1Ch		; bigger than 32kB			; $05EB ; $FE,$1C
		scf			; force CF				; $05ED ; $37
		ret								; $05EE ; $C9

; =============== S U B R O U T I N E =======================================

; write data to PG:04,RAM:2000

RST30S0C:				; DATA REF: ROM:05CA
		ld	e, a		; save parameter			; $05EF ; $5F
		call	CHCKSIZE						; $05F0 ; $CD,$E8,$05
		ret	z							; $05F3 ; $C8
		ld	a, 4							; $05F4 ; $3E,$04
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $05F6 ; $D3,$E3
		ld	a, e		; restore parameter			; $05F8 ; $7B
		ld	hl, 2000h						; $05F9 ; $21,$00,$20
		rst	08h		; API					; $05FC ; $CF
		db	9Eh		; write file				; $05FD ; $9E
		ld	e, a							; $05FE ; $5F
		ld	a, 0		; page 00				; $05FF ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0601 ; $D3,$E3
		ld	a, e							; $0603 ; $7B
		ret								; $0604 ; $C9

; =============== S U B R O U T I N E =======================================

; read next char

NEXTCHAR:				; DATA REF: ROM:05B6
		rst	18h		; call ZX ROM RST20 "COLLECT NEXT	; $0605 ; $DF
					; CHARACTER"
		dw	20h							; $0606 ; $20,$00
		ret								; $0608 ; $C9

; =============== S U B R O U T I N E =======================================

; copy memory area from one page to another
; once finished, remapping is needed

PAGECOPY:				; CODE REF: MEMCOPY+3
		push	ix		; save regs				; $0609 ; $DD,$E5
		push	hl							; $060B ; $E5
		pop	ix		; source pointer to IX			; $060C ; $DD,$E1
		ld	hl, (3DF8h)	; read source and dest memory page	; $060E ; $2A,$F8,$3D

PAGECOPY1:				; CODE REF: PAGECOPY+1A
		push	bc							; $0611 ; $C5
		ld	c, MEMPAGE	; DIVMMC memory mapping port		; $0612 ; $0E,$E3
		out	(c), l		; source page				; $0614 ; $ED,$69
		ld	a, (ix+0)	; read source byte			; $0616 ; $DD,$7E,$00
		out	(c), h		; dest page				; $0619 ; $ED,$61
		ld	(de), a 	; write byte				; $061B ; $12
		inc	ix		; source pointer to next byte		; $061C ; $DD,$23
		inc	de		; dest pointer to next byte		; $061E ; $13
		pop	bc		; restore counter			; $061F ; $C1
		dec	bc		; change counter value			; $0620 ; $0B
		ld	a, b		; all data copied?			; $0621 ; $78
		or	c							; $0622 ; $B1
		jr	nz, PAGECOPY1	; repeat if more data need to be	; $0623 ; $20,$EC
					; copied
		push	ix		; source pointer back to HL		; $0625 ; $DD,$E5
		pop	hl		; restore regs				; $0627 ; $E1
		pop	ix							; $0628 ; $DD,$E1
		ret								; $062A ; $C9

; =============== S U B R O U T I N E =======================================

; RST30 07
; copy datablock
; if it is in lower 16kB, use paging subroutine

MEMCOPY:				; DATA REF: ROM:05C0
		ld	a, d		; test destination			; $062B ; $7A
		cp	40h		; points to ROM?			; $062C ; $FE,$40
		jr	c, PAGECOPY	; so use mapping			; $062E ; $38,$D9
		ldir			; else use LDIR for faster coping	; $0630 ; $ED,$B0
		ret								; $0632 ; $C9

; =============== S U B R O U T I N E =======================================

; reverse page copy
; source byte is read before changing $E3; then destination is mapped, 
; written, and the original mapping is restored.

PAGECOPY2:				; CODE REF: MEMCOPY2+3
		push	ix		; save registers			; $0633 ; $DD,$E5
		push	hl							; $0635 ; $E5
		pop	ix							; $0636 ; $DD,$E1
		ld	hl, (3DF8h)	; read both memory control registers	; $0638 ; $2A,$F8,$3D

PAGECOPY3:				; CODE REF: PAGECOPY2+1A
		push	bc		; save copy length			; $063B ; $C5
		ld	c, MEMPAGE	; DIVMMC memory mapping port		; $063C ; $0E,$E3
		ld	a, (ix+0)	; read byte from source 		; $063E ; $DD,$7E,$00
		out	(c), l		; remap page				; $0641 ; $ED,$69
		ld	(de), a 	; put byte to dest			; $0643 ; $12
		out	(c), h		; rempa page back			; $0644 ; $ED,$61
		inc	ix		; inc source and dest addr		; $0646 ; $DD,$23
		inc	de							; $0648 ; $13
		pop	bc		; restore counter			; $0649 ; $C1
		dec	bc		; dec bytes counter			; $064A ; $0B
		ld	a, b		; already copied			; $064B ; $78
		or	c							; $064C ; $B1
		jr	nz, PAGECOPY3	; one more byte to copy 		; $064D ; $20,$EC
		push	ix		; restore registers			; $064F ; $DD,$E5
		pop	hl							; $0651 ; $E1
		pop	ix							; $0652 ; $DD,$E1
		ret								; $0654 ; $C9

; =============== S U B R O U T I N E =======================================

; RST30 06
; copy memory area between two loaction
; if it is in lower 16kB, use paging subroutine

MEMCOPY2:				; DATA REF: ROM:05BE
		ld	a, d		; check dest address			; $0655 ; $7A
		cp	40h		; points to ROM?			; $0656 ; $FE,$40
		jr	c, PAGECOPY2	; use mapping				; $0658 ; $38,$D9
		ldir			; in RAM area use LDIR for fast coping	; $065A ; $ED,$B0
		ret								; $065C ; $C9

; =============== S U B R O U T I N E =======================================

; RST30 05
; reverse copy of 127 bytes or less
; copy 127 bytes or less from one page (3DF8) to another (3DF9)

RCOPY127:				; DATA REF: ROM:05BA
		push	af		; save regs				; $065D ; $F5
		push	ix							; $065E ; $DD,$E5
		push	hl		; source pointer to IX			; $0660 ; $E5
		pop	ix							; $0661 ; $DD,$E1
		ld	hl, (3DF8h)	; MEMCTRL registers			; $0663 ; $2A,$F8,$3D
		ld	a, h		; swap source page with dest page	; $0666 ; $7C
		ld	h, l		;					; $0667 ; $65
		ld	l, a							; $0668 ; $6F
		ld	c, MEMPAGE	; DIVMMC memory mapping port		; $0669 ; $0E,$E3
		ld	b, 7Fh		; 127 bytes				; $066B ; $06,$7F

RCOPY127A:				; CODE REF: RCOPY127+1E
		out	(c), l		; map source page			; $066D ; $ED,$69
		ld	a, (ix+0)	; read byte				; $066F ; $DD,$7E,$00
		out	(c), h		; map dest page 			; $0672 ; $ED,$61
		ld	(de), a 	; write byte				; $0674 ; $12
		inc	ix		; change source pointer 		; $0675 ; $DD,$23
		inc	de		; change dest pointer			; $0677 ; $13
		and	a		; null? 				; $0678 ; $A7
		jr	z, RCOPY127B	; finish copy				; $0679 ; $28,$02
		djnz	RCOPY127A	; copy more bytes, 127 max.		; $067B ; $10,$F0

RCOPY127B:				; CODE REF: RCOPY127+1C
		out	(c), l		; back to source page			; $067D ; $ED,$69
		jp	COPY127B	; restore registers			; $067F ; $C3,$2A,$05

; ---------------------------------------------------------------------------

TXT_MOUNT:	db	0Dh		; DATA REF: RST00+1ED
		db	'M'
		db	'o'
		db	'u'
		db	'n'
		db	't'
		db	'i'
		db	'n'
		db	'g'
		db	20h
		db	'd'
		db	'r'
		db	'i'
		db	'v'
		db	'e'
		db	's'
		db	'.'
		db	'.'
		db	'.'
		db	0Dh							; $0695 ; $0D
		db	0Dh							; $0696 ; $0D
		db	0							; $0697 ; $00

; =============== S U B R O U T I N E =======================================

; RST30 01
; read BCDE from memory (HL to HL+4)

RD_BCDE:				; DATA REF: ROM:05B4
		ld	e, (hl) 						; $0698 ; $5E
		inc	hl							; $0699 ; $23
		ld	d, (hl) 						; $069A ; $56
		inc	hl							; $069B ; $23
		ld	c, (hl) 						; $069C ; $4E
		inc	hl							; $069D ; $23
		ld	b, (hl) 						; $069E ; $46
		inc	hl							; $069F ; $23
		ret								; $06A0 ; $C9

; =============== S U B R O U T I N E =======================================

; check BCDE for zeros

CHCK_BCDE:				; DATA REF: ROM:05CC
		ld	a, b		; is BCDE zero? 			; $06A1 ; $78
		or	c							; $06A2 ; $B1
		or	d							; $06A3 ; $B2
		or	e							; $06A4 ; $B3
		ret								; $06A5 ; $C9

; =============== S U B R O U T I N E =======================================

; compare BCDE with 4 bytes in memory(HL to HL-4)
; set CF if match (but it could be set while copmaring bigger value)
; but ZF is only right flag to test!

COMP_BCDE:				; CODE REF: sub_A89+A sub_A89+16
					; ...
		ld	a, (hl) 	; take byte				; $06A6 ; $7E
		cp	b		; and compare				; $06A7 ; $B8
		ret	nz		; return if different (ZF not set)	; $06A8 ; $C0
		dec	hl							; $06A9 ; $2B
		ld	a, (hl) 						; $06AA ; $7E
		cp	c							; $06AB ; $B9
		ret	nz							; $06AC ; $C0
		dec	hl							; $06AD ; $2B
		ld	a, (hl) 						; $06AE ; $7E
		cp	d							; $06AF ; $BA
		ret	nz							; $06B0 ; $C0
		dec	hl							; $06B1 ; $2B
		ld	a, (hl) 						; $06B2 ; $7E
		cp	e							; $06B3 ; $BB
		ret	nz							; $06B4 ; $C0
		scf			; set CF ????? CF is set when bigger	; $06B5 ; $37
					; value is tested
		ret								; $06B6 ; $C9

; =============== S U B R O U T I N E =======================================

SYNTAXZ:				; DATA REF: ROM:05B8


		rst	18h		; call to ZX ROM			; $06B7 ; $DF
		dw	2530h		; SYNTAX-Z				; $06B8 ; $30,$25
		ret								; $06BA ; $C9

; =============== S U B R O U T I N E =======================================

; save BCDE to memory at HL

WR_BCDE:				; CODE REF: ROM:1A9E
					; DATA REF: ROM:TABLE
		ld	(hl), e 	; save BCDE to (HL)			; $06BB ; $73
		inc	hl							; $06BC ; $23
		ld	(hl), d 						; $06BD ; $72
		inc	hl							; $06BE ; $23
		ld	(hl), c 						; $06BF ; $71
		inc	hl							; $06C0 ; $23
		ld	(hl), b 						; $06C1 ; $70
		inc	hl							; $06C2 ; $23
		ret								; $06C3 ; $C9

; ---------------------------------------------------------------------------

TXT_ESX:	db	'E'		; DATA REF: RST00+205
		db	'S'
		db	'X'
		db	'D'
		db	'O'
		db	'S'
		db	0							; $06CA ; $00
TXT_ERR:	db	17h		; DATA REF: STATUS+5			; $06CB ; $17
		db	18h							; $06CC ; $18
		db	1							; $06CD ; $01
		db	5Bh							; $06CE ; $5B	; '['
		db	45h							; $06CF ; $45	; 'E'
		db	52h							; $06D0 ; $52	; 'R'
		db	52h							; $06D1 ; $52	; 'R'
		db	4Fh							; $06D2 ; $4F	; 'O'
		db	52h							; $06D3 ; $52	; 'R'
		db	5Dh							; $06D4 ; $5D	; ']'
		db	0Dh							; $06D5 ; $0D
		db	0							; $06D6 ; $00
TXT_OK: 	db	17h		; DATA REF: STATUS			; $06D7 ; $17
		db	1Bh							; $06D8 ; $1B
		db	1							; $06D9 ; $01
		db	5Bh							; $06DA ; $5B	; '['
		db	4Fh							; $06DB ; $4F	; 'O'
		db	4Bh							; $06DC ; $4B	; 'K'
		db	5Dh							; $06DD ; $5D	; ']'
		db	0Dh							; $06DE ; $0D
		db	0

TXT_LOADING:	db	'L'		; DATA REF: LOADING+1
		db	'o'
		db	'a'
		db	'd'
		db	'i'
		db	'n'
		db	'g'
		db	' '
		db	0							; $06E8 ; $00
TXT_NMI:	db	'N'		; DATA REF: RST00+22A			; $06E9 ; $4E	; 'N'
		db	'M'							; $06EA ; $4D	; 'M'
		db	'I'							; $06EB ; $49	; 'I'
		db	0							; $06EC ; $00
TXT_DOTS:	db	'.'		; DATA REF: LOADING+13			; $06ED ; $2E	; '.'
		db	'.'							; $06EE ; $2E	; '.'
		db	'.'							; $06EF ; $2E	; '.'
		db	0							; $06EC ; $00

; =============== S U B R O U T I N E =======================================

; this routine is called from boot sequence with ACC=0
; initialize drives

GETDRVS:				; CODE REF: RST00+1F3
		ld	hl, 2DF2h	; buffer to HL, but could be assigned	; $06F1 ; $21,$F2,$2D
					; later withou PUSH/POP ?????
		push	hl							; $06F4 ; $E5
		rst	08h		; API					; $06F5 ; $CF
		db	84h		; Disk info				; $06F6 ; $84
		pop	hl							; $06F7 ; $E1

GETDRVS1:				; CODE REF: GETDRVS+15
		ld	a, (hl) 	; read byte				; $06F8 ; $7E
		and	a		; disk record?				; $06F9 ; $A7
		ret	z		; no more readings			; $06FA ; $C8
		push	hl		; save pointer				; $06FB ; $E5
		ld	bc, 0							; $06FC ; $01,$00,$00
		rst	08h		; API					; $06FF ; $CF
		db	98h		; Mount 				; $0700 ; $98
		pop	hl							; $0701 ; $E1
		ld	de, 6		; pointer to next record		; $0702 ; $11,$06,$00
		add	hl, de							; $0705 ; $19
		jr	GETDRVS1	; next disk				; $0706 ; $18,$F0

; =============== S U B R O U T I N E =======================================

; API UNMOUNT
; ACC:	  drive
; CF set means error

UNMOUNT:				; DATA REF: ROM:0960
		call	DRVSRCH 	; search drive				; $0708 ; $CD,$24,$07
		scf			; prepare error flag			; $070B ; $37
		ret	z		; drive not found			; $070C ; $C8
		ld	l, a							; $070D ; $6F
		push	hl							; $070E ; $E5
		call	FSOPER							; $070F ; $CD,$2B,$0B
		pop	hl							; $0712 ; $E1
		ret	c							; $0713 ; $D8
		ld	a, l							; $0714 ; $7D
		call	sub_7D3 						; $0715 ; $CD,$D3,$07
		ret	c							; $0718 ; $D8
		xor	a		; zero					; $0719 ; $AF
		push	iy							; $071A ; $FD,$E5
		pop	hl							; $071C ; $E1
		ld	(hl), a 	; to next three bytes			; $071D ; $77
		inc	hl							; $071E ; $23
		ld	(hl), a 						; $071F ; $77
		inc	hl							; $0720 ; $23
		ld	(hl), a 						; $0721 ; $77
		or	a		; reset CF				; $0722 ; $B7
		ret								; $0723 ; $C9

; =============== S U B R O U T I N E =======================================

DRVSRCH:				; CODE REF: UNMOUNT
		push	bc							; $0724 ; $C5
		ld	hl, 2CF0h	; file handlers 			; $0725 ; $21,$F0,$2C
		ld	bc, 0Fh 	; 15 bytes drive data			; $0728 ; $01,$0F,$00
		cpir			; search				; $072B ; $ED,$B1
		pop	bc							; $072D ; $C1
		ret	nz		; found 				; $072E ; $C0
		ld	a, 1Dh		; "Drive busy"				; $072F ; $3E,$1D
		ret								; $0731 ; $C9

; =============== S U B R O U T I N E =======================================

DRVHNDL:				; CODE REF: MOUNT+3
		ld	hl, 2D00h						; $0732 ; $21,$00,$2D
		ld	b, 0Ch		; 12 bytes to check			; $0735 ; $06,$0C

DRVHNDL1:				; CODE REF: DRVHNDL+B
		cp	(hl)							; $0737 ; $BE
		jr	z, DRVHNDL2						; $0738 ; $28,$06
		inc	hl		; skip 3 bytes				; $073A ; $23
		inc	hl							; $073B ; $23
		inc	hl							; $073C ; $23
		djnz	DRVHNDL1	; next drive				; $073D ; $10,$F8
		ret								; $073F ; $C9

; ---------------------------------------------------------------------------

DRVHNDL2:				; CODE REF: DRVHNDL+6
		ld	a, 1Fh		; Device busy				; $0740 ; $3E,$1F
		scf			; error flag				; $0742 ; $37
		ret								; $0743 ; $C9

; =============== S U B R O U T I N E =======================================

; API MOUNT

MOUNT:					; DATA REF: ROM:095E
		ld	l, a		; save drive ID 			; $0744 ; $6F
		push	hl							; $0745 ; $E5
		push	bc							; $0746 ; $C5
		call	DRVHNDL 	; search drive handle			; $0747 ; $CD,$32,$07
		pop	bc							; $074A ; $C1
		pop	hl							; $074B ; $E1
		ret	c		; already mounted			; $074C ; $D8
		ld	a, c		; if C is zero				; $074D ; $79
		and	a							; $074E ; $A7
		jr	z, MOUNT1						; $074F ; $28,$07
		call	sub_7D3 						; $0751 ; $CD,$D3,$07
		ld	a, 0Bh		; No such drive 			; $0754 ; $3E,$0B
		ccf								; $0756 ; $3F
		ret	c		; error 				; $0757 ; $D8

MOUNT1: 				; CODE REF: MOUNT+B
		inc	c							; $0758 ; $0C
		ld	a, l		; restore drive ID			; $0759 ; $7D
		ld	hl, 2DF2h						; $075A ; $21,$F2,$2D
		push	bc		; save regs				; $075D ; $C5
		push	hl							; $075E ; $E5
		rst	08h		; API					; $075F ; $CF
		db	84h		; Disk Info				; $0760 ; $84
		pop	hl							; $0761 ; $E1
		jr	nc, MOUNT2						; $0762 ; $30,$02
		pop	bc							; $0764 ; $C1
		ret								; $0765 ; $C9

; ---------------------------------------------------------------------------

MOUNT2: 				; CODE REF: MOUNT+1E
		call	DRVFREEH	; scan free drv handle, no error	; $0766 ; $CD,$F6,$07
					; handling ?????
		pop	bc							; $0769 ; $C1
		ld	a, (hl) 						; $076A ; $7E
		call	MOUNT4							; $076B ; $CD,$8F,$07
		dec	c							; $076E ; $0D
		jr	nz, MOUNT3						; $076F ; $20,$08
		push	hl							; $0771 ; $E5
		push	bc							; $0772 ; $C5
		call	DEVSCAN 						; $0773 ; $CD,$BB,$07
		pop	bc							; $0776 ; $C1
		pop	hl							; $0777 ; $E1
		ld	c, a							; $0778 ; $4F

MOUNT3: 				; CODE REF: MOUNT+2B
		ex	de, hl							; $0779 ; $EB
		ld	a, (de) 						; $077A ; $1A
		push	hl							; $077B ; $E5
		push	bc							; $077C ; $C5
		call	sub_3FD 						; $077D ; $CD,$FD,$03
		pop	bc							; $0780 ; $C1
		pop	hl							; $0781 ; $E1
		ret	c							; $0782 ; $D8
		ld	(hl), a 						; $0783 ; $77
		inc	hl							; $0784 ; $23
		ld	(hl), c 						; $0785 ; $71
		inc	hl							; $0786 ; $23
		ld	a, b							; $0787 ; $78
		or	ixl							; $0788 ; $DD,$B5
		or	80h							; $078A ; $F6,$80
		ld	(hl), a 						; $078C ; $77
		ld	a, c							; $078D ; $79
		ret								; $078E ; $C9

; ---------------------------------------------------------------------------

; get device letter

MOUNT4: 				; CODE REF: MOUNT+27
		push	hl							; $078F ; $E5
		push	bc							; $0790 ; $C5
		inc	hl							; $0791 ; $23
		and	0E0h							; $0792 ; $E6,$E0
		cp	80h							; $0794 ; $FE,$80
		jr	nz, MOUNT5	; non-SD				; $0796 ; $20,$13
		ld	a, (hl) 						; $0798 ; $7E
		bit	7, a							; $0799 ; $CB,$7F
		ld	a, 40h		; HDD					; $079B ; $3E,$40
		jr	z, MOUNT5						; $079D ; $28,$0C
		ld	b, 40h							; $079F ; $06,$40
		and	7							; $07A1 ; $E6,$07
		cp	5							; $07A3 ; $FE,$05
		ld	a, 30h		; FDD					; $07A5 ; $3E,$30
		jr	nz, MOUNT5						; $07A7 ; $20,$02
		ld	a, 18h		; CD					; $07A9 ; $3E,$18

MOUNT5: 				; CODE REF: MOUNT+52 MOUNT+59 ...
		dec	hl							; $07AB ; $2B
		ld	c, a							; $07AC ; $4F
		ld	a, (hl) 						; $07AD ; $7E
		and	0E0h							; $07AE ; $E6,$E0
		cp	60h							; $07B0 ; $FE,$60
		jr	nz, MOUNT6	; VD					; $07B2 ; $20,$02
		ld	c, 0B0h 						; $07B4 ; $0E,$B0

MOUNT6: 				; CODE REF: MOUNT+6E
		ld	a, c							; $07B6 ; $79
		pop	hl							; $07B7 ; $E1
		ld	c, l							; $07B8 ; $4D
		pop	hl							; $07B9 ; $E1
		ret								; $07BA ; $C9

; =============== S U B R O U T I N E =======================================

; find free device letter

DEVSCAN:				; CODE REF: MOUNT+2F DEVSCAN+7
		ld	c, a							; $07BB ; $4F
		call	DEVSRCH 						; $07BC ; $CD,$C4,$07
		ld	a, c							; $07BF ; $79
		ret	c							; $07C0 ; $D8
		inc	a							; $07C1 ; $3C
		jr	DEVSCAN 						; $07C2 ; $18,$F7

; =============== S U B R O U T I N E =======================================

; search device

DEVSRCH:				; CODE REF: DEVSCAN+1
		ld	hl, 2D01h	; 2nd byte if 1st handle		; $07C4 ; $21,$01,$2D
		ld	b, 0Ch		; 12 devices				; $07C7 ; $06,$0C

DEVSRCH1:				; CODE REF: DEVSRCH+B
		ld	a, (hl) 						; $07C9 ; $7E
		cp	c							; $07CA ; $B9
		ret	z							; $07CB ; $C8
		inc	hl		; next record				; $07CC ; $23
		inc	hl							; $07CD ; $23
		inc	hl							; $07CE ; $23
		djnz	DEVSRCH1	; try again				; $07CF ; $10,$F8
		scf			; set error flag (not found)		; $07D1 ; $37
		ret								; $07D2 ; $C9

; =============== S U B R O U T I N E =======================================

; find drive in table by code

sub_7D3:				; CODE REF: UNMOUNT+D MOUNT+D ...
		push	bc							; $07D3 ; $C5
		call	sub_80E 						; $07D4 ; $CD,$0E,$08
		jr	c, loc_7E9	; error 				; $07D7 ; $38,$10
		ld	iy, 2D00h						; $07D9 ; $FD,$21,$00,$2D
		ld	b, 0Ch							; $07DD ; $06,$0C

loc_7DF:				; CODE REF: sub_7D3+14
		cp	(iy+1)							; $07DF ; $FD,$BE,$01
		jr	z, loc_7EE						; $07E2 ; $28,$0A
		call	NEXTHNDL						; $07E4 ; $CD,$07,$08
		djnz	loc_7DF 						; $07E7 ; $10,$F6

loc_7E9:				; CODE REF: sub_7D3+4
		pop	bc							; $07E9 ; $C1
		ld	a, 0Bh		; No such drive 			; $07EA ; $3E,$0B
		scf			; error flag				; $07EC ; $37
		ret			;					; $07ED ; $C9

; ---------------------------------------------------------------------------

loc_7EE:				; CODE REF: sub_7D3+F
		ld	a, (iy+2)						; $07EE ; $FD,$7E,$02
		and	0Fh							; $07F1 ; $E6,$0F
		or	a							; $07F3 ; $B7
		pop	bc							; $07F4 ; $C1
		ret								; $07F5 ; $C9

; =============== S U B R O U T I N E =======================================

; find empty space in table

DRVFREEH:				; CODE REF: MOUNT:MOUNT2
		ld	de, 2D00h						; $07F6 ; $11,$00,$2D
		ld	b, 0Ch		; 12  devices				; $07F9 ; $06,$0C

DRVFREEH1:				; CODE REF: DRVFREEH+B
		ld	a, (de) 	; first byte				; $07FB ; $1A
		and	a		; zero as free? 			; $07FC ; $A7
		ret	z							; $07FD ; $C8
		inc	de		; next device				; $07FE ; $13
		inc	de							; $07FF ; $13
		inc	de							; $0800 ; $13
		djnz	DRVFREEH1	; next device				; $0801 ; $10,$F8
		ld	a, 0Bh		; No such drive 			; $0803 ; $3E,$0B
		scf			; error flag				; $0805 ; $37
		ret								; $0806 ; $C9

; =============== S U B R O U T I N E =======================================

; move to next handle

NEXTHNDL:				; CODE REF: sub_7D3+11
		inc	iy		; just move 3 bytes			; $0807 ; $FD,$23
		inc	iy							; $0809 ; $FD,$23
		inc	iy							; $080B ; $FD,$23
		ret								; $080D ; $C9

; =============== S U B R O U T I N E =======================================

; get actual drive code
; A: "*" for current
; A: "$" for system

sub_80E:				; CODE REF: sub_7D3+1 sub_80E+10
		ld	b, a							; $080E ; $47
		and	a							; $080F ; $A7
		scf								; $0810 ; $37
		ret	z							; $0811 ; $C8
		cp	2Ah							; $0812 ; $FE,$2A
		ld	a, (2D46h)						; $0814 ; $3A,$46,$2D
		ret	z							; $0817 ; $C8
		ld	a, b							; $0818 ; $78
		cp	24h							; $0819 ; $FE,$24
		ld	a, (2D4Ah)						; $081B ; $3A,$4A,$2D
		jr	z, sub_80E						; $081E ; $28,$EE
		ld	a, b							; $0820 ; $78
		or	a							; $0821 ; $B7
		ret								; $0822 ; $C9

; ---------------------------------------------------------------------------

TXT_NOSYS:	db	80h		; DATA REF: RST00+1B5			; $0823 ; $80
		db	'N'
		db	'o'
		db	' '
		db	'S'
		db	'Y'
		db	'S'
		db	'T'
		db	'E'
		db	0CDh		; "M" + 80h				; $082C ; $CD

; =============== S U B R O U T I N E =======================================

INC_BCDE:				; CODE REF: sub_1266+8 sub_1337+8
					; ...
		inc	e		; increment the lowest byte		; $082D ; $1C,$C0
		ret	nz		; ret if no overflow
		inc	d		; same with BCD 			; $082F ; $14
		ret	nz							; $0830 ; $C0
		inc	c							; $0831 ; $0C
		ret	nz							; $0832 ; $C0
		inc	b							; $0833 ; $04
		ret								; $0834 ; $C9

; =============== S U B R O U T I N E =======================================

DEC_BCDE:				; CODE REF: sub_1337+B
		ld	a, 0FFh 	; used for comapre			; $0835 ; $3E,$FF
		dec	e		; dec  the lowest byte			; $0837 ; $1D
		cp	e		; undeflow?				; $0838 ; $BB
		ret	nz		; ret if no underflow			; $0839 ; $C0
		dec	d		; do the same with BCD			; $083A ; $15
		cp	d							; $083B ; $BA
		ret	nz							; $083C ; $C0
		dec	c							; $083D ; $0D
		cp	c							; $083E ; $B9
		ret	nz							; $083F ; $C0
		dec	b							; $0840 ; $05
		ret								; $0841 ; $C9

; =============== S U B R O U T I N E =======================================

; add HL to BCDE

PLUS_BCDE:				; CODE REF: sub_E87+B9 sub_1182+7
					; ...
		add	hl, de		; HL + DE				; $0842 ; $19
		ex	de, hl		; result to DE				; $0843 ; $EB
		ret	nc							; $0844 ; $D0
		inc	bc		; inc C if overflow			; $0845 ; $03
		ret								; $0846 ; $C9

; =============== S U B R O U T I N E =======================================

; substract HL from BCDE

SUB_BCDE:				; CODE REF: sub_E87+F1 ROM:1B18
		or	a		; reset CF				; $0847 ; $B7
		ex	de, hl		; DE-HL 				; $0848 ; $EB
		sbc	hl, de							; $0849 ; $ED,$52
		ex	de, hl							; $084B ; $EB
		ret	nc							; $084C ; $D0
		dec	bc		; dec C if underflow			; $084D ; $0B
		ret								; $084E ; $C9

; =============== S U B R O U T I N E =======================================

PRN_NSTR:				; CODE REF: RST00+1DD RST00+1F0
					; ...
		ld	a, (hl) 						; $084F ; $7E
		and	a							; $0850 ; $A7
		ret	z							; $0851 ; $C8
		rst	10h							; $0852 ; $D7
		inc	hl							; $0853 ; $23
		jr	PRN_NSTR						; $0854 ; $18,$F9

; =============== S U B R O U T I N E =======================================

RST10A: 				; CODE REF: RST10
		push	hl		; save all regs 			; $0856 ; $E5
		push	de							; $0857 ; $D5
		push	bc							; $0858 ; $C5
		push	af							; $0859 ; $F5
		push	iy							; $085A ; $FD,$E5
		ld	iy, ERR_NR	; ERR-NR				; $085C ; $FD,$21,$3A,$5C
		rst	18h		; call ZX ROM RST10			; $0860 ; $DF
		dw	10h		; RST10 				; $0861 ; $10,$00

RST10A1:				; restore regs
		pop	iy							; $0863 ; $FD,$E1
		pop	af							; $0865 ; $F1
		pop	bc							; $0866 ; $C1
		pop	de							; $0867 ; $D1
		pop	hl							; $0868 ; $E1
		ret								; $0869 ; $C9

; =============== S U B R O U T I N E =======================================

PRN_NUM:				; CODE REF: PRN_ERR+C
		ld	c, 30h		; leading char "0"			; $086A ; $0E,$30
		ld	h, 0		; just L				; $086C ; $26,$00
		jr	PRN_DEC2						; $086E ; $18,$14

; =============== S U B R O U T I N E =======================================

; print decadic number

PRN_DEC:
		ld	c, ' '		; leading char is " "			; $0870 ; $0E,$20

PRN_DEC1:				; CODE REF: PRN_CAP+59
		ld	de, 10000	; substract 10000			; $0872 ; $11,$10,$27
		call	PRN_DEC3						; $0875 ; $CD,$8E,$08
		ld	de, 1000	; substract 1000			; $0878 ; $11,$E8,$03
		call	PRN_DEC3						; $087B ; $CD,$8E,$08
		ld	de, 100 	; substract 100 			; $087E ; $11,$64,$00
		call	PRN_DEC3						; $0881 ; $CD,$8E,$08

PRN_DEC2:				; CODE REF: PRN_NUM+4
		ld	de, 10		; substract 10				; $0884 ; $11,$0A,$00
		call	PRN_DEC3						; $0887 ; $CD,$8E,$08
		ld	e, 1							; $088A ; $1E,$01
		ld	c, 30h							; $088C ; $0E,$30

PRN_DEC3:				; CODE REF: PRN_DEC+5 PRN_DEC+B
					; ...
		ld	a, 2Fh		; start from -1 			; $088E ; $3E,$2F

PRN_DEC4:				; CODE REF: PRN_DEC+24
		inc	a		; count result				; $0890 ; $3C
		or	a		; reset CF				; $0891 ; $B7
		sbc	hl, de		; substract				; $0892 ; $ED,$52
		jr	nc, PRN_DEC4	; still bigger than 0			; $0894 ; $30,$FA
		add	hl, de		; revert last substraction		; $0896 ; $19
		cp	3Ah		; 3A-3F are printed as A-F		; $0897 ; $FE,$3A
		jr	nc, PRN_DEC5	; add 7 and print			; $0899 ; $30,$0A
		cp	30h		; 30-39 are printed as 0-9		; $089B ; $FE,$30
		jr	nz, PRN_DEC6	; just print				; $089D ; $20,$08
		ld	a, c		; print leading char? (C=0 means no	; $089F ; $79
					; leading char)
		or	a							; $08A0 ; $B7
		call	nz, RST10	; print char				; $08A1 ; $C4,$10,$00
		ret								; $08A4 ; $C9

; ---------------------------------------------------------------------------

PRN_DEC5:				; CODE REF: PRN_DEC+29
		add	a, 7		; add 7 for letters			; $08A5 ; $C6,$07

PRN_DEC6:				; CODE REF: PRN_DEC+2D
		ld	c, 30h		; leading char goes to "0"		; $08A7 ; $0E,$30
		rst	10h		; print 				; $08A9 ; $D7
		ret								; $08AA ; $C9

; =============== S U B R O U T I N E =======================================

; print drive capacity

PRN_CAP:				; CODE REF: PRN_DRV+20
		ld	a, d		; DE is zero?				; $08AB ; $7A
		or	e							; $08AC ; $B3
		jr	nz, PRN_CAP1	; divide by 2048			; $08AD ; $20,$0F
		ld	e, h		; multiply by 512 (small numbers)	; $08AF ; $5C
		ld	h, l							; $08B0 ; $65
		ld	l, 0							; $08B1 ; $2E,$00
		sla	h							; $08B3 ; $CB,$24
		rl	e							; $08B5 ; $CB,$13
		rl	d							; $08B7 ; $CB,$12
		call	PRN_CAP3						; $08B9 ; $CD,$E4,$08
		jr	PRN_CAP2						; $08BC ; $18,$1E

; ---------------------------------------------------------------------------

PRN_CAP1:				; CODE REF: PRN_CAP+2
		ld	l, h		; devide by 256 			; $08BE ; $6C
		ld	h, e							; $08BF ; $63
		ld	e, d							; $08C0 ; $5A
		ld	d, 0							; $08C1 ; $16,$00
		srl	e		; divide by 2				; $08C3 ; $CB,$3B
		rr	h							; $08C5 ; $CB,$1C
		rr	l							; $08C7 ; $CB,$1D
		srl	e		; divide by 2 (1024 in total)		; $08C9 ; $CB,$3B
		rr	h							; $08CB ; $CB,$1C
		rr	l							; $08CD ; $CB,$1D
		srl	e		; divide by 2 (2048 in total)		; $08CF ; $CB,$3B
		rr	h							; $08D1 ; $CB,$1C
		rr	l							; $08D3 ; $CB,$1D
		xor	a		; no leading char			; $08D5 ; $AF
		call	PRN_CAP4	; convert and print			; $08D6 ; $CD,$EB,$08
		ld	a, 4Dh		; symbol "M" as "MB"			; $08D9 ; $3E,$4D
		rst	10h		; print 				; $08DB ; $D7

PRN_CAP2:				; CODE REF: PRN_CAP+11
		ld	a, b							; $08DC ; $78
		cp	42h							; $08DD ; $FE,$42
		ret	z							; $08DF ; $C8
		ld	a, 42h		; just "B"				; $08E0 ; $3E,$42
		rst	10h		; print 				; $08E2 ; $D7
		ret								; $08E3 ; $C9

; ---------------------------------------------------------------------------

; print size

PRN_CAP3:				; CODE REF: PRN_CAP+E
		xor	a							; $08E4 ; $AF
		call	PRN_CAP4						; $08E5 ; $CD,$EB,$08
		ld	a, b							; $08E8 ; $78
		rst	10h							; $08E9 ; $D7
		ret								; $08EA ; $C9

; ---------------------------------------------------------------------------

; print size

PRN_CAP4:				; CODE REF: PRN_CAP+2B PRN_CAP+3A
		ld	bc, 4200h	; initials "B", 0.0			; $08EB ; $01,$00,$42
		ex	af, af' 	; save leading char			; $08EE ; $08
		ld	a, e		; is DE=0?				; $08EF ; $7B
		or	d							; $08F0 ; $B2
		jr	z, PRN_CAP5	; print small numbers			; $08F1 ; $28,$0E
		call	PRN_CAP6	; devide again				; $08F3 ; $CD,$13,$09
		ld	a, e		; E=0?					; $08F6 ; $7B
		or	a							; $08F7 ; $B7
		ld	b, 4Bh		; "K" as kB				; $08F8 ; $06,$4B
		jr	z, PRN_CAP5						; $08FA ; $28,$05
		call	PRN_CAP6	; dicide by 1024			; $08FC ; $CD,$13,$09
		ld	b, 4Dh		; "M" as MB				; $08FF ; $06,$4D

PRN_CAP5:				; CODE REF: PRN_CAP+46 PRN_CAP+4F
		push	bc		; save unit				; $0901 ; $C5
		ex	af, af' 	; restore leading char			; $0902 ; $08
		ld	c, a		; move to C				; $0903 ; $4F
		call	PRN_DEC1	; print decadic number			; $0904 ; $CD,$72,$08
		pop	bc		; restore flags 			; $0907 ; $C1
		ld	a, c		; 0.0?					; $0908 ; $79
		or	a							; $0909 ; $B7
		ret	z		; no need to print			; $090A ; $C8
		ld	a, 2Eh		; print "."				; $090B ; $3E,$2E
		rst	10h							; $090D ; $D7
		ld	a, 30h		; number to ascii			; $090E ; $3E,$30
		add	a, c							; $0910 ; $81
		rst	10h		; print 				; $0911 ; $D7
		ret								; $0912 ; $C9

; ---------------------------------------------------------------------------

; division

PRN_CAP6:				; CODE REF: PRN_CAP+48 PRN_CAP+51
		xor	a		; 0.0					; $0913 ; $AF
		ld	l, h		; devide by 512 			; $0914 ; $6C
		ld	h, e							; $0915 ; $63
		ld	e, d							; $0916 ; $5A
		ld	d, a							; $0917 ; $57
		srl	e							; $0918 ; $CB,$3B
		rr	h							; $091A ; $CB,$1C
		rr	l							; $091C ; $CB,$1D
		jr	nc, PRN_CAP7	; no more division			; $091E ; $30,$02
		add	a, 2		; "0.2" 				; $0920 ; $C6,$02

PRN_CAP7:				; CODE REF: PRN_CAP+73
		srl	e		; divide by 2				; $0922 ; $CB,$3B
		rr	h							; $0924 ; $CB,$1C
		rr	l							; $0926 ; $CB,$1D
		jr	nc, PRN_CAP8	; no more division			; $0928 ; $30,$02
		add	a, 5		; "0.5" or "0.7"			; $092A ; $C6,$05

PRN_CAP8:				; CODE REF: PRN_CAP+7D
		ld	c, a		; value to C				; $092C ; $4F
		ret								; $092D ; $C9

; ---------------------------------------------------------------------------

APITABLE:	dw	DISKSTS 	; DATA REF: APICALL+32
					; disk status (80)
		dw	DISKRW		; disk read
		dw	DISKRW		; disk write
		dw	DISKIO
		dw	DISKINFO
		dw	FILEMAP
		dw	APIERR		; unknown API code
		dw	APIERR
		dw	ESXVER		; ESX DOS version (88)
		dw	DRVSET		; set drive
		dw	DRVINFO 	; drive info				; $092E ; $1E,$0A
		dw	2000h		; tape in				; $0930 ; $63,$0A
		dw	2007h		; tape out				; $0932 ; $63,$0A
		dw	FILEHNDL	; get handle				; $0934 ; $71,$0A
		dw	2692h		; get date				; $0936 ; $95,$0B
		dw	2512h							; $0938 ; $00,$0A
		dw	236Dh							; $093A ; $DB,$09
		dw	APIERR		; unknown API codes			; $093C ; $DB,$09
		dw	APIERR							; $093E ; $18,$0C
		dw	APIERR							; $0940 ; $E4,$09
		dw	APIERR							; $0942 ; $F6,$0A
		dw	APIERR							; $0944 ; $00,$20
		dw	APIERR							; $0946 ; $07,$20
		dw	APIERR							; $0948 ; $DF,$09
		dw	MOUNT		; mount (98)				; $094A ; $92,$26
		dw	UNMOUNT 	; unmount (99)				; $094C ; $12,$25
		dw	FILEOPEN	; open file (9A)			; $094E ; $6D,$23
		dw	FILECLOSE	; closefile (9B)			; $0950 ; $DB,$09
		dw	FILECMD 	; file sync (9C)			; $0952 ; $DB,$09
		dw	FILECMD 	; file read (9D)			; $0954 ; $DB,$09
		dw	FILECMD 	; file write (9E)			; $0956 ; $DB,$09
		dw	FILECMD 	; seek (9F)				; $0958 ; $DB,$09
		dw	FILECMD 	; get position (A0)			; $095A ; $DB,$09
		dw	FILECMD 	; stat					; $095C ; $DB,$09
		dw	FILECMD 	; truncate				; $095E ; $44,$07
		dw	FILEOPEN	; open directory			; $0960 ; $08,$07
		dw	FILECMD 	; read directory			; $0962 ; $B4,$0A
		dw	FILECMD 	; tell directory			; $0964 ; $CC,$0A
		dw	FILECMD 	; seek directory			; $0966 ; $E2,$0A
		dw	FILECMD 	; rewind dir				; $0968 ; $E2,$0A
		dw	FSOPER		; get cwd				; $096A ; $E2,$0A
		dw	FSOPER		; change dir				; $096C ; $E2,$0A
		dw	FSOPER		; create dir				; $096E ; $E2,$0A
		dw	FSOPER		; remove dir				; $0970 ; $E2,$0A
		dw	FSOPER		; stat					; $0972 ; $E2,$0A
		dw	FSOPER		; unlink				; $0974 ; $B4,$0A
		dw	FSOPER		; truncate				; $0976 ; $E2,$0A
		dw	FSOPER		; chmod 				; $0978 ; $E2,$0A
		dw	FSOPER		; rename				; $097A ; $E2,$0A
		dw	FSOPER		; get free				; $097C ; $E2,$0A
		dw	loc_B18 						; $097E ; $2B,$0B
		dw	FSOPER							; $0980 ; $2B,$0B
		dw	FSOPER							; $0982 ; $2B,$0B

; =============== S U B R O U T I N E =======================================

; RST08 is redirected here

APICALL:				; CODE REF: RST08
		ex	(sp), hl	; get return address			; $0998 ; $E3
		ld	(3DFAh), a	; save ACC (next door to MEMCTRL2)	; $0999 ; $32,$FA,$3D
		ld	a, (hl) 	; read code after RST08 		; $099C ; $7E
		inc	hl		; change return address skipping code	; $099D ; $23
		ex	(sp), hl	; and save it to stack			; $099E ; $E3

APICALL1:				; CODE REF: ZX08B+3A
		push	iy		; save regs				; $099F ; $FD,$E5
		push	ix							; $09A1 ; $DD,$E5
		sub	80h		; APICODE-80				; $09A3 ; $D6,$80
		ld	iyl, a		; save for a while			; $09A5 ; $FD,$6F
		ld	ix, (3DF9h)	; IXL is MEMCTRL2, IXH is saved ACC	; $09A7 ; $DD,$2A,$F9,$3D
					; from STOREACC
		xor	a		; page 00				; $09AB ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $09AC ; $D3,$E3
		ld	a, ixl		; MEMCTRL2				; $09AE ; $DD,$7D
		ld	(3DF8h), a						; $09B0 ; $32,$F8,$3D
		push	ix		; save memory control registers 	; $09B3 ; $DD,$E5
		call	APICALL2	; find API address and call that	; $09B5 ; $CD,$C7,$09
					; function
		pop	ix							; $09B8 ; $DD,$E1
		ld	iyl, a		; save result				; $09BA ; $FD,$6F
		ld	a, ixl		; remap page				; $09BC ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $09BE ; $D3,$E3
		ld	a, iyl		; restore result			; $09C0 ; $FD,$7D
		pop	ix		; restore regs				; $09C2 ; $DD,$E1
		pop	iy							; $09C4 ; $FD,$E1
		ret								; $09C6 ; $C9

; ---------------------------------------------------------------------------

; API call

APICALL2:				; CODE REF: APICALL+1D
		ld	a, iyl		; get API code				; $09C7 ; $FD,$7D
		push	hl		; save HL				; $09C9 ; $E5
		ld	hl, APITABLE	; API calls table			; $09CA ; $21,$2E,$09
		add	a, a		; double API code (address needs two	; $09CD ; $87
					; bytes)
		add	a, l		; add doubled code to HL		; $09CE ; $85
		ld	l, a							; $09CF ; $6F
		jr	nc, APICALL3						; $09D0 ; $30,$01
		inc	h		; inc H if overflow			; $09D2 ; $24

APICALL3:				; CODE REF: APICALL+38
		ld	a, (hl) 	; read two bytes as address of API	; $09D3 ; $7E
					; subroutine
		inc	hl							; $09D4 ; $23
		ld	h, (hl) 						; $09D5 ; $66
		ld	l, a							; $09D6 ; $6F
		ld	a, ixh		; restore ACC				; $09D7 ; $DD,$7C
		ex	(sp), hl	; address to stack, restore HL		; $09D9 ; $E3
		ret			; call API function			; $09DA ; $C9

; =============== S U B R O U T I N E =======================================

; API 86, 87, 91 - 97
; just error code

APIERR: 				; DATA REF: ROM:093A ROM:093C ...
		ld	a, 14h		; missing system			; $09DB ; $3E,$14
		scf			; error flag				; $09DD ; $37
		ret								; $09DE ; $C9

; =============== S U B R O U T I N E =======================================

FILEHNDL:				; DATA REF: ROM:0948
		ld	a, (2E32h)	; get file handle			; $09DF ; $3A,$32,$2E
		or	a		; always successful			; $09E2 ; $B7
		ret								; $09E3 ; $C9

; =============== S U B R O U T I N E =======================================

; get / set drive

DRVSET: 				; DATA REF: ROM:0940
		and	a							; $09E4 ; $A7
		jr	nz, DRVSET1						; $09E5 ; $20,$05
		ld	a, (2D46h)						; $09E7 ; $3A,$46,$2D
		or	a							; $09EA ; $B7
		ret								; $09EB ; $C9

; ---------------------------------------------------------------------------

DRVSET1:				; CODE REF: DRVSET+1
		cp	2Ah		; is "*"?				; $09EC ; $FE,$2A
		ret	z		; ret if "*"				; $09EE ; $C8
		ld	c, a		; save ACC				; $09EF ; $4F
		call	sub_7D3 	; check fo r "$" or zero		; $09F0 ; $CD,$D3,$07
		ret	c		; zero, ret				; $09F3 ; $D8
		ld	a, c		; restore ACC				; $09F4 ; $79
		cp	24h		; is "$"?				; $09F5 ; $FE,$24
		jr	nz, DRVSET2						; $09F7 ; $20,$03
		ld	a, (2D4Ah)						; $09F9 ; $3A,$4A,$2D

DRVSET2:				; CODE REF: DRVSET+13
		ld	(2D46h), a						; $09FC ; $32,$46,$2D
		ret								; $09FF ; $C9

; =============== S U B R O U T I N E =======================================

; API 85 File Map

FILEMAP:				; DATA REF: ROM:0938
		and	0F8h		; A.7 to A.3 only			; $0A00 ; $E6,$F8
		ld	c, a		; save to C				; $0A02 ; $4F
		ld	hl, 2D00h						; $0A03 ; $21,$00,$2D
		ld	b, 0Ch		; 12 device at all			; $0A06 ; $06,$0C

FILEMAP1:				; CODE REF: FILEMAP+11
		ld	a, (hl) 	; read handler				; $0A08 ; $7E
		inc	hl		; move to next one			; $0A09 ; $23
		inc	hl							; $0A0A ; $23
		inc	hl							; $0A0B ; $23
		and	0F8h		; A.7 to A.3 only			; $0A0C ; $E6,$F8
		cp	c		; same as wanted?			; $0A0E ; $B9
		scf			; set CF				; $0A0F ; $37
		ret	z		; and ret if same			; $0A10 ; $C8
		djnz	FILEMAP1	; check next handler			; $0A11 ; $10,$F5
		ld	a, c		; no one found				; $0A13 ; $79
		push	bc							; $0A14 ; $C5
		call	DISKIO		; API 83 Disk IO ctrl			; $0A15 ; $CD,$71,$0A
		pop	bc							; $0A18 ; $C1
		ret	c							; $0A19 ; $D8
		ld	a, c							; $0A1A ; $79
		jp	DEV_REM 						; $0A1B ; $C3,$5F,$03

; =============== S U B R O U T I N E =======================================

; API 80 Disk Status

DISKSTS:				; DATA REF: ROM:APITABLE
		ld	(3DF4h), hl	; save registers			; $0A1E ; $22,$F4,$3D
		ld	(3DFAh), a						; $0A21 ; $32,$FA,$3D
		ld	(3DF6h), bc						; $0A24 ; $ED,$43,$F6,$3D
		ld	(3DF2h), de						; $0A28 ; $ED,$53,$F2,$3D
		call	DEV_SRCH	; search device 			; $0A2C ; $CD,$76,$03
		ccf								; $0A2F ; $3F
		ld	a, 1Fh		; error "Device busy"			; $0A30 ; $3E,$1F
		ret	c							; $0A32 ; $D8
		ld	hl, 2D24h	; device initialization routine 	; $0A33 ; $21,$24,$2D
					; pointer

DISKSTS1:				; CODE REF: DISKSTS+28
		ld	e, (hl) 	; read pointer				; $0A36 ; $5E
		inc	hl							; $0A37 ; $23
		ld	d, (hl) 						; $0A38 ; $56
		inc	hl							; $0A39 ; $23
		ld	a, d		; is D zero?				; $0A3A ; $7A
		and	a							; $0A3B ; $A7
		ld	a, 0Eh		; error "no such device"		; $0A3C ; $3E,$0E
		scf			; set error flag			; $0A3E ; $37
		ret	z		; ret if zero				; $0A3F ; $C8
		push	hl							; $0A40 ; $E5
		call	DISKSTS2	; restore regs and call init routine	; $0A41 ; $CD,$48,$0A
		pop	hl							; $0A44 ; $E1
		ret	nc							; $0A45 ; $D0
		jr	DISKSTS1	; next device				; $0A46 ; $18,$EE

; ---------------------------------------------------------------------------

DISKSTS2:				; CODE REF: DISKSTS+23
		ld	hl, (3DF4h)	; restore registers			; $0A48 ; $2A,$F4,$3D
		ld	bc, (3DF6h)						; $0A4B ; $ED,$4B,$F6,$3D
		ld	a, (3DFAh)						; $0A4F ; $3A,$FA,$3D
		push	de		; pointer to stack			; $0A52 ; $D5
		ld	de, (3DF2h)						; $0A53 ; $ED,$5B,$F2,$3D
		ret			; jump to initialization routine	; $0A57 ; $C9

; =============== S U B R O U T I N E =======================================

SWAPREG:				; CODE REF: DISKRW DISKIO
		push	de							; $0A58 ; $D5
		ld	e, iyl							; $0A59 ; $FD,$5D
		ld	a, ixh							; $0A5B ; $DD,$7C
		ld	ixh, e							; $0A5D ; $DD,$63
		pop	de							; $0A5F ; $D1
		jp	DEV_PNTR						; $0A60 ; $C3,$6B,$03

; =============== S U B R O U T I N E =======================================

; API 81, 82 Disk Read, Disk Write

DISKRW: 				; DATA REF: ROM:0930 ROM:0932
		call	SWAPREG 						; $0A63 ; $CD,$58,$0A
		ret	c							; $0A66 ; $D8
		push	hl							; $0A67 ; $E5
		call	sub_A89 						; $0A68 ; $CD,$89,$0A
		pop	hl							; $0A6B ; $E1
		jr	nc, DISKIO1						; $0A6C ; $30,$07
		ld	a, 0Ah		; error "Bad IO request"		; $0A6E ; $3E,$0A
		ret								; $0A70 ; $C9

; =============== S U B R O U T I N E =======================================

; API 83 Disk IO Control

DISKIO: 				; CODE REF: FILEMAP+15
					; DATA REF: ROM:0934
		call	SWAPREG 						; $0A71 ; $CD,$58,$0A
		ret	c							; $0A74 ; $D8

DISKIO1:				; CODE REF: DISKRW+9
		push	hl		; save HL				; $0A75 ; $E5
		ld	h, (iy+3)	; read pointer higher address		; $0A76 ; $FD,$66,$03
		ld	a, ixh		; calc pointer lower address		; $0A79 ; $DD,$7C
		add	a, a							; $0A7B ; $87
		add	a, (iy+2)						; $0A7C ; $FD,$86,$02
		ld	l, a							; $0A7F ; $6F
		jr	nc, DISKIO2	; adjust H if overflow			; $0A80 ; $30,$01
		inc	h							; $0A82 ; $24

DISKIO2:				; CODE REF: DISKIO+F
		ld	a, (hl) 	; read address from (HL)		; $0A83 ; $7E
		inc	hl							; $0A84 ; $23
		ld	h, (hl) 						; $0A85 ; $66
		ld	l, a		; to stack, restore HL			; $0A86 ; $6F
		ex	(sp), hl						; $0A87 ; $E3
		ret			; jump to address			; $0A88 ; $C9

; =============== S U B R O U T I N E =======================================

; sector

sub_A89:				; CODE REF: DISKRW+5
		push	iy		; HL=IY 				; $0A89 ; $FD,$E5
		pop	hl							; $0A8B ; $E1
		and	a		; is ACC zero?				; $0A8C ; $A7
		jr	nz, loc_A96						; $0A8D ; $20,$07
		ld	a, 7							; $0A8F ; $3E,$07
		add	a, l							; $0A91 ; $85
		ld	l, a							; $0A92 ; $6F
		jp	COMP_BCDE						; $0A93 ; $C3,$A6,$06

; ---------------------------------------------------------------------------

loc_A96:				; CODE REF: sub_A89+4
		add	a, a		; double ACC				; $0A96 ; $87
		add	a, a		; *4					; $0A97 ; $87
		add	a, a		; *8					; $0A98 ; $87
		add	a, l		; add to HL				; $0A99 ; $85
		ld	l, a							; $0A9A ; $6F
		push	hl		; save old HL				; $0A9B ; $E5
		add	a, 7							; $0A9C ; $C6,$07
		ld	l, a							; $0A9E ; $6F
		call	COMP_BCDE						; $0A9F ; $CD,$A6,$06
		pop	hl							; $0AA2 ; $E1
		ret	c		; BCDE match				; $0AA3 ; $D8
		ld	a, (hl) 						; $0AA4 ; $7E
		inc	hl							; $0AA5 ; $23
		add	a, e							; $0AA6 ; $83
		ld	e, a							; $0AA7 ; $5F
		ld	a, (hl) 						; $0AA8 ; $7E
		inc	hl							; $0AA9 ; $23
		adc	a, d							; $0AAA ; $8A
		ld	d, a							; $0AAB ; $57
		ld	a, (hl) 						; $0AAC ; $7E
		inc	hl							; $0AAD ; $23
		adc	a, c							; $0AAE ; $89
		ld	c, a							; $0AAF ; $4F
		ld	a, (hl) 						; $0AB0 ; $7E
		adc	a, b							; $0AB1 ; $88
		ld	b, a							; $0AB2 ; $47
		ret								; $0AB3 ; $C9

; =============== S U B R O U T I N E =======================================

; API 9A File Open / Dir Open

FILEOPEN:				; DATA REF: ROM:0962 ROM:0974
		call	FSOPER							; $0AB4 ; $CD,$2B,$0B
		ret	c							; $0AB7 ; $D8
		push	hl							; $0AB8 ; $E5
		ld	hl, 2CF0h	; file handlers 			; $0AB9 ; $21,$F0,$2C
		ld	a, ixh							; $0ABC ; $DD,$7C
		push	af							; $0ABE ; $F5
		add	a, l							; $0ABF ; $85
		ld	l, a							; $0AC0 ; $6F
		ld	a, iyh							; $0AC1 ; $FD,$7C
		ld	(hl), a 	; save to file data			; $0AC3 ; $77
		ld	a, ixh							; $0AC4 ; $DD,$7C
		call	sub_B85 						; $0AC6 ; $CD,$85,$0B
		pop	af							; $0AC9 ; $F1
		pop	hl							; $0ACA ; $E1
		ret								; $0ACB ; $C9

; =============== S U B R O U T I N E =======================================

; API 9B File Close

FILECLOSE:				; DATA REF: ROM:0964
		call	FILECMD 						; $0ACC ; $CD,$E2,$0A
		ret	c							; $0ACF ; $D8
		ld	a, ixh							; $0AD0 ; $DD,$7C
		push	af							; $0AD2 ; $F5
		ld	hl, 2CF0h						; $0AD3 ; $21,$F0,$2C
		call	FILECLOSE1						; $0AD6 ; $CD,$DD,$0A
		pop	af							; $0AD9 ; $F1
		ld	hl, 2E22h						; $0ADA ; $21,$22,$2E

FILECLOSE1:				; CODE REF: FILECLOSE+A
		add	a, l							; $0ADD ; $85
		ld	l, a							; $0ADE ; $6F
		xor	a							; $0ADF ; $AF
		ld	(hl), a 						; $0AE0 ; $77
		ret								; $0AE1 ; $C9

; =============== S U B R O U T I N E =======================================

FILECMD:				; CODE REF: FILECLOSE
					; DATA REF: ROM:0966 ...
		push	de							; $0AE2 ; $D5
		ld	de, 2CF0h						; $0AE3 ; $11,$F0,$2C
		add	a, e							; $0AE6 ; $83
		ld	e, a							; $0AE7 ; $5F
		ld	a, (de) 						; $0AE8 ; $1A
		and	a							; $0AE9 ; $A7
		ld	d, a							; $0AEA ; $57
		ld	a, ixh							; $0AEB ; $DD,$7C
		ld	ixh, d							; $0AED ; $DD,$62
		jr	nz, FSOPER1						; $0AEF ; $20,$3F
		ld	a, 0Dh							; $0AF1 ; $3E,$0D

FILECMD1:				; CODE REF: FSOPER+14
		pop	de							; $0AF3 ; $D1
		scf								; $0AF4 ; $37
		ret								; $0AF5 ; $C9

; =============== S U B R O U T I N E =======================================

; API 8A Drive Info

DRVINFO:				; DATA REF: ROM:0942
		ld	de, 2D01h	; second byte of first drive		; $0AF6 ; $11,$01,$2D
		ld	b, 0Ch		; 12 drives				; $0AF9 ; $06,$0C
		ld	c, 0		; counter				; $0AFB ; $0E,$00

DRVINFO1:				; CODE REF: DRVINFO+1E
		ld	a, (de) 	; read second byte of drive data	; $0AFD ; $1A
		and	a		; is zero?				; $0AFE ; $A7
		jr	z, DRVINFO2	; check next drive			; $0AFF ; $28,$10
		inc	c		; inc drive counter			; $0B01 ; $0C
		push	de		; save regs				; $0B02 ; $D5
		push	bc							; $0B03 ; $C5
		ld	c, a							; $0B04 ; $4F
		ld	a, ixl		; remap 				; $0B05 ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0B07 ; $D3,$E3
		ld	a, c							; $0B09 ; $79
		rst	08h		; API					; $0B0A ; $CF
		db	0B2h							; $0B0B ; $B2
		xor	a		; remap page 00 			; $0B0C ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0B0D ; $D3,$E3
		pop	bc		; restore regs				; $0B0F ; $C1
		pop	de							; $0B10 ; $D1

DRVINFO2:				; CODE REF: DRVINFO+9
		inc	de		; move to next drive			; $0B11 ; $13
		inc	de							; $0B12 ; $13
		inc	de							; $0B13 ; $13
		djnz	DRVINFO1	; chceck next drive			; $0B14 ; $10,$E7
		ld	a, c		; number of real drives 		; $0B16 ; $79
		ret								; $0B17 ; $C9

; ---------------------------------------------------------------------------

loc_B18:				; DATA REF: ROM:0992
		push	iy							; $0B18 ; $FD,$E5
		call	sub_7D3 						; $0B1A ; $CD,$D3,$07
		pop	bc							; $0B1D ; $C1
		ret	c							; $0B1E ; $D8
		ld	a, (iy+1)						; $0B1F ; $FD,$7E,$01
		ld	b, a							; $0B22 ; $47
		ld	d, (iy+0)						; $0B23 ; $FD,$56,$00
		ld	e, (iy+2)						; $0B26 ; $FD,$5E,$02
		ld	iyl, c							; $0B29 ; $FD,$69

; =============== S U B R O U T I N E =======================================

FSOPER: 				; CODE REF: UNMOUNT+7 FILEOPEN
					; DATA REF: ...
		call	FREEHNDL						; $0B2B ; $CD,$E7,$04
		ret	c							; $0B2E ; $D8
		push	de							; $0B2F ; $D5

FSOPER1:				; CODE REF: FILECMD+D
		ld	e, a							; $0B30 ; $5F
		ld	d, iyl							; $0B31 ; $FD,$55
		ld	a, ixh							; $0B33 ; $DD,$7C
		cp	2Ah		; "*"					; $0B35 ; $FE,$2A
		jr	nz, FSOPER2						; $0B37 ; $20,$03
		ld	a, (2D46h)						; $0B39 ; $3A,$46,$2D

FSOPER2:				; CODE REF: FSOPER+C
		call	sub_7D3 						; $0B3C ; $CD,$D3,$07
		jr	c, FILECMD1						; $0B3F ; $38,$B2
		push	af							; $0B41 ; $F5
		ld	a, (iy+1)						; $0B42 ; $FD,$7E,$01
		ld	iyh, a							; $0B45 ; $FD,$67
		ld	iyl, d							; $0B47 ; $FD,$6A
		ld	ixh, e							; $0B49 ; $DD,$63
		pop	af							; $0B4B ; $F1
		pop	de							; $0B4C ; $D1
		push	ix							; $0B4D ; $DD,$E5
		push	iy							; $0B4F ; $FD,$E5
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0B51 ; $D3,$E3
		ld	a, ixl							; $0B53 ; $DD,$7D
		ld	(3DF8h), a						; $0B55 ; $32,$F8,$3D
		ld	(3DF4h), hl						; $0B58 ; $22,$F4,$3D
		call	JUMP3DFB						; $0B5B ; $CD,$91,$03
		sub	18h							; $0B5E ; $D6,$18
		ld	l, (iy+2)	; get pointer				; $0B60 ; $FD,$6E,$02
		ld	h, (iy+3)						; $0B63 ; $FD,$66,$03
		add	a, a		; double vector index			; $0B66 ; $87
		add	a, l							; $0B67 ; $85
		ld	l, a							; $0B68 ; $6F
		jr	nc, FSOPER3						; $0B69 ; $30,$01
		inc	h		; adjust H if overflow			; $0B6B ; $24

FSOPER3:				; CODE REF: sub_422+C FSOPER+3E
		ld	a, (hl) 	; read vector				; $0B6C ; $7E
		inc	hl							; $0B6D ; $23
		ld	h, (hl) 						; $0B6E ; $66
		ld	l, a							; $0B6F ; $6F
		call	MOREAPI 	; call (HL)				; $0B70 ; $CD,$80,$0B
		ld	ixh, a		; save return value			; $0B73 ; $DD,$67
		ld	a, 0		; remap page 00 			; $0B75 ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0B77 ; $D3,$E3
		ld	a, ixh		; restore return value			; $0B79 ; $DD,$7C
		pop	iy		; restore regs				; $0B7B ; $FD,$E1
		pop	ix							; $0B7D ; $DD,$E1
		ret								; $0B7F ; $C9

; =============== S U B R O U T I N E =======================================

; call HL

MOREAPI:				; CODE REF: FSOPER+45
		push	hl		; cretae jump address			; $0B80 ; $E5
		ld	hl, (3DF4h)	; restore HL				; $0B81 ; $2A,$F4,$3D
		ret			; jump					; $0B84 ; $C9

; =============== S U B R O U T I N E =======================================

sub_B85:				; CODE REF: FILEOPEN+12
		ld	ixh, a							; $0B85 ; $DD,$67
		ld	hl, 2E22h						; $0B87 ; $21,$22,$2E
		add	a, l							; $0B8A ; $85
		ld	l, a							; $0B8B ; $6F
		ld	a, ixl							; $0B8C ; $DD,$7D
		cp	2							; $0B8E ; $FE,$02
		ret	nz							; $0B90 ; $C0
		ld	a, ixh							; $0B91 ; $DD,$7C
		ld	(hl), a 						; $0B93 ; $77
		ret								; $0B94 ; $C9

; =============== S U B R O U T I N E =======================================

; API 84 Disk (Device) Info

DISKINFO:				; DATA REF: ROM:0936
		and	a		; device 00?				; $0B95 ; $A7
		jr	z, DISKINFO4						; $0B96 ; $28,$32
		ld	b, a		; save device ID			; $0B98 ; $47
		call	DEV_PNTR	; get device data pointer		; $0B99 ; $CD,$6B,$03
		jr	nc, DISKINFO2						; $0B9C ; $30,$03

DISKINFO1:				; CODE REF: DISKINFO+11
		ld	a, 0Eh		; error "No such device"		; $0B9E ; $3E,$0E
		ret								; $0BA0 ; $C9

; ---------------------------------------------------------------------------

DISKINFO2:				; CODE REF: DISKINFO+7
		ld	c, a		; save partition ID			; $0BA1 ; $4F
		ld	a, b		; restore device ID			; $0BA2 ; $78
		and	7		; select partition			; $0BA3 ; $E6,$07
		cp	c		; match?				; $0BA5 ; $B9
		jr	c, DISKINFO1	; report error				; $0BA6 ; $38,$F6
		push	hl							; $0BA8 ; $E5
		push	iy		; device data pointer to HL		; $0BA9 ; $FD,$E5
		pop	hl							; $0BAB ; $E1
		ld	de, 2DF2h						; $0BAC ; $11,$F2,$2D
		ld	a, b		; device ID				; $0BAF ; $78
		ld	(de), a 	; save to buffer			; $0BB0 ; $12
		inc	de		; copy second byte to buffer		; $0BB1 ; $13
		inc	hl							; $0BB2 ; $23
		ldi								; $0BB3 ; $ED,$A0
		inc	hl		; move in data				; $0BB5 ; $23
		inc	hl							; $0BB6 ; $23
		and	7		; partition				; $0BB7 ; $E6,$07
		add	a, a		; multiply by 8 			; $0BB9 ; $87
		add	a, a							; $0BBA ; $87
		add	a, a							; $0BBB ; $87
		add	a, l		; add to pointer			; $0BBC ; $85
		ld	l, a							; $0BBD ; $6F
		jr	nc, DISKINFO3						; $0BBE ; $30,$01
		inc	h		; update H if overflow			; $0BC0 ; $24

DISKINFO3:				; CODE REF: DISKINFO+29
		ld	bc, 4		; 4 bytes to copy			; $0BC1 ; $01,$04,$00
		ldir			; copy 4 bytes to buffer		; $0BC4 ; $ED,$B0
		ld	c, 6							; $0BC6 ; $0E,$06
		jr	DISKINFO8						; $0BC8 ; $18,$46

; ---------------------------------------------------------------------------

; no disk selected, create list of disk available in system

DISKINFO4:				; CODE REF: DISKINFO+1
		push	hl		; save list buffer			; $0BCA ; $E5
		ld	b, 6							; $0BCB ; $06,$06
		ld	hl, 2C00h	; device data				; $0BCD ; $21,$00,$2C
		ld	de, 2DF2h						; $0BD0 ; $11,$F2,$2D

DISKINFO5:				; CODE REF: DISKINFO+70
		push	bc							; $0BD3 ; $C5
		push	hl							; $0BD4 ; $E5
		ld	a, (hl) 	; read byte				; $0BD5 ; $7E
		inc	hl		; point to next byte			; $0BD6 ; $23
		and	a		; is free?				; $0BD7 ; $A7
		jr	z, DISKINFO7	; skip if free				; $0BD8 ; $28,$25
		ld	b, a		; save device ID			; $0BDA ; $47
		and	0F8h		; extract A.7 to A.3 (disk)		; $0BDB ; $E6,$F8
		ld	c, a		; copy to C				; $0BDD ; $4F
		ld	a, b		; restore device ID			; $0BDE ; $78
		and	7		; just A.2 to A.0 (partition)		; $0BDF ; $E6,$07
		ld	b, a		; save partition to B			; $0BE1 ; $47
		ld	a, (hl) 	; read secon byte			; $0BE2 ; $7E
		ld	ixl, a		; save for a while			; $0BE3 ; $DD,$6F
		dec	hl		; back to first byte			; $0BE5 ; $2B
		xor	a		; counter				; $0BE6 ; $AF

; fill six bytes for every disk/partition

DISKINFO6:				; CODE REF: DISKINFO+68
		push	af							; $0BE7 ; $F5
		or	c		; add disk				; $0BE8 ; $B1
		ld	(de), a 	; save to buffer			; $0BE9 ; $12
		inc	de		; point to next byte in buffer		; $0BEA ; $13
		ld	a, ixl		; copy second byte			; $0BEB ; $DD,$7D
		ld	(de), a 						; $0BED ; $12
		inc	de		; point to next byte			; $0BEE ; $13
		push	bc		; save disk/partition			; $0BEF ; $C5
		inc	hl		; skip 4 bytes				; $0BF0 ; $23
		inc	hl							; $0BF1 ; $23
		inc	hl							; $0BF2 ; $23
		inc	hl							; $0BF3 ; $23
		ld	bc, 4		; copy next 4 bytes			; $0BF4 ; $01,$04,$00
		ldir								; $0BF7 ; $ED,$B0
		pop	bc							; $0BF9 ; $C1
		pop	af							; $0BFA ; $F1
		cp	b		; compare partition			; $0BFB ; $B8
		inc	a		; inc counter				; $0BFC ; $3C
		jr	c, DISKINFO6	; repeat if not match			; $0BFD ; $38,$E8

DISKINFO7:				; CODE REF: DISKINFO+43
		pop	hl		; restore device data pointer		; $0BFF ; $E1
		ld	bc, 28h 	; skip 40 bytes (device record is 40	; $0C00 ; $01,$28,$00
				; bytes in length)
		add	hl, bc		; move to next record			; $0C03 ; $09
		pop	bc		; restore device counter		; $0C04 ; $C1
		djnz	DISKINFO5	; repeat for next device		; $0C05 ; $10,$CC
		xor	a		; null as terminator			; $0C07 ; $AF
		ld	(de), a 	; put to buffer 			; $0C08 ; $12
		inc	de							; $0C09 ; $13
		ld	hl, -2DF2h	; -BUFFER				; $0C0A ; $21,$0E,$D2
		add	hl, de		; count buffer length			; $0C0D ; $19
		ld	b, h		; store to BC				; $0C0E ; $44
		ld	c, l							; $0C0F ; $4D

DISKINFO8:				; CODE REF: DISKINFO+33
		ld	hl, 2DF2h	; point to buffer			; $0C10 ; $21,$F2,$2D
		pop	de		; restore user defined location to DE	; $0C13 ; $D1
		rst	30h		; copy buffer data to desired location	; $0C14 ; $F7
		db	6							; $0C15 ; $06
		or	a		; flag OK
		ret								; $0C17 ; $C9

; =============== S U B R O U T I N E =======================================

; get ESXDOS version

ESXVER: 				; DATA REF: ROM:093E
		or	a		; flag always OK			; $0C18 ; $B7
		ld	hl, 890h	; ver 0.8.9.0				; $0C19 ; $21,$90,$08
		ret								; $0C1C ; $C9

; =============== S U B R O U T I N E =======================================

; print error message

RST20B: 				; CODE REF: RST20:RST20A
		ld	(ERR_NR), a	; save code to ZX vars			; $0C1D ; $32,$3A,$5C
		res	5, (iy+1)	; reset kbd flag			; $0C20 ; $FD,$CB,$01,$AE
		ld	sp, (ERR_SP)	; get stack address			; $0C24 ; $ED,$7B,$3D,$5C
		rst	18h		; syntax chceck or program run? 	; $0C28 ; $DF
		dw	2530h		; call ZX ROM routine at 2530h		; $0C29 ; $30,$25
		ld	hl, 16C5h	; SET-STK				; $0C2B ; $21,$C5,$16
		jp	z, JUMP2ZX	; jump to ZX ROM			; $0C2E ; $CA,$FB,$1F
		ld	hl, 0							; $0C31 ; $21,$00,$00
		ld	(iy+37h), h	; reset flag FLAGX (5C71)		; $0C34 ; $FD,$74,$37
		ld	(iy+26h), h	; higher byte of X-PTR (5C60)		; $0C37 ; $FD,$74,$26
		ld	(DEFADD), hl	; reset DEFADD (5C0B)			; $0C3A ; $22,$0B,$5C
		inc	l		; stream 1				; $0C3D ; $2C
		ld	(STRMS), hl	; set STRMS (5C16)			; $0C3E ; $22,$16,$5C
		rst	18h		; ZX ROM routine			; $0C41 ; $DF
		dw	16B0h		; set editing area			; $0C42 ; $B0,$16
		res	5, (iy+37h)	; force editing mode			; $0C45 ; $CB,$37
		rst	18h		; ZX ROM routine			; $0C48 ; $DF
		dw	0D6Eh		; CLS-LOWER clear screen		; $0C49 ; $6E,$0D
		set	5, (iy+2)	; change flags (TV-FLAGS)		; $0C4B ; $FD,$CB,$02,$EE
		res	3, (iy+2)						; $0C4F ; $FD,$CB,$02,$9E
		ld	a, (ERR_NR)	; read ERR-NR sysvar			; $0C53 ; $3A,$3A,$5C
		and	a		; zero? 				; $0C56 ; $A7
		ld	hl, (3DE8h)	; pointer to error msg			; $0C57 ; $2A,$E8,$3D
		ld	b, a		; save error code			; $0C5A ; $47
		ld	a, (3DF9h)	; mem control reg			; $0C5B ; $3A,$F9,$3D
		push	af		; save it				; $0C5E ; $F5
		jr	z, PRN_ERR3	; print error msg and ret to ZX 	; $0C5F ; $28,$31
		xor	a		; page 00				; $0C61 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0C62 ; $D3,$E3
		ld	hl, 2492h						; $0C64 ; $21,$92,$24
		push	bc							; $0C67 ; $C5
		call	sub_2426						; $0C68 ; $CD,$26,$24
		pop	bc							; $0C6B ; $C1
		jr	nc, PRN_ERR1	; print err message			; $0C6C ; $30,$1A
		cp	0Ch		; all errors except err12		; $0C6E ; $FE,$0C
		jr	nz, PRN_ERR	; print as number			; $0C70 ; $20,$05
		ld	hl, TXT_FILES	; error "Too many open files"		; $0C72 ; $21,$BA,$0C
		jr	PRN_ERR3	; print 				; $0C75 ; $18,$1B

; =============== S U B R O U T I N E =======================================

PRN_ERR:				; CODE REF: RST20B+53
		ld	a, b		; restore error code			; $0C77 ; $78
		cp	1		; is 01?				; $0C78 ; $FE,$01
		jr	z, PRN_ERR1	; print msg 01				; $0C7A ; $28,$0C
		ld	hl, 0CACh	; "ESXDOS error"			; $0C7C ; $21,$AC,$0C
		call	PRN_STRING	; print 				; $0C7F ; $CD,$A0,$0C
		ld	l, b		; error code to L			; $0C82 ; $68
		call	PRN_NUM 	; print that number			; $0C83 ; $CD,$6A,$08
		jr	PRN_ERR4						; $0C86 ; $18,$0D

; ---------------------------------------------------------------------------

PRN_ERR1:				; CODE REF: RST20B+4F PRN_ERR+3
		ld	hl, (unk_2017)	; err msg pointer			; $0C88 ; $2A,$17,$20

PRN_ERR2:				; CODE REF: PRN_ERR+17 PRN_ERR+19
		bit	7, (hl) 	; search byte with MSB set		; $0C8B ; $CB,$7E
		inc	hl							; $0C8D ; $23
		jr	z, PRN_ERR2						; $0C8E ; $28,$FB
		djnz	PRN_ERR2						; $0C90 ; $10,$F9

PRN_ERR3:				; CODE REF: RST20B+42 RST20B+58
		call	PRN_STRING	; print it				; $0C92 ; $CD,$A0,$0C

PRN_ERR4:				; CODE REF: PRN_ERR+F
		pop	af		; restore mem ctrl reg			; $0C95 ; $F1
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0C96 ; $D3,$E3
		inc	sp		; discard return address on stack	; $0C98 ; $33
		inc	sp							; $0C99 ; $33
		ld	hl, 1349h	; continue in ZX ROM			; $0C9A ; $21,$49,$13
		jp	JUMP2ZX 						; $0C9D ; $C3,$FB,$1F

; =============== S U B R O U T I N E =======================================

; print string

PRN_STRING:				; CODE REF: RST00+19A RST00+1A0
					; ...
		ld	a, (hl) 	; read char				; $0CA0 ; $7E
		cp	7Fh		; ascii <7F?				; $0CA1 ; $FE,$7F
		push	af		; save CF				; $0CA3 ; $F5
		and	7Fh		; reset MSB				; $0CA4 ; $E6,$7F
		rst	10h		; print 				; $0CA6 ; $D7
		pop	af		; restore CF				; $0CA7 ; $F1
		ret	nc		; MSB means last char			; $0CA8 ; $D0
		inc	hl		; move to next char			; $0CA9 ; $23
		jr	PRN_STRING	; repeat				; $0CAA ; $18,$F4

; ---------------------------------------------------------------------------

		db	'E'		; DATA REF: RST00+205
		db	'S'
		db	'X'
		db	'D'
		db	'O'
		db	'S'
		db	20h							; $0CB2 ; $20	; ' '
		db	65h							; $0CB3 ; $65	; 'e'
		db	72h							; $0CB4 ; $72	; 'r'
		db	72h							; $0CB5 ; $72	; 'r'
		db	6Fh							; $0CB6 ; $6F	; 'o'
		db	72h							; $0CB7 ; $72	; 'r'
		db	20h							; $0CB8 ; $20	; ' '
		db	0A3h							; $0CB9 ; $A3
TXT_FILES:
		db	54h		; T
		db	6Fh		; o
		db	6Fh		; o
		db	20h
		db	6Dh		; m
		db	61h		; a
		db	6Eh		; n
		db	79h		; y
		db	20h
		db	4Fh		; O
		db	50h		; P
		db	45h		; E
		db	4Eh		; N
		db	20h
		db	46h		; F
		db	49h		; I
		db	4Ch		; L
		db	45h		; E
		db	0D3h		; �

; =============== S U B R O U T I N E =======================================

; RST18 is redirected here
; routine reads two bytes after RST18, adds pointer to RET instruction
; and calls ZX ROM subroutine
; so stack looks like this (high to low):
; PC+2	  address two bytes higher than RST18 instruction in code
; 3DFD	  RET instruction saved in DIVMMC RAM
; xxxx	  two bytes after RST18
; and call to 1FF8+
;
; finally RST18 could be used for calling ZX ROM subroutine and return back to
; ESXDOS

RST18A: 				; CODE REF: RST18
		ld	(3DF2h), de	; save DE				; $0CAC ; $45
		ex	(sp), hl	; get return address
		ld	e, (hl) 	; read two bytes after RST18		; $0CD2 ; $5E
		inc	hl							; $0CD3 ; $23
		ld	d, (hl) 						; $0CD4 ; $56
		inc	hl							; $0CD5 ; $23
		ex	(sp), hl	; modify return address 		; $0CD6 ; $E3
		push	hl		; save original HL			; $0CD7 ; $E5
		ld	hl, 3DFDh	; pointer to RET instr			; $0CD8 ; $21,$FD,$3D
		ex	(sp), hl	; to stack, restore HL			; $0CDB ; $E3
		push	de		; save ROM address as return address	; $0CDC ; $D5
		ld	de, (3DF2h)	; restore DE				; $0CDD ; $ED,$5B,$F2,$3D
		jp	RET2ZX		; call ZX routine			; $0CE1 ; $C3,$FA,$1F

; =============== S U B R O U T I N E =======================================

; RST08 entry point is redirected here

ZX08B:					; CODE REF: ENT0008:ZX08
		ld	l, a							; $0CE4 ; $6F
		ld	a, (3DF9h)	; mem ctrl reg				; $0CE5 ; $3A,$F9,$3D
		ld	h, a		; save to H				; $0CE8 ; $67
		xor	a		; map page 00				; $0CE9 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0CEA ; $D3,$E3
		ld	a, h		; restore mem ctrl reg			; $0CEC ; $7C
		ld	(3DF8h), a	; save reg 2 to reg 1			; $0CED ; $32,$F8,$3D
		ld	a, l							; $0CF0 ; $7D
		ld	(3DFAh), a	; save ACC				; $0CF1 ; $32,$FA,$3D
		pop	hl		; restore error code pointer		; $0CF4 ; $E1
		rst	18h		; ZX ROM subroutine call		; $0CF5 ; $DF
		dw	7Bh		; get error code using ZX ROM		; $0CF6 ; $7B,$00
		inc	hl		; next byte				; $0CF8 ; $23
		push	hl		; save pointer				; $0CF9 ; $E5
		cp	0FEh		; is error code FE?			; $0CFA ; $FE,$FE
		jr	c, ZX08B2	; err code is lower			; $0CFC ; $38,$19
		jr	z, ZX08B3	; err code is FE			; $0CFE ; $28,$27
		ld	a, h		; error call from ZX ROM area?		; $0D00 ; $7C
		cp	40h		; skip if yes				; $0D01 ; $FE,$40
		jr	c, ZX08B1						; $0D03 ; $38,$0F
		ld	sp, (ERR_SP)	; SP from ERR-SP			; $0D05 ; $ED,$7B,$3D,$5C
		ld	a, (3DF8h)	; remap 				; $0D09 ; $3A,$F8,$3D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0D0C ; $D3,$E3
		ld	hl, 16C5h	; ZX ROM SET-STK			; $0D0E ; $21,$C5,$16
		jp	JUMP2ZX 	; jump to ZX				; $0D11 ; $C3,$FB,$1F

; ---------------------------------------------------------------------------

ZX08B1: 				; CODE REF: ZX08B+1F
		ld	a, 1							; $0D14 ; $3E,$01
		rst	20h							; $0D16 ; $E7

ZX08B2: 				; CODE REF: ZX08B+18
		cp	1Bh							; $0D17 ; $FE,$1B
		jr	c, ZX08B3						; $0D19 ; $38,$0C
		push	ix							; $0D1B ; $DD,$E5
		pop	hl							; $0D1D ; $E1
		call	APICALL1						; $0D1E ; $CD,$9F,$09
		push	hl							; $0D21 ; $E5
		pop	ix							; $0D22 ; $DD,$E1
		jp	RET2ZX		; return to ZX ROM			; $0D24 ; $C3,$FA,$1F

; ---------------------------------------------------------------------------

ZX08B3: 				; CODE REF: ZX08B+1A ZX08B+35
		bit	7, (iy+0)	; MSB of ERR-NR 			; $0D27 ; $FD,$CB,$00,$7E
		ld	(ERR_NR), a	; set ZX var				; $0D2B ; $32,$3A,$5C
		ld	hl, (CH_ADD)	; next char interpreted 		; $0D2E ; $2A,$5D,$5C
		ld	(X_PTR), hl	; next char after "?"			; $0D31 ; $22,$5F,$5C
		jp	z, ZX80B9						; $0D34 ; $CA,$8A,$0D
		cp	0Bh		; up					; $0D37 ; $FE,$0B
		jr	z, ZX80B4						; $0D39 ; $28,$11
		cp	0Eh		; num					; $0D3B ; $FE,$0E
		jr	z, ZX80B4						; $0D3D ; $28,$0D
		cp	17h		; tab					; $0D3F ; $FE,$17
		jr	z, ZX80B4						; $0D41 ; $28,$09
		cp	19h							; $0D43 ; $FE,$19
		jr	z, ZX80B4						; $0D45 ; $28,$05
		cp	1							; $0D47 ; $FE,$01
		jp	nz, ZX80B9						; $0D49 ; $C2,$8A,$0D

ZX80B4: 				; CODE REF: ZX08B+55 ZX08B+59 ...
		bit	5, (iy+37h)	; FLAGX (edit/input)			; $0D4C ; $FD,$CB,$37,$6E
		jp	nz, ZX80B9	; input mode				; $0D50 ; $C2,$8A,$0D
		ld	de, (E_LINE)	; addr of command			; $0D53 ; $ED,$5B,$59,$5C
		and	a		; reset CF				; $0D57 ; $A7
		sbc	hl, de		; count delta				; $0D58 ; $ED,$52
		jr	c, ZX08B5						; $0D5A ; $38,$09
		rst	18h		; call ZX ROM E-LINE-NO routine 	; $0D5C ; $DF
		dw	19FBh							; $0D5D ; $FB,$19
		ld	hl, (CH_ADD)	; read CH-ADD				; $0D5F ; $2A,$5D,$5C
		dec	hl							; $0D62 ; $2B
		jr	ZX08B6							; $0D63 ; $18,$09

; ---------------------------------------------------------------------------

ZX08B5: 				; CODE REF: ZX08B+76
		ld	hl, (PPC)	; PPC (line number)			; $0D65 ; $2A,$45,$5C
		rst	18h		; call ZX ROM LINE-ADDR routine 	; $0D68 ; $DF
		dw	196Eh							; $0D69 ; $6E,$19
		inc	hl							; $0D6B ; $23
		inc	hl							; $0D6C ; $23
		inc	hl							; $0D6D ; $23

ZX08B6: 				; CODE REF: ZX08B+7F
		ld	a, (iy+0Dh)	; SUBPPC line number			; $0D6E ; $FD,$7E,$0D
		and	a		; zero? 				; $0D71 ; $A7
		jr	nz, ZX08B7						; $0D72 ; $20,$01
		inc	a							; $0D74 ; $3C

ZX08B7: 				; CODE REF: ZX08B+8E
		ld	d, a		; statement				; $0D75 ; $57
		ld	e, 0		; token 0				; $0D76 ; $1E,$00
		rst	18h		; call ZX ROM EACH-STMT 		; $0D78 ; $DF
		dw	198Bh							; $0D79 ; $8B,$19
		rst	30h		; system call				; $0D7B ; $F7
		db	3		; call ZX ROM 2530: SYNTAX-Z		; $0D7C ; $03
		jr	nz, ZX08B8						; $0D7D ; $20,$03
		rst	18h		; call ZX ROM REMOVE-FP 		; $0D7F ; $DF
		dw	11A7h							; $0D80 ; $A7,$11

ZX08B8: 				; CODE REF: ZX08B+99
		rst	18h		; call ZX ROM SET-WORK
		dw	16BFh							; $0D81 ; $11,$DF
		rst	30h
		db	2							; $0D86 ; $02
		call	loc_2014						; $0D87 ; $CD,$14,$20

ZX80B9: 				; CODE REF: ZX08B+50 ZX08B+65 ...
		ld	a, (3DF8h)	; mem ctrl reg 1			; $0D8A ; $3A,$F8,$3D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0D8D ; $D3,$E3
		res	3, (iy+2)						; $0D8F ; $FD,$CB,$02,$9E
		ld	hl, 58h 	; ZX ROM ERROR-3			; $0D93 ; $21,$58,$00
		jp	JUMP2ZX 	; jump to ZX ROM			; $0D96 ; $C3,$FB,$1F

; ---------------------------------------------------------------------------

; dot command

DOTCMD: 	call	SYSFILE 						; $0D99 ; $CD,$D4,$0D
		jp	c, RST20						; $0D9C ; $DA,$20,$00
		call	ZXSTRM							; $0D9F ; $CD,$F0,$0D
		ld	hl, (2E46h)						; $0DA2 ; $2A,$46,$2E
		ld	a, 2							; $0DA5 ; $3E,$02
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0DA7 ; $D3,$E3
		call	loc_2000						; $0DA9 ; $CD,$00,$20
		ld	(3DE8h), hl						; $0DAC ; $22,$E8,$3D
		jp	c, RST20						; $0DAF ; $DA,$20,$00
		ld	a, 0		; remap page 00 			; $0DB2 ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0DB4 ; $D3,$E3
		jp	byte_24B4+0FDh						; $0DB6 ; $C3,$B1,$25

; ---------------------------------------------------------------------------

; dot command params

		push	hl							; $0DB9 ; $E5
		call	SYSFILE 						; $0DBA ; $CD,$D4,$0D
		pop	hl							; $0DBD ; $E1
		jr	c, loc_DC7						; $0DBE ; $38,$07
		ld	a, 2		; map page 02				; $0DC0 ; $3E,$02
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0DC2 ; $D3,$E3
		call	loc_2000						; $0DC4 ; $CD,$00,$20

loc_DC7:				; CODE REF: ROM:0DBE
		push	af							; $0DC7 ; $F5
		ld	a, 0							; $0DC8 ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0DCA ; $D3,$E3
		ld	a, (3DF0h)						; $0DCC ; $3A,$F0,$3D
		ld	(3DF8h), a						; $0DCF ; $32,$F8,$3D
		pop	af							; $0DD2 ; $F1
		ret								; $0DD3 ; $C9

; =============== S U B R O U T I N E =======================================

; read system file and save to RAM

SYSFILE:				; CODE REF: ROM:0D99 ROM:0DBA
		ld	b, a		; save ACC (file handle?)		; $0DD4 ; $47
		ld	a, 2		; map page 02				; $0DD5 ; $3E,$02
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0DD7 ; $D3,$E3
		ld	a, b		; restore ACC				; $0DD9 ; $78
		push	bc							; $0DDA ; $C5
		ld	hl, 2000h	; RAM 2000 - 3C00			; $0DDB ; $21,$00,$20
		ld	bc, 1C00h						; $0DDE ; $01,$00,$1C
		rst	08h		; API					; $0DE1 ; $CF
		db	9Dh		; file read				; $0DE2 ; $9D
		pop	bc							; $0DE3 ; $C1
		push	af		; save err flag 			; $0DE4 ; $F5
		ld	a, b		; restore ACC				; $0DE5 ; $78
		rst	08h		; API					; $0DE6 ; $CF
		db	9Bh		; file close				; $0DE7 ; $9B
		pop	af		; restore err flag			; $0DE8 ; $F1
		ld	b, a		; store err flag while remapping	; $0DE9 ; $47
		ld	a, 0		; map page 00				; $0DEA ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $0DEC ; $D3,$E3
		ld	a, b		; finally restore err flag		; $0DEE ; $78
		ret								; $0DEF ; $C9

; =============== S U B R O U T I N E =======================================

ZXSTRM: 				; CODE REF: ROM:0D9F
		ld	a, 2		; stream #02				; $0DF0 ; $3E,$02
		rst	18h		; call ZX ROM CHAN-OPEN 		; $0DF2 ; $DF
		dw	1601h							; $0DF3 ; $01,$16
		ret								; $0E1E ; $F8

; ---------------------------------------------------------------------------

		dw	0E5Dh
		dw	31AEh
		dw	16F4h
		dw	16A5h
		dw	16ADh
		dw	1903h
		dw	313Eh
		dw	36CFh
		dw	355Ch
		dw	3614h
		dw	3683h
		dw	33E7h
		dw	3417h
		dw	355Ch
		dw	36C5h
		dw	36C9h
		dw	168Dh
		dw	33C2h
		dw	330Bh
		dw	3561h
		dw	35F8h
		dw	35B2h
		dw	364Fh
		dw	32A5h
		dw	31C0h
		dw	3520h
		dw	0E31h
		dw	0E30h
		dw	32FBh
		ret


; ---------------------------------------------------------------------------

; dev info

		ex	de,hl
		ld	a,b
		call	link_144
		ld	a,d
		call	link_144
		ld	a,e
		call	link_144
		push	iy
		pop	hl
		ld	l,18h			
		ld	bc,0004h
		rst	30h
		db	06h
		ld	l, 4							; $0E22 ; $4F
		rst	30h							; $0E4A ; $F7
		db	04h							; $0E4B ; $04
		ld	l, 0Ch							; $0E4C ; $2E,$0C
		rst	30h							; $0E4E ; $F7
		db	04h							; $0E4F ; $04
		ex	de, hl							; $0E50 ; $EB
		or	a							; $0E51 ; $B7
		ret								; $0E52 ; $C9

; --------------------------------------------------------------

link_144:	ld	hl, 3DFAh	; esx vars				; $0E53 ; $21,$FA,$3D
		ld	(hl),a		; store ACC				; $0E56 ; $77
		ld	bc, 0001						; $0E57 ; $01,$01,$00
		rst	30h		; syscall				; $0E5A ; $F7
		db	06h		; memcopy				; $0E5B ; $06,$C9
		ret

; ---------------------------------------------------------------------------

; FAT16/FAT32 filesystem initialization entry.
; allocate a free partition descriptor and initialize its filesystem state.
loc_E5D:
		push	bc							; $0E5D ; $C5
loc_E5E:
		call	sub_E74 						; $0E5E ; $CD,$74,$0E
		pop	bc							; $0E61 ; $C1
		ret	c							; $0E62 ; $D8
		push	hl							; $0E63 ; $E5
		pop	iy							; $0E64 ; $FD,$E1
		ld	(hl), c 	; save CBED				; $0E66 ; $71
		inc	l							; $0E67 ; $2C
		ld	(hl), b 						; $0E68 ; $70
		inc	l							; $0E69 ; $2C
		ld	(hl), e 						; $0E6A ; $73
		inc	l							; $0E6B ; $2C
		ld	(hl), d 						; $0E6C ; $72
		call	sub_E87 						; $0E6D ; $CD,$87,$0E
		ld	a, (iy+1)						; $0E70 ; $FD,$7E,$01
		ret								; $0E73 ; $C9

; =============== S U B R O U T I N E =======================================

; Find a free partition descriptor at $2000/$2100/$2200/$2300

sub_E74:				; CODE REF: ROM:loc_E5E
		ld	hl, 2000h	; check 2000, 2100, 2200 and 2300 for	; $0E74 ; $21,$00,$20
					; zero
		ld	b, 4							; $0E77 ; $06,$04

loc_E79:				; CODE REF: sub_E74+9
		ld	a, (hl) 	; read byte				; $0E79 ; $7E
		and	a		; is zero?				; $0E7A ; $A7
		ret	z		; ret if zero				; $0E7B ; $C8
		inc	h		; move 256 bytes forward		; $0E7C ; $24
		djnz	loc_E79 	; try next record			; $0E7D ; $10,$FA
		scf			; no record found			; $0E7F ; $37
		ret								; $0E80 ; $C9

; ---------------------------------------------------------------------------

; FAT init error

loc_E81:				; CODE REF: sub_E87+E sub_E87+16
					; ...
		xor	a							; $0E81 ; $AF
		ld	(iy+0), a						; $0E82 ; $FD,$77,$00
		scf								; $0E85 ; $37
		ret								; $0E86 ; $C9

; =============== S U B R O U T I N E =======================================

; parse FAT16/FAT32 boot sector and initialize partition filesystem parameters.
sub_E87:				; CODE REF: ROM:0E6D

		ld	hl, 2D00h						; $0E87 ; $21,$00,$2D
		ld	bc, 0							; $0E8A ; $01,$00,$00
		ld	de, 0							; $0E8D ; $11,$00,$00
		push	hl							; $0E90 ; $E5
		call	sub_10A5	; read sector				; $0E91 ; $CD,$A5,$10
		pop	hl							; $0E94 ; $E1
		jr	c, loc_E81	; error 				; $0E95 ; $38,$EA
		inc	h							; $0E97 ; $24
		ld	l, 0FEh 						; $0E98 ; $2E,$FE
		ld	a, (hl) 						; $0E9A ; $7E
		inc	l							; $0E9B ; $2C
		and	(hl)							; $0E9C ; $A6
		jr	nz, loc_E81	; error 				; $0E9D ; $20,$E2
		dec	h							; $0E9F ; $25
		ld	l, 0Bh		; check sector size			; $0EA0 ; $2E,$0B
		ld	a, (hl) 						; $0EA2 ; $7E
		inc	l							; $0EA3 ; $2C
		or	(hl)							; $0EA4 ; $B6
		cp	2		; 512 bytes?				; $0EA5 ; $FE,$02
		jr	nz, loc_E81	; error 				; $0EA7 ; $20,$D8
		ld	l, 10h		; FAT table copies			; $0EA9 ; $2E,$10
		ld	a, (hl) 						; $0EAB ; $7E
		cp	2		; must be 2 copies			; $0EAC ; $FE,$02
		jr	nz, loc_E81	; error if not				; $0EAE ; $20,$D1
		ld	hl, 2D00h	; sectors				; $0EB0 ; $21,$00,$2D
		ld	l, 13h							; $0EB3 ; $2E,$13
		ld	e, (hl) 						; $0EB5 ; $5E
		inc	l							; $0EB6 ; $2C
		ld	d, (hl) 						; $0EB7 ; $56
		ld	a, d							; $0EB8 ; $7A
		or	e							; $0EB9 ; $B3
		jr	nz, loc_EC6						; $0EBA ; $20,$0A
		ld	l, 20h							; $0EBC ; $2E,$20
		rst	30h							; $0EBE ; $F7
		db	01h							; $0EBF ; $01,$FD,$70
		ld	(iy+1Bh) ,b						; $0EC2 ; $1B
		ld	(iy+1Ah), c						; $0EC3 ; $FD,$71,$1A

loc_EC6:				; CODE REF: sub_E87+33
		ld	(iy+19h), d						; $0EC6 ; $FD,$72,$19
		ld	(iy+18h), e						; $0EC9 ; $FD,$73,$18
		ld	l, 0Dh							; $0ECC ; $2E,$0D
		ld	a, (hl) 						; $0ECE ; $7E
		ld	(iy+25h), a	; cluster size				; $0ECF ; $FD,$77,$25
		inc	l							; $0ED2 ; $2C
		ld	e, (hl) 						; $0ED3 ; $5E
		inc	l							; $0ED4 ; $2C
		ld	d, (hl) 						; $0ED5 ; $56
		ld	(iy+1Eh), d						; $0ED6 ; $FD,$72,$1E
		ld	(iy+1Dh), e						; $0ED9 ; $FD,$73,$1D
		ld	l, 3Ah							; $0EDC ; $2E,$3A
		ld	a, (hl) 						; $0EDE ; $7E
		cp	32h							; $0EDF ; $FE,$32
		jr	z, loc_E81	; FAT12 				; $0EE1 ; $28,$9E
		dec	l							; $0EE3 ; $2D
		ld	a, (hl) 						; $0EE4 ; $7E
		ld	l, 36h							; $0EE5 ; $2E,$36
		cp	31h							; $0EE7 ; $FE,$31
		ld	a, 0							; $0EE9 ; $3E,$00
		jr	z, loc_EF0	; FAT16 				; $0EEB ; $28,$03
		ld	l, 52h							; $0EED ; $2E,$52
		inc	a		; FAT32 				; $0EEF ; $3C

loc_EF0:				; CODE REF: sub_E87+64
		ld	(iy+1Ch), a	; save FAT type 			; $0EF0 ; $FD,$77,$1C
		push	de							; $0EF3 ; $D5
		push	iy							; $0EF4 ; $FD,$E5
		pop	de							; $0EF6 ; $D1
		ld	e, 4							; $0EF7 ; $1E,$04
		ld	bc, 5		; 5 bytes to copy			; $0EF9 ; $01,$05,$00
		ldir			; copy					; $0EFC ; $ED,$B0
		pop	de							; $0EFE ; $D1
		cp	1							; $0EFF ; $FE,$01
		jr	z, loc_F45	; FAT32 				; $0F01 ; $28,$42
		push	hl							; $0F03 ; $E5
		ld	l, 16h							; $0F04 ; $2E,$16
		ld	a, (hl) 						; $0F06 ; $7E
		inc	l							; $0F07 ; $2C
		ld	h, (hl) 						; $0F08 ; $66
		ld	l, a							; $0F09 ; $6F
		xor	a		; sector size				; $0F0A ; $AF
		ld	(iy+22h), a						; $0F0B ; $FD,$77,$22
		ld	(iy+21h), a						; $0F0E ; $FD,$77,$21
		ld	(iy+20h), h						; $0F11 ; $FD,$74,$20
		ld	(iy+1Fh), l						; $0F14 ; $FD,$75,$1F
		sla	l		; double HL				; $0F17 ; $CB,$25
		rl	h							; $0F19 ; $CB,$14
		add	hl, de							; $0F1B ; $19
		ex	de, hl							; $0F1C ; $EB
		ld	(iy+24h), d						; $0F1D ; $FD,$72,$24
		ld	(iy+23h), e						; $0F20 ; $FD,$73,$23
		pop	hl							; $0F23 ; $E1
		ld	l, 11h							; $0F24 ; $2E,$11
		ld	a, (hl) 						; $0F26 ; $7E
		inc	l							; $0F27 ; $2C
		ld	h, (hl) 						; $0F28 ; $66
		ld	l, a							; $0F29 ; $6F
		srl	h		; HL div by 16				; $0F2A ; $CB,$3C
		rr	l							; $0F2C ; $CB,$1D
		srl	h							; $0F2E ; $CB,$3C
		rr	l							; $0F30 ; $CB,$1D
		srl	h							; $0F32 ; $CB,$3C
		rr	l							; $0F34 ; $CB,$1D
		srl	h							; $0F36 ; $CB,$3C
		rr	l							; $0F38 ; $CB,$1D
		ld	(iy+42h), l						; $0F3A ; $FD,$75,$42
		ld	bc, 0							; $0F3D ; $01,$00,$00
		call	PLUS_BCDE						; $0F40 ; $CD,$42,$08
		jr	loc_F6F 						; $0F43 ; $18,$2A

; ---------------------------------------------------------------------------

; FAT32 processing

loc_F45:				; CODE REF: sub_E87+7A
		push	iy							; $0F45 ; $FD,$E5
		pop	de							; $0F47 ; $D1
		ld	e, 26h							; $0F48 ; $1E,$26
		ld	l, 2Ch							; $0F4A ; $2E,$2C
		ldi								; $0F4C ; $ED,$A0
		ldi								; $0F4E ; $ED,$A0
		ldi								; $0F50 ; $ED,$A0
		ldi								; $0F52 ; $ED,$A0
		ld	l, 24h							; $0F54 ; $2E,$24
		rst	30h							; $0F56 ; $F7
		db	1							; $0F57 ; $01
		ld	(iy+22h), b	; save BCDE				; $0F57 ; $01,$FD,$70
		ld	(iy+21h), c						; $0F5A ; $22,$FD,$71
		ld	(iy+20h), d						; $0F5D ; $21,$FD,$72
		ld	(iy+1Fh), e						; $0F62 ; $73
		sla	e		; multiply by 2 			; $0F64 ; $CB,$23
		rl	d							; $0F66 ; $CB,$12
		rl	c							; $0F68 ; $CB,$11
		rl	b							; $0F6A ; $CB,$10
		call	sub_1182						; $0F6C ; $CD,$82,$11

loc_F6F:				; CODE REF: sub_E87+BC
		ld	h, 0							; $0F6F ; $26,$00
		ld	l, (iy+25h)	; divisor/multiplier			; $0F71 ; $FD,$6E,$25
		sla	l		; double				; $0F74 ; $CB,$25
		rl	h							; $0F76 ; $CB,$14
		call	SUB_BCDE						; $0F78 ; $CD,$47,$08
		ld	(iy+2Dh), b	; save BCDE				; $0F7B ; $FD,$70,$2D
		ld	(iy+2Ch), c						; $0F7E ; $FD,$71,$2C
		ld	(iy+2Bh), d						; $0F81 ; $FD,$72,$2B
		ld	(iy+2Ah), e						; $0F84 ; $FD,$73,$2A
		call	sub_F95 						; $0F87 ; $CD,$95,$0F
		call	sub_FC5 						; $0F8A ; $CD,$C5,$0F
		call	sub_1074						; $0F8D ; $CD,$74,$10
		call	sub_1030						; $0F90 ; $CD,$30,$10
		or	a		; flag: OK				; $0F93 ; $B7
		ret								; $0F94 ; $C9

; =============== S U B R O U T I N E =======================================

; calculate number of data clusters from data sectors and sectors-per-cluster

sub_F95:				; CODE REF: sub_E87+100
		ld	h, (iy+19h)						; $0F95 ; $FD,$66,$19
		ld	l, (iy+18h)						; $0F98 ; $FD,$6E,$18
		or	a		; clear CF				; $0F9B ; $B7
		sbc	hl, de							; $0F9C ; $ED,$52
		ex	de, hl							; $0F9E ; $EB
		ld	h, (iy+1Bh)						; $0F9F ; $FD,$66,$1B
		ld	l, (iy+1Ah)						; $0FA2 ; $FD,$6E,$1A
		sbc	hl, bc							; $0FA5 ; $ED,$42
		ld	a, (iy+25h)	; divisor				; $0FA7 ; $FD,$7E,$25

loc_FAA:				; CODE REF: sub_F95+21
		srl	a		; check division factor 		; $0FAA ; $CB,$3F
		jr	c, loc_FB8						; $0FAC ; $38,$0A
		srl	h		; divide by 2				; $0FAE ; $CB,$3C
		rr	l							; $0FB0 ; $CB,$1D
		rr	d							; $0FB2 ; $CB,$1A
		rr	e							; $0FB4 ; $CB,$1B
		jr	loc_FAA 	; repeat division			; $0FB6 ; $18,$F2

; ---------------------------------------------------------------------------

loc_FB8:				; CODE REF: sub_F95+17
		ld	(iy+3Eh), e	; save EDHL				; $0FB8 ; $FD,$73,$3E
		ld	(iy+3Fh), d						; $0FBB ; $FD,$72,$3F
		ld	(iy+40h), l						; $0FBE ; $FD,$75,$40
		ld	(iy+41h), h						; $0FC1 ; $FD,$74,$41
		ret								; $0FC4 ; $C9

; =============== S U B R O U T I N E =======================================

; FAT32 only: read/validate FSInfo and initialize free-cluster count

sub_FC5:				; CODE REF: sub_E87+103
		ld	a, (iy+1Ch)						; $0FC5 ; $FD,$7E,$1C
		cp	1							; $0FC8 ; $FE,$01
		jr	nz, loc_101E	; FAT16 				; $0FCA ; $20,$52
		ld	hl, 2D30h						; $0FCC ; $21,$30,$2D
		ld	a, (hl) 						; $0FCF ; $7E
		dec	a							; $0FD0 ; $3D
		jr	nz, loc_101E	; no filesystem info			; $0FD1 ; $20,$4B
		ld	hl, 3E00h						; $0FD3 ; $21,$00,$3E
		ld	bc, 0							; $0FD6 ; $01,$00,$00
		ld	de, 1							; $0FD9 ; $11,$01,$00
		push	hl							; $0FDC ; $E5
		call	sub_10A5						; $0FDD ; $CD,$A5,$10
		pop	hl							; $0FE0 ; $E1
		jr	c, loc_101E						; $0FE1 ; $38,$3B
		inc	h							; $0FE3 ; $24
		ld	l, 0E4h 						; $0FE4 ; $2E,$E4
		ld	a, (hl) 						; $0FE6 ; $7E
		inc	l							; $0FE7 ; $2C
		xor	(hl)							; $0FE8 ; $AE
		inc	l							; $0FE9 ; $2C
		add	a, (hl) 						; $0FEA ; $86
		inc	l							; $0FEB ; $2C
		and	(hl)							; $0FEC ; $A6
		cp	41h							; $0FED ; $FE,$41
		jr	nz, loc_101E	; no filesystem info			; $0FEF ; $20,$2D
		ld	l, 0FEh 						; $0FF1 ; $2E,$FE
		ld	a, (hl) 						; $0FF3 ; $7E
		inc	l							; $0FF4 ; $2C
		and	(hl)							; $0FF5 ; $A6
		jr	nz, loc_101E	; no filesystem info			; $0FF6 ; $20,$26
		ld	a, 1							; $0FF8 ; $3E,$01
		ld	(iy+3Dh), a						; $0FFA ; $FD,$77,$3D
		ld	a, (2D41h)						; $0FFD ; $3A,$41,$2D
		and	1							; $1000 ; $E6,$01
		jr	nz, loc_101E	; no filesystem info			; $1002 ; $20,$1A
		ld	l, 0E8h 						; $1004 ; $2E,$E8
		rst	30h							; $1006 ; $F7
		db	1							; $1007 ; $01
		ld	a, b		; check if BCDE is zero 		; $1007 ; $01,$78,$B1
		or	c
		or	d							; $100A ; $B2
		or	e							; $100B ; $B3
		jr	z, loc_101E	; zero					; $100C ; $28,$10
		call	WR_BCDE57						; $100E ; $CD,$DF,$11
		rst	30h							; $1011 ; $F7
		db	1							; $1012 ; $01
		ld	a, b		; check if BCDE is FF FF FF FF		; $1012 ; $01,$78,$A1
		and	c
		and	d							; $1015 ; $A2
		and	e							; $1016 ; $A3
		cp	0FFh							; $1017 ; $FE,$FF
		jr	z, loc_1027	; change to  00 00 00 02		; $1019 ; $28,$0C
		jp	WR_BCDE53						; $101B ; $C3,$C5,$11

; ---------------------------------------------------------------------------

loc_101E:				; CODE REF: sub_FC5+5 sub_FC5+C

		ld	bc, 0FFFFh	; BCDE to FF FF FF FF			; $101E ; $01,$FF,$FF
		ld	de, 0FFFFh						; $1021 ; $11,$FF,$FF
		call	WR_BCDE57	; save BCDE				; $1024 ; $CD,$DF,$11

loc_1027:				; CODE REF: sub_FC5+54
		ld	bc, 0							; $1027 ; $01,$00,$00
		ld	de, 2							; $102A ; $11,$02,$00
		jp	WR_BCDE53						; $102D ; $C3,$C5,$11

; =============== S U B R O U T I N E =======================================

; find/read volume label

sub_1030:				; CODE REF: sub_E87+109
		ld	hl, 142Ch						; $1030 ; $21,$2C,$14
		ld	a, 8							; $1033 ; $3E,$08
		call	sub_1486						; $1035 ; $CD,$86,$14
		jr	nc, loc_103D						; $1038 ; $30,$03
		ld	hl, 2D2Bh						; $103A ; $21,$2B,$2D

loc_103D:				; CODE REF: sub_1030+8
		push	iy							; $103D ; $FD,$E5
		pop	de							; $103F ; $D1
		ld	e, 0Ch							; $1040 ; $1E,$0C
		ld	a, (hl) 						; $1042 ; $7E
		and	a							; $1043 ; $A7
		jr	nz, loc_1049						; $1044 ; $20,$03

loc_1046:				; CODE REF: COPYFN+18
		ld	hl, TXT_NONAME						; $1046 ; $21,$6B,$10

loc_1049:				; CODE REF: sub_1030+14
		call	COPYFN							; $1049 ; $CD,$4D,$10
		ret								; $104C ; $C9

; =============== S U B R O U T I N E =======================================

; convert fixed 11-byte FAT name/label to a zero-terminated string

COPYFN: 				; CODE REF: sub_1030:loc_1049
		ld	b, 0Bh		; 11 bytes				; $104D ; $06,$0B

COPYFN1:				; CODE REF: COPYFN+A
		ld	a, (hl) 	; read byte				; $104F ; $7E
		cp	20h		; space?				; $1050 ; $FE,$20
		jr	z, COPYFN3	; space, jump				; $1052 ; $28,$06

COPYFN2:				; CODE REF: COPYFN+13
		ld	(de), a 	; copy char to dest			; $1054 ; $12
		inc	hl		; change pointers			; $1055 ; $23
		inc	de							; $1056 ; $13
		djnz	COPYFN1 	; copy next byte			; $1057 ; $10,$F6
		ret								; $1059 ; $C9

; ---------------------------------------------------------------------------

COPYFN3:				; CODE REF: COPYFN+5
		inc	hl		; check next byte			; $105A ; $23
		ld	a, (hl) 						; $105B ; $7E
		cp	20h		; double zero?				; $105C ; $FE,$20
		dec	hl							; $105E ; $2B
		ld	a, (hl) 	; read byte				; $105F ; $7E
		jr	nz, COPYFN2	; write single space			; $1060 ; $20,$F2
		ld	a, b		; check counter 			; $1062 ; $78
		cp	0Bh		; double zero at begining?		; $1063 ; $FE,$0B
		jr	z, loc_1046	; use "UNNAMED" 			; $1065 ; $28,$DF
		ld	a, 0		; use 00 instead of " " 		; $1067 ; $3E,$00
		ld	(de), a 						; $1069 ; $12
		ret			; end of coping 			; $106A ; $C9

; ---------------------------------------------------------------------------

TXT_NONAME:	db	'U'		; DATA REF: sub_1030:loc_1046
		db	'N'
		db	'N'
		db	'A'
		db	'M'
		db	'E'
		db	'D'
		db	' '
		db	' '							; $1073 ; $20	; ' '

; =============== S U B R O U T I N E =======================================

; initialize current directory and path to root "/"

sub_1074:				; CODE REF: sub_E87+106
		call	sub_1178						; $1074 ; $CD,$78,$11
		call	sub_108A						; $1077 ; $CD,$8A,$10
		push	iy							; $107A ; $FD,$E5
		pop	hl							; $107C ; $E1
		ld	l, 80h							; $107D ; $2E,$80
		ld	a, 2Fh							; $107F ; $3E,$2F
		ld	(hl), a 						; $1081 ; $77
		inc	l							; $1082 ; $2C
		ld	a, l							; $1083 ; $7D
		ld	(iy+7Fh), l						; $1084 ; $FD,$75,$7F
		xor	a							; $1087 ; $AF
		ld	(hl), a 						; $1088 ; $77
		ret								; $1089 ; $C9

; =============== S U B R O U T I N E =======================================

; store current-directory cluster in the filesystem descriptor
; FAT32: cluster 0 is replaced by the filesystem root-directory cluster

sub_108A:				; CODE REF: sub_1074+3
		ld	a, (iy+1Ch)						; $108A ; $FD,$7E,$1C
		cp	1							; $108D ; $FE,$01
		jr	nz, loc_1098						; $108F ; $20,$07
		ld	a, b		; is BCDE zero? 			; $1091 ; $78
		or	c							; $1092 ; $B1
		or	d							; $1093 ; $B2
		or	e							; $1094 ; $B3
		call	z, sub_1178						; $1095 ; $CC,$78,$11

loc_1098:				; CODE REF: sub_108A+5
		ld	(iy+31h), b	; save EDCB				; $1098 ; $FD,$70,$31
		ld	(iy+30h), c						; $109B ; $FD,$71,$30
		ld	(iy+2Fh), d						; $109E ; $FD,$72,$2F
		ld	(iy+2Eh), e						; $10A1 ; $FD,$73,$2E
		ret								; $10A4 ; $C9

; =============== S U B R O U T I N E =======================================

; read one disk sector from the current filesystem device

sub_10A5:				; CODE REF: sub_E87+A sub_FC5+18
					; ...
		push	bc		; save regs				; $10A5 ; $C5
		push	de							; $10A6 ; $D5
		ld	a, (iy+1)						; $10A7 ; $FD,$7E,$01
		rst	08h		; API					; $10AA ; $CF
		db	81h							; $10AB ; $81
		pop	de		; restore regs				; $10AC ; $D1
		pop	bc							; $10AD ; $C1
		ret								; $10AE ; $C9

; =============== S U B R O U T I N E =======================================

; write one disk sector to the current filesystem device

sub_10AF:				; CODE REF: sub_11EC+1B
		ld	a, (iy+1)	; get device				; $10AF ; $FD,$7E,$01
		rst	08h		; API					; $10B2 ; $CF
		db	82h		; disk write				; $10B3 ; $82
		ret								; $10B4 ; $C9

; =============== S U B R O U T I N E =======================================

; write one sector using the device associated with the cached FAT sector

sub_10B5:				; CODE REF: sub_10BF+3 sub_1120+E
		push	bc							; $10B5 ; $C5
		push	de							; $10B6 ; $D5
		ld	a, (3C25h)	; device				; $10B7 ; $3A,$25,$3C
		rst	08h							; $10BA ; $CF
		db	82h		; disk write				; $10BB ; $82
		pop	de							; $10BC ; $D1
		pop	bc							; $10BD ; $C1
		ret								; $10BE ; $C9

; =============== S U B R O U T I N E =======================================

; write the corresponding sector in the second FAT copy

sub_10BF:				; CODE REF: sub_1120+14
					; sub_1120:loc_1138
		call	sub_118E						; $10BF ; $CD,$8E,$11
		jr	sub_10B5						; $10C2 ; $18,$F1

; =============== S U B R O U T I N E =======================================

; read the corresponding sector from the second FAT copy

sub_10C4:				; CODE REF: sub_10C9+22
		call	sub_118E						; $10C4 ; $CD,$8E,$11
		jr	sub_10A5						; $10C7 ; $18,$DC

; =============== S U B R O U T I N E =======================================

; read requested FAT sector into the $2800 cache

sub_10C9:				; CODE REF: sub_12DD+D
					; sub_12DD+3E
		ld	a, (3C25h)	; device				; $10C9 ; $3A,$25,$3C
		cp	(iy+1)		; same as saved?			; $10CC ; $FD,$BE,$01
		jr	nz, loc_10D7						; $10CF ; $20,$06
		ld	hl, 3C14h						; $10D1 ; $21,$14,$3C
		call	COMP_BCDE						; $10D4 ; $CD,$A6,$06

loc_10D7:				; CODE REF: sub_10C9+6
		ld	hl, 2800h						; $10D7 ; $21,$00,$28
		ccf								; $10DA ; $3F
		ret	z							; $10DB ; $C8
		call	sub_1102						; $10DC ; $CD,$02,$11
		ret	c							; $10DF ; $D8
		push	de							; $10E0 ; $D5
		push	bc							; $10E1 ; $C5
		push	hl							; $10E2 ; $E5
		call	sub_1182						; $10E3 ; $CD,$82,$11
		push	hl							; $10E6 ; $E5
		call	sub_10A5						; $10E7 ; $CD,$A5,$10
		pop	hl							; $10EA ; $E1
		call	c, sub_10C4						; $10EB ; $DC,$C4,$10
		pop	hl							; $10EE ; $E1
		pop	bc							; $10EF ; $C1
		pop	de							; $10F0 ; $D1
		push	af							; $10F1 ; $F5
		ld	a, (iy+1)	; device				; $10F2 ; $FD,$7E,$01
		ld	(3C25h), a						; $10F5 ; $32,$25,$3C
		ld	(3C11h), de						; $10F8 ; $ED,$53,$11,$3C
		ld	(3C13h), bc						; $10FC ; $ED,$43,$13,$3C
		pop	af							; $1100 ; $F1
		ret								; $1101 ; $C9

; =============== S U B R O U T I N E =======================================

; Flush FAT cache only when it is marked changed

sub_1102:				; CODE REF: sub_10C9+13
					; sub_16AD+5 ...
		ld	a, (3C2Bh)						; $1102 ; $3A,$2B,$3C
		or	a							; $1105 ; $B7
		ret	z							; $1106 ; $C8
		push	bc							; $1107 ; $C5
		push	de							; $1108 ; $D5
		push	hl							; $1109 ; $E5
		ld	de, (3C11h)						; $110A ; $ED,$5B,$11,$3C
		ld	bc, (3C13h)						; $110E ; $ED,$4B,$13,$3C
		call	sub_1120						; $1112 ; $CD,$20,$11
		pop	hl							; $1115 ; $E1
		pop	de							; $1116 ; $D1
		pop	bc							; $1117 ; $C1
		ret								; $1118 ; $C9

; =============== S U B R O U T I N E =======================================

; mark cached FAT changed

sub_1119:				; CODE REF: sub_1373+1C
		ld	a, 0FFh 						; $1119 ; $3E,$FF
		ld	(3C2Bh), a						; $111B ; $32,$2B,$3C
		or	a							; $111E ; $B7
		ret								; $111F ; $C9

; =============== S U B R O U T I N E =======================================

; write cached FAT sector to both FAT copies, update FAT32 FSInfo

sub_1120:				; CODE REF: sub_1102+10
		xor	a							; $1120 ; $AF
		ld	(3C2Bh), a						; $1121 ; $32,$2B,$3C
		ld	hl, 2800h						; $1124 ; $21,$00,$28
		push	de							; $1127 ; $D5
		push	bc							; $1128 ; $C5
		push	hl							; $1129 ; $E5
		call	sub_1182						; $112A ; $CD,$82,$11
		push	hl							; $112D ; $E5
		call	sub_10B5						; $112E ; $CD,$B5,$10
		pop	hl							; $1131 ; $E1
		jr	c, loc_1138						; $1132 ; $38,$04
		call	sub_10BF						; $1134 ; $CD,$BF,$10
		or	a							; $1137 ; $B7

loc_1138:				; CODE REF: sub_1120+12
		call	c, sub_10BF						; $1138 ; $DC,$BF,$10
		jr	c, loc_1140						; $113B ; $38,$03
		call	sub_11EC						; $113D ; $CD,$EC,$11

loc_1140:				; CODE REF: sub_1120+1B
		pop	hl							; $1140 ; $E1
		pop	bc							; $1141 ; $C1
		pop	de							; $1142 ; $D1
		ret								; $1143 ; $C9

; =============== S U B R O U T I N E =======================================

; store current cluster in file descriptor IX+$14..$17

WR_BCDE20:				; CODE REF: sub_12BC sub_12C8+6
					; ...
		ld	(ix+14h), e						; $1144 ; $DD,$73,$14
		ld	(ix+15h), d						; $1147 ; $DD,$72,$15
		ld	(ix+16h), c						; $114A ; $DD,$71,$16
		ld	(ix+17h), b						; $114D ; $DD,$70,$17
		ret								; $1150 ; $C9

; =============== S U B R O U T I N E =======================================

; read current cluster into BCDE from file descriptor IX+$14..$17

RD_BCDE20:				; CODE REF: sub_12C8 sub_1442+3
					; ...
		ld	e, (ix+14h)						; $1151 ; $DD,$5E,$14
		ld	d, (ix+15h)						; $1154 ; $DD,$56,$15
		ld	c, (ix+16h)						; $1157 ; $DD,$4E,$16
		ld	b, (ix+17h)						; $115A ; $DD,$46,$17
		ret								; $115D ; $C9

; =============== S U B R O U T I N E =======================================

; store current absolute sector (BCDE) in IX+$18..$1B

WR_BCDE24:				; CODE REF: sub_1266+B sub_12BC+9
					; ...
		ld	(ix+18h), e						; $115E ; $DD,$73,$18
		ld	(ix+19h), d						; $1161 ; $DD,$72,$19
		ld	(ix+1Ah), c						; $1164 ; $DD,$71,$1A
		ld	(ix+1Bh), b						; $1167 ; $DD,$70,$1B
		ret								; $116A ; $C9

; =============== S U B R O U T I N E =======================================

; read current absolute sector into BCDE from IX+$18..$1B

RD_BCDE24:				; CODE REF: sub_1211 sub_1218 ...
		ld	e, (ix+18h)						; $116B ; $DD,$5E,$18
		ld	d, (ix+19h)						; $116E ; $DD,$56,$19
		ld	c, (ix+1Ah)						; $1171 ; $DD,$4E,$1A
		ld	b, (ix+1Bh)						; $1174 ; $DD,$46,$1B
		ret								; $1177 ; $C9

; =============== S U B R O U T I N E =======================================

; load the filesystem root directory cluster into BCDE

sub_1178:				; CODE REF: sub_1074 sub_108A+B
					; ...
		push	hl							; $1178 ; $E5
		push	iy							; $1179 ; $FD,$E5
		pop	hl							; $117B ; $E1
		ld	l, 26h							; $117C ; $2E,$26
		rst	30h		; read BCDE from HL			; $117E ; $F7
		db	1							; $1181 ; $C9
		pop	hl
		ret

; =============== S U B R O U T I N E =======================================

; add BPB reserved sector count to BCDE

sub_1182:				; CODE REF: sub_E87+E5
					; sub_10C9+1A ...
		push	hl							; $1182 ; $E5
		ld	l, (iy+1Dh)						; $1183 ; $FD,$6E,$1D
		ld	h, (iy+1Eh)						; $1186 ; $FD,$66,$1E
		call	PLUS_BCDE						; $1189 ; $CD,$42,$08
		pop	hl							; $118C ; $E1
		ret								; $118D ; $C9

; =============== S U B R O U T I N E =======================================

; add one FAT length to BCDE to address the corresponding sector in FAT copy

sub_118E:				; CODE REF: sub_10BF sub_10C4
		push	hl							; $118E ; $E5
		push	bc							; $118F ; $C5
		push	de							; $1190 ; $D5
		call	RD_BCDE31						; $1191 ; $CD,$9E,$11
		pop	hl							; $1194 ; $E1
		add	hl, de							; $1195 ; $19
		ex	de, hl							; $1196 ; $EB
		pop	hl							; $1197 ; $E1
		adc	hl, bc							; $1198 ; $ED,$4A
		ld	b, h							; $119A ; $44
		ld	c, l							; $119B ; $4D
		pop	hl							; $119C ; $E1
		ret								; $119D ; $C9

; =============== S U B R O U T I N E =======================================

; read FAT size in sectors into BCDE

RD_BCDE31:				; CODE REF: sub_118E+3
		ld	e, (iy+1Fh)						; $119E ; $FD,$5E,$1F
		ld	d, (iy+20h)						; $11A1 ; $FD,$56,$20
		ld	c, (iy+21h)						; $11A4 ; $FD,$4E,$21
		ld	b, (iy+22h)						; $11A7 ; $FD,$46,$22
		ret								; $11AA ; $C9

; =============== S U B R O U T I N E =======================================

; get current directory cluster into BCDE

RD_BCDE46:				; CODE REF: sub_1486+1
					; sub_153A+51
		ld	b, (iy+31h)						; $11AB ; $FD,$46,$31
		ld	c, (iy+30h)						; $11AE ; $FD,$4E,$30
		ld	d, (iy+2Fh)						; $11B1 ; $FD,$56,$2F
		ld	e, (iy+2Eh)						; $11B4 ; $FD,$5E,$2E
		ret								; $11B7 ; $C9

; =============== S U B R O U T I N E =======================================

; read FAT32 next free cluster hint into BCDE

RD_BCDE53:				; CODE REF: sub_11EC+D sub_1373
		ld	e, (iy+35h)						; $11B8 ; $FD,$5E,$35
		ld	d, (iy+36h)						; $11BB ; $FD,$56,$36
		ld	c, (iy+37h)						; $11BE ; $FD,$4E,$37
		ld	b, (iy+38h)						; $11C1 ; $FD,$46,$38
		ret								; $11C4 ; $C9

; =============== S U B R O U T I N E =======================================

; save FAT32 next free cluster hint from BCDE

WR_BCDE53:				; CODE REF: sub_FC5+56 sub_FC5+68
		ld	(iy+35h), e						; $11C5 ; $FD,$73,$35
		ld	(iy+36h), d						; $11C8 ; $FD,$72,$36
		ld	(iy+37h), c						; $11CB ; $FD,$71,$37
		ld	(iy+38h), b						; $11CE ; $FD,$70,$38
		ret								; $11D1 ; $C9

; =============== S U B R O U T I N E =======================================

; get FAT32 free cluster count
RD_BCDE57:				; CODE REF: sub_11EC+8 sub_1337+1
					; ...
		ld	e, (iy+39h)						; $11D2 ; $FD,$5E,$39
		ld	d, (iy+3Ah)						; $11D5 ; $FD,$56,$3A
		ld	c, (iy+3Bh)						; $11D8 ; $FD,$4E,$3B
		ld	b, (iy+3Ch)						; $11DB ; $FD,$46,$3C
		ret								; $11DE ; $C9

; =============== S U B R O U T I N E =======================================

; save FAT32 free cluster count from BCDE.

WR_BCDE57:				; CODE REF: sub_FC5+49 sub_FC5+5F
					; ...
		ld	(iy+39h), e						; $11DF ; $FD,$73,$39
		ld	(iy+3Ah), d						; $11E2 ; $FD,$72,$3A
		ld	(iy+3Bh), c						; $11E5 ; $FD,$71,$3B
		ld	(iy+3Ch), b						; $11E8 ; $FD,$70,$3C
		ret								; $11EB ; $C9

; =============== S U B R O U T I N E =======================================

; write/update sector info

sub_11EC:				; CODE REF: sub_1120+1D
		ld	a, (iy+3Dh)						; $11EC ; $FD,$7E,$3D
		or	a							; $11EF ; $B7
		ret	z							; $11F0 ; $C8
		ld	hl, 3FE8h						; $11F1 ; $21,$E8,$3F
		call	RD_BCDE57						; $11F4 ; $CD,$D2,$11
		rst	30h		; save BCDE				; $11F7 ; $F7
		db	0							; $11F8 ; $00
		call	RD_BCDE53						; $11F9 ; $CD,$B8,$11
		rst	30h		; save BCDE				; $11FC ; $F7
		db	0							; $11FD ; $00
		ld	hl, 3E00h						; $11FE ; $21,$00,$3E
		ld	bc, 0							; $1201 ; $01,$00,$00
		ld	de, 1							; $1204 ; $11,$01,$00
		jp	sub_10AF	; API 82				; $1207 ; $C3,$AF,$10

; =============== S U B R O U T I N E =======================================

sub_120A:				; CODE REF: sub_17CE+6
		ld	de, 0							; $120A ; $11,$00,$00
		ld	bc, 497h						; $120D ; $01,$97,$04
		ret								; $1210 ; $C9

; =============== S U B R O U T I N E =======================================

; read sector selected by the current file/directory descriptor

sub_1211:				; CODE REF: sub_1218+25
					; sub_1486+2B ...
		call	RD_BCDE24						; $1211 ; $CD,$6B,$11
		call	sub_10A5						; $1214 ; $CD,$A5,$10
		ret								; $1217 ; $C9

; =============== S U B R O U T I N E =======================================

; read current file sector into $2A00 using a sector cache

sub_1218:				; CODE REF: sub_196A+19
		call	RD_BCDE24						; $1218 ; $CD,$6B,$11
		ld	a, (3C26h)						; $121B ; $3A,$26,$3C
		cp	(iy+1)							; $121E ; $FD,$BE,$01
		jr	nz, loc_1229						; $1221 ; $20,$06
		ld	hl, 3C2Ah						; $1223 ; $21,$2A,$3C
		call	COMP_BCDE						; $1226 ; $CD,$A6,$06

loc_1229:				; CODE REF: sub_1218+9
		ld	hl, 2A00h						; $1229 ; $21,$00,$2A
		ccf								; $122C ; $3F
		ret	z							; $122D ; $C8
		ld	a, (iy+1)						; $122E ; $FD,$7E,$01
		ld	(3C26h), a						; $1231 ; $32,$26,$3C
		ld	(3C27h), de						; $1234 ; $ED,$53,$27,$3C
		ld	(3C29h), bc						; $1238 ; $ED,$43,$29,$3C
		push	hl							; $123C ; $E5
		call	sub_1211						; $123D ; $CD,$11,$12
		pop	hl							; $1240 ; $E1
		ret								; $1241 ; $C9

; ---------------------------------------------------------------------------

; write sector buffer

loc_1242:				; CODE REF: sub_196A+41
		push	hl							; $1242 ; $E5
		ld	hl, 2A00h						; $1243 ; $21,$00,$2A
		call	unk_3138						; $1246 ; $CD,$38,$31
		pop	hl							; $1249 ; $E1
		ret								; $124A ; $C9

; ---------------------------------------------------------------------------

; read sector while temporarily switching the required DivMMC memory mapping

loc_124B:				; CODE REF: sub_196A+14
		call	RD_BCDE24						; $124B ; $CD,$6B,$11
		ld	a, (iy+1)						; $124E ; $FD,$7E,$01
		exx								; $1251 ; $D9
		push	bc							; $1252 ; $C5
		push	de							; $1253 ; $D5
		ld	c, MEMPAGE	; DIVMMC memory mapping port		; $1254 ; $0E,$E3
		ld	de, (3DF8h)	; mem ctrl registers			; $1256 ; $ED,$5B,$F8,$3D
		out	(c), e		; map					; $125A ; $ED,$59
		exx								; $125C ; $D9
		rst	08h		; API					; $125D ; $CF
		db	81h							; $125E ; $81
		exx								; $125F ; $D9
		out	(c), d		; remap back				; $1260 ; $ED,$51
		pop	de							; $1262 ; $D1
		pop	bc							; $1263 ; $C1
		exx								; $1264 ; $D9
		ret								; $1265 ; $C9

; =============== S U B R O U T I N E =======================================

; set next sector

sub_1266:				; CODE REF: sub_1486+35
					; sub_1790+12 ...
		dec	(ix+13h)						; $1266 ; $DD,$35,$13
		jr	z, loc_1274						; $1269 ; $28,$09
		call	RD_BCDE24						; $126B ; $CD,$6B,$11
		call	INC_BCDE						; $126E ; $CD,$2D,$08
		jp	WR_BCDE24						; $1271 ; $C3,$5E,$11

; ---------------------------------------------------------------------------

loc_1274:				; CODE REF: sub_1266+3
		call	sub_12C8						; $1274 ; $CD,$C8,$12
		ret	c							; $1277 ; $D8
		jp	loc_12BF						; $1278 ; $C3,$BF,$12

; =============== S U B R O U T I N E =======================================

; cluster to sector conversion

sub_127B:				; CODE REF: sub_12BC:loc_12BF
		ld	a, (iy+1Ch)						; $127B ; $FD,$7E,$1C
		cp	1							; $127E ; $FE,$01
		jr	z, loc_1293						; $1280 ; $28,$11
		ld	a, e							; $1282 ; $7B
		or	d							; $1283 ; $B2
		jr	nz, loc_1293						; $1284 ; $20,$0D
		ld	bc, 0							; $1286 ; $01,$00,$00
		ld	d, (iy+24h)						; $1289 ; $FD,$56,$24
		ld	e, (iy+23h)						; $128C ; $FD,$5E,$23
		ld	a, (iy+42h)						; $128F ; $FD,$7E,$42
		ret								; $1292 ; $C9

; ---------------------------------------------------------------------------

loc_1293:				; CODE REF: sub_127B+5 sub_127B+9
		ld	a, (iy+25h)	; multiply factor			; $1293 ; $FD,$7E,$25

loc_1296:				; CODE REF: sub_127B+27
		srl	a		; check shifts				; $1296 ; $CB,$3F
		jr	c, loc_12A4						; $1298 ; $38,$0A
		sla	e		; double BCDE				; $129A ; $CB,$23
		rl	d							; $129C ; $CB,$12
		rl	c							; $129E ; $CB,$11
		rl	b							; $12A0 ; $CB,$10
		jr	loc_1296	; double again				; $12A2 ; $18,$F2

; ---------------------------------------------------------------------------

loc_12A4:				; CODE REF: sub_127B+1D
		ld	a, (iy+2Ah)						; $12A4 ; $FD,$7E,$2A
		add	a, e							; $12A7 ; $83
		ld	e, a							; $12A8 ; $5F
		ld	a, (iy+2Bh)						; $12A9 ; $FD,$7E,$2B
		adc	a, d							; $12AC ; $8A
		ld	d, a							; $12AD ; $57
		ld	a, (iy+2Ch)						; $12AE ; $FD,$7E,$2C
		adc	a, c							; $12B1 ; $89
		ld	c, a							; $12B2 ; $4F
		ld	a, (iy+2Dh)						; $12B3 ; $FD,$7E,$2D
		adc	a, b							; $12B6 ; $88
		ld	b, a							; $12B7 ; $47
		ld	a, (iy+25h)						; $12B8 ; $FD,$7E,$25
		ret								; $12BB ; $C9

; =============== S U B R O U T I N E =======================================

; select current cluster and convert it to its first sector

sub_12BC:				; CODE REF: sub_1486+7
					; sub_153A+5F ...
		call	WR_BCDE20						; $12BC ; $CD,$44,$11

loc_12BF:				; CODE REF: sub_1266+12
		call	sub_127B						; $12BF ; $CD,$7B,$12
		ld	(ix+13h), a						; $12C2 ; $DD,$77,$13
		jp	WR_BCDE24						; $12C5 ; $C3,$5E,$11

; =============== S U B R O U T I N E =======================================

; next cluster in FAT

sub_12C8:				; CODE REF: sub_1266:loc_1274

		call	RD_BCDE20						; $12C8 ; $CD,$51,$11
		call	sub_12DD						; $12CB ; $CD,$DD,$12
		jp	nc, WR_BCDE20						; $12CE ; $D2,$44,$11
		cp	80h							; $12D1 ; $FE,$80
		scf								; $12D3 ; $37
		ret	nz							; $12D4 ; $C0
		bit	2, (ix+1)						; $12D5 ; $DD,$CB,$01,$56
		ret	z							; $12D9 ; $C8
		jp	unk_3000						; $12DA ; $C3,$00,$30

; =============== S U B R O U T I N E =======================================

; look up the FAT entry for cluster BCDE and return the next cluster
; FAT16 entries are 2 bytes, FAT32 entries are 4 bytes

sub_12DD:				; CODE REF: sub_12C8+3 sub_1373+3
		ld	a, (iy+1Ch)						; $12DD ; $FD,$7E,$1C
		cp	1							; $12E0 ; $FE,$01
		jr	z, loc_130A	; FAT32 				; $12E2 ; $28,$26
		push	de							; $12E4 ; $D5
		ld	e, d		; divide BCDE by 256			; $12E5 ; $5A
		ld	d, c							; $12E6 ; $51
		ld	c, b							; $12E7 ; $48
		ld	b, 0							; $12E8 ; $06,$00
		call	sub_10C9						; $12EA ; $CD,$C9,$10
		pop	de							; $12ED ; $D1
		ret	c							; $12EE ; $D8
		xor	a							; $12EF ; $AF
		sla	e							; $12F0 ; $CB,$23
		ld	l, e							; $12F2 ; $6B
		adc	a, h							; $12F3 ; $8C
		ld	h, a							; $12F4 ; $67
		ld	e, (hl) 						; $12F5 ; $5E
		inc	hl							; $12F6 ; $23
		ld	d, (hl) 						; $12F7 ; $56
		dec	hl							; $12F8 ; $2B
		ld	bc, 0							; $12F9 ; $01,$00,$00
		ld	a, d							; $12FC ; $7A

loc_12FD:				; CODE REF: sub_12DD+52
					; sub_12DD+58
		cp	0FFh							; $12FD ; $FE,$FF
		ccf								; $12FF ; $3F
		ret	nz							; $1300 ; $C0
		ld	a, e							; $1301 ; $7B
		and	0F0h							; $1302 ; $E6,$F0
		cp	0F0h							; $1304 ; $FE,$F0
		ccf								; $1306 ; $3F
		ld	a, 80h							; $1307 ; $3E,$80
		ret								; $1309 ; $C9

; ---------------------------------------------------------------------------

; locate and read the 32-bit FAT entry for cluster BCDE

loc_130A:				; CODE REF: sub_12DD+5
		push	de		; save regs				; $130A ; $D5
		ld	a, e		; divide BCDE by 256			; $130B ; $7B
		ld	e, d							; $130C ; $5A
		ld	d, c							; $130D ; $51
		ld	c, b							; $130E ; $48
		ld	b, 0							; $130F ; $06,$00
		sla	a		; multiply by 2 			; $1311 ; $CB,$27
		rl	e							; $1313 ; $CB,$13
		rl	d							; $1315 ; $CB,$12
		rl	c							; $1317 ; $CB,$11
		rl	b							; $1319 ; $CB,$10
		call	sub_10C9						; $131B ; $CD,$C9,$10
		pop	de							; $131E ; $D1
		ret	c							; $131F ; $D8
		xor	a							; $1320 ; $AF
		sla	e							; $1321 ; $CB,$23
		sla	e							; $1323 ; $CB,$23
		ld	l, e							; $1325 ; $6B
		adc	a, h							; $1326 ; $8C
		ld	h, a							; $1327 ; $67
		push	hl							; $1328 ; $E5
		rst	30h							; $1329 ; $F7
		db	1							; $132A ; $01
		pop	hl
		ld	a, b							; $132A ; $01,$E1,$78
		cp	0Fh							; $132D ; $FE,$0F
		jr	nz, loc_12FD						; $132F ; $20,$CC
		ld	a, 0FFh 						; $1331 ; $3E,$FF
		and	c							; $1333 ; $A1
		and	d							; $1334 ; $A2
		jr	loc_12FD						; $1335 ; $18,$C6

; =============== S U B R O U T I N E =======================================

; change number of free clusters after allocation (or deleting)

sub_1337:
		push	de							; $1337 ; $D5
		call	RD_BCDE57						; $1338 ; $CD,$D2,$11
		inc	b							; $133B ; $04
		jr	z, loc_1348						; $133C ; $28,$0A
		dec	b							; $133E ; $05
		call	c, INC_BCDE						; $133F ; $DC,$2D,$08
		call	nc, DEC_BCDE						; $1342 ; $D4,$35,$08
		call	WR_BCDE57						; $1345 ; $CD,$DF,$11

loc_1348:				; CODE REF: sub_1337+5
		pop	de							; $1348 ; $D1
		ret								; $1349 ; $C9

; =============== S U B R O U T I N E =======================================

; check number of free clusters, return error 9 when no free cluster remains

sub_134A:				; CODE REF: ROM:loc_1728
		push	bc							; $134A ; $C5
		push	de							; $134B ; $D5
		call	RD_BCDE57						; $134C ; $CD,$D2,$11
		rst	30h							; $134F ; $F7
		db	0Dh							; $1350 ; $0D
		pop	de							; $1351 ; $D1
		pop	bc							; $1352 ; $C1
		ret	nz							; $1353 ; $C0
		ld	a, 9							; $1354 ; $3E,$09
		scf								; $1356 ; $37
		ret								; $1357 ; $C9

; ---------------------------------------------------------------------------

; direct sector write while temporarily switching memory mapping

loc_1358:				; CODE REF: sub_196A+A
		call	RD_BCDE24						; $1358 ; $CD,$6B,$11
		ld	a, (iy+1)	; SD flag				; $135B ; $FD,$7E,$01
		exx								; $135E ; $D9
		push	bc							; $135F ; $C5
		push	de							; $1360 ; $D5
		ld	c, MEMPAGE	; DIVMMC memory mapping port		; $1361 ; $0E,$E3
		ld	de, (3DF8h)						; $1363 ; $ED,$5B,$F8,$3D
		out	(c), e		; map					; $1367 ; $ED,$59
		exx								; $1369 ; $D9
		rst	08h		; API 82				; $136A ; $CF
		db	82h							; $136B ; $82
		exx								; $136C ; $D9
		out	(c), d		; remap 				; $136D ; $ED,$51
		pop	de							; $136F ; $D1
		pop	bc							; $1370 ; $C1
		exx								; $1371 ; $D9
		ret								; $1372 ; $C9

; =============== S U B R O U T I N E =======================================

; search and allocate a free FAT cluster, update FAT

sub_1373:
		call	RD_BCDE53	; first free cluster			; $1373 ; $CD,$B8,$11
		call	sub_12DD	; next cluster				; $1376 ; $CD,$DD,$12
		call	unk_305E						; $1379 ; $CD,$5E,$30
		ret	c							; $137C ; $D8
		ld	h, d							; $137D ; $62
		ld	l, e							; $137E ; $6B
		ld	a, 0FFh 						; $137F ; $3E,$FF
		call	unk_30DE						; $1381 ; $CD,$DE,$30
		push	de							; $1384 ; $D5
		ld	de, (3C11h)						; $1385 ; $ED,$5B,$11,$3C
		ld	bc, (3C13h)						; $1389 ; $ED,$4B,$13,$3C
		push	bc							; $138D ; $C5
		push	de							; $138E ; $D5
		call	sub_1119						; $138F ; $CD,$19,$11
		pop	de							; $1392 ; $D1
		pop	bc							; $1393 ; $C1
		pop	hl							; $1394 ; $E1
		ret	c							; $1395 ; $D8

; =============== S U B R O U T I N E =======================================

; convert FAT entry/cluster position to sector address

sub_1396:
		rr	h		; divide by 2				; $1396 ; $CB,$1C
		rr	l							; $1398 ; $CB,$1D
		ld	a, (iy+1Ch)						; $139A ; $FD,$7E,$1C
		cp	1							; $139D ; $FE,$01
		jr	nz, loc_13AB	; no division needed			; $139F ; $20,$0A
		srl	b		; divide by 2				; $13A1 ; $CB,$38
		rr	c							; $13A3 ; $CB,$19
		rr	d							; $13A5 ; $CB,$1A
		rr	e							; $13A7 ; $CB,$1B
		rr	l		; rest					; $13A9 ; $CB,$1D

loc_13AB:				; CODE REF: sub_1396+9
		ld	b, c		; multiply by 256			; $13AB ; $41
		ld	c, d							; $13AC ; $4A
		ld	d, e							; $13AD ; $53
		ld	e, l							; $13AE ; $5D
		or	a							; $13AF ; $B7
		ret								; $13B0 ; $C9

; =============== S U B R O U T I N E =======================================

; convert to 8.3, uppercase, invalid FAT filename characters return CF=1, A=7

sub_13B1:				; CODE REF: sub_153A+66
		ld	b, 8		; 8 chars to check			; $13B1 ; $06,$08
		call	DOTS		; "." (or "..") as a first char?	; $13B3 ; $CD,$F8,$13
		call	loc_13C1						; $13B6 ; $CD,$C1,$13
		ld	a, (hl) 	; read byte				; $13B9 ; $7E
		cp	2Eh		; "."					; $13BA ; $FE,$2E
		jr	nz, loc_13BF	; not a "."				; $13BC ; $20,$01
		inc	hl		; skip dot				; $13BE ; $23

loc_13BF:				; CODE REF: sub_13B1+B
		ld	b, 3		; 3 bytes of extension			; $13BF ; $06,$03

loc_13C1:				; CODE REF: sub_13B1+5
					; sub_13B1+34
		ld	a, (hl) 	; read byte				; $13C1 ; $7E
		ld	c, 20h		; space 				; $13C2 ; $0E,$20
		cp	2Eh		; dot?					; $13C4 ; $FE,$2E
		jr	z, FILLNAME	; fill and finish			; $13C6 ; $28,$29
		and	a		; null? 				; $13C8 ; $A7
		jr	z, FILLNAME	; fill and finish			; $13C9 ; $28,$26
		cp	2Fh		; slash?				; $13CB ; $FE,$2F
		jr	z, FILLNAME	; fill and finish			; $13CD ; $28,$22
		call	SPECCHARS	; check for spacial chars		; $13CF ; $CD,$0E,$14
		jr	nc, loc_13D8	; char allowed				; $13D2 ; $30,$04

loc_13D4:				; CODE REF: sub_13B1+3C
		scf			; error flag				; $13D4 ; $37
		ld	a, 7		; "Bad filename"			; $13D5 ; $3E,$07
		ret								; $13D7 ; $C9

; ---------------------------------------------------------------------------

loc_13D8:				; CODE REF: sub_13B1+21
		cp	61h		; ascii under "a"			; $13D8 ; $FE,$61
		jr	c, loc_13E2						; $13DA ; $38,$06
		cp	7Bh		; ascii above "z"			; $13DC ; $FE,$7B
		jr	nc, loc_13E2						; $13DE ; $30,$02
		and	0DFh		; "a" to "z" to uppercase		; $13E0 ; $E6,$DF

loc_13E2:				; CODE REF: sub_13B1+29
					; sub_13B1+2D
		ld	(de), a 	; save char				; $13E2 ; $12
		inc	de		; move pointers 			; $13E3 ; $13
		inc	hl							; $13E4 ; $23
		djnz	loc_13C1	; check next byte			; $13E5 ; $10,$DA
		ld	a, (hl) 	; next byte				; $13E7 ; $7E
		and	a		; null? 				; $13E8 ; $A7
		jr	z, loc_13EF	; so finish				; $13E9 ; $28,$04
		cp	2Fh		; slash?				; $13EB ; $FE,$2F
		jr	nz, loc_13D4	; "Bad filename"			; $13ED ; $20,$E5

loc_13EF:				; CODE REF: sub_13B1+38
		or	a		; flag OK				; $13EF ; $B7
		ret								; $13F0 ; $C9

; =============== S U B R O U T I N E =======================================

; fill name with C char

FILLNAME:				; CODE REF: sub_13B1+15
					; sub_13B1+18 ...
		ld	a, c		; filling char				; $13F1 ; $79

FILLNAME1:				; CODE REF: FILLNAME+3
		ld	(de), a 	; save char				; $13F2 ; $12
		inc	de		; move pointer				; $13F3 ; $13
		djnz	FILLNAME1	; repeat to desired length (8 or 3)	; $13F4 ; $10,$FC
		or	a		; flag OK				; $13F6 ; $B7
		ret								; $13F7 ; $C9

; =============== S U B R O U T I N E =======================================

; special directory names "." and ".." convert to 11-byte name with spaces

DOTS:					; CODE REF: sub_13B1+2
		ld	a, (hl) 	; read byte				; $13F8 ; $7E
		cp	2Eh		; dot?					; $13F9 ; $FE,$2E
		ret	nz		; ignore others 			; $13FB ; $C0
		ld	bc, 0B00h	; 12 bytes (C not needed ?????) 	; $13FC ; $01,$00,$0B
		ldi			; copy first byte			; $13FF ; $ED,$A0
		cp	(hl)		; compare with next byte		; $1401 ; $BE
		jr	nz, DOTS1	; fill spaces				; $1402 ; $20,$03
		ldi			; second dot to copy			; $1404 ; $ED,$A0
		dec	b		; one less char 			; $1406 ; $05

DOTS1:					; CODE REF: DOTS+A
		ld	c, 20h		; space char				; $1407 ; $0E,$20
		call	FILLNAME	; fill					; $1409 ; $CD,$F1,$13
		pop	bc		; discard return address		; $140C ; $C1
		ret			; finish				; $140D ; $C9

; =============== S U B R O U T I N E =======================================

; validate filename

SPECCHARS:				; CODE REF: sub_13B1+1E
		cp	21h		; ascii below " "			; $140E ; $FE,$21
		ret	c		; ignore				; $1410 ; $D8
		push	bc		; save regs				; $1411 ; $C5
		push	hl							; $1412 ; $E5
		ld	hl, SPECCHAR	; list of special chars 		; $1413 ; $21,$21,$14
		ld	bc, 0Ch 	; 13 chars in list			; $1416 ; $01,$0C,$00
		scf			; flag: match				; $1419 ; $37
		cpir			; compare				; $141A ; $ED,$B1
		pop	hl		; restore regs				; $141C ; $E1
		pop	bc							; $141D ; $C1
		ret	z		; finish if match			; $141E ; $C8
		ccf			; flag: OK				; $141F ; $3F
		ret								; $1420 ; $C9

; ---------------------------------------------------------------------------

; non acceptable chars table

SPECCHAR:	db	'?'		; DATA REF: SPECCHARS+5
					; list of special chars
		db	22h							; $1422 ; $22	; '"'
		db	2Fh							; $1423 ; $2F	; '/'
		db	3Ah							; $1424 ; $3A	; ':'
		db	3Bh							; $1425 ; $3B	; ';'
		db	2Ch							; $1426 ; $2C	; ','
		db	3Ch							; $1427 ; $3C	; '<'
		db	3Eh							; $1428 ; $3E	; '>'
		db	5Ch							; $1429 ; $5C	; '\\'
		db	7Ch							; $142A ; $7C	; '|'
		db	2Eh							; $142B ; $2E	; '.'
		db	2Ah							; $142C ; $2A	; '*'

; =============== S U B R O U T I N E =======================================

; compare filename, "*" in the mask stops comparison

COMPFNAME:				; CODE REF: sub_1486+88
		push	de		; save regs				; $142D ; $D5
		push	hl							; $142E ; $E5
		push	bc							; $142F ; $C5
		ld	b, 0Bh		; 11 bytes of filename			; $1430 ; $06,$0B

COMPFNAME1:				; CODE REF: COMPFNAME+F
		ld	a, (de) 	; read char				; $1432 ; $1A
		cp	2Ah		; wild char?				; $1433 ; $FE,$2A
		jr	z, COMPFNAME2	; do not test more			; $1435 ; $28,$07
		cp	(hl)		; match?				; $1437 ; $BE
		jr	nz, COMPFNAME2	; not match, finish			; $1438 ; $20,$04
		inc	de		; next char				; $143A ; $13
		inc	hl							; $143B ; $23
		djnz	COMPFNAME1	; test all 11 bytes			; $143C ; $10,$F4

COMPFNAME2:				; CODE REF: COMPFNAME+8
					; COMPFNAME+B
		pop	bc		; restore regs				; $143E ; $C1
		pop	hl							; $143F ; $E1
		pop	de							; $1440 ; $D1
		ret								; $1441 ; $C9

; =============== S U B R O U T I N E =======================================

;

sub_1442:				; CODE REF: sub_1486+10
		ld	b, a							; $1442 ; $47
		push	bc							; $1443 ; $C5
		push	hl							; $1444 ; $E5
		call	RD_BCDE20						; $1445 ; $CD,$51,$11
		ld	hl, 3C22h						; $1448 ; $21,$22,$3C
		call	COMP_BCDE						; $144B ; $CD,$A6,$06
		pop	hl							; $144E ; $E1
		pop	bc							; $144F ; $C1
		ld	a, b							; $1450 ; $78
		jr	z, loc_1455						; $1451 ; $28,$02
		or	a		; ok					; $1453 ; $B7
		ret								; $1454 ; $C9

; ---------------------------------------------------------------------------

loc_1455:				; CODE REF: sub_1442+F
		ld	a, 13h		; "Bad path"				; $1455 ; $3E,$13
		ret								; $1457 ; $C9

; =============== S U B R O U T I N E =======================================

; check current directory position against the partition root directory cluster

sub_1458:				; CODE REF: sub_1486:loc_1491
		ld	b, a							; $1458 ; $47
		push	bc							; $1459 ; $C5
		push	hl							; $145A ; $E5
		call	RD_BCDE20						; $145B ; $CD,$51,$11
		push	iy							; $145E ; $FD,$E5
		pop	hl							; $1460 ; $E1
		ld	l, 29h							; $1461 ; $2E,$29
		call	COMP_BCDE						; $1463 ; $CD,$A6,$06
		jr	nz, loc_1473						; $1466 ; $20,$0B
		pop	hl							; $1468 ; $E1
		push	hl							; $1469 ; $E5
		ld	a, (hl) 						; $146A ; $7E
		cp	2Eh							; $146B ; $FE,$2E
		jr	nz, loc_1473						; $146D ; $20,$04
		inc	l							; $146F ; $2C
		ld	a, (hl) 						; $1470 ; $7E
		cp	20h							; $1471 ; $FE,$20

loc_1473:				; CODE REF: sub_1458+E
					; sub_1458+15
		pop	hl							; $1473 ; $E1
		pop	bc							; $1474 ; $C1
		ld	a, b							; $1475 ; $78
		ret								; $1476 ; $C9

; ---------------------------------------------------------------------------

; build direcory descriptor

loc_1477:				; CODE REF: sub_1486+E
		ld	de, 2F00h						; $1477 ; $11,$00,$2F
		push	de							; $147A ; $D5
		exx								; $147B ; $D9
		call	sub_1178						; $147C ; $CD,$78,$11
		exx								; $147F ; $D9
		call	unk_337F						; $1480 ; $CD,$7F,$33
		pop	hl							; $1483 ; $E1
		or	a							; $1484 ; $B7
		ret								; $1485 ; $C9

; =============== S U B R O U T I N E =======================================

; search a directory for an 8.3 entry matching the mask at $3C04

sub_1486:				; CODE REF: sub_1030+5

		push	af							; $1486 ; $F5
		call	RD_BCDE46						; $1487 ; $CD,$AB,$11
		call	WR_BCDE7						; $148A ; $CD,$12,$1A
		call	sub_12BC						; $148D ; $CD,$BC,$12
		pop	af							; $1490 ; $F1

loc_1491:				; CODE REF: sub_153A+6E
		call	sub_1458						; $1491 ; $CD,$58,$14
		jr	z, loc_1477						; $1494 ; $28,$E1
		call	sub_1442						; $1496 ; $CD,$42,$14
		ret	c							; $1499 ; $D8
		res	2, (ix+1)						; $149A ; $DD,$CB,$01,$96
		ld	(iy+33h), a						; $149E ; $FD,$77,$33
		res	1, (iy+34h)						; $14A1 ; $FD,$CB,$34,$8E
		ld	(3C04h), hl						; $14A5 ; $22,$04,$3C

; load the next 512-byte directory sector into $2600

loc_14A8:				; CODE REF: sub_1486+38
		ld	a, 11h							; $14A8 ; $3E,$11
		ld	(ix+6), a						; $14AA ; $DD,$77,$06
		ld	hl, 2600h						; $14AD ; $21,$00,$26
		push	hl							; $14B0 ; $E5
		call	sub_1211						; $14B1 ; $CD,$11,$12
		pop	hl							; $14B4 ; $E1
		ret	c							; $14B5 ; $D8

loc_14B6:				; CODE REF: sub_1486+51
		dec	(ix+6)							; $14B6 ; $DD,$35,$06
		jr	nz, loc_14C0						; $14B9 ; $20,$05
		call	sub_1266						; $14BB ; $CD,$66,$12
		jr	loc_14A8						; $14BE ; $18,$E8

; ---------------------------------------------------------------------------

; one 32-byte directory entry

loc_14C0:				; CODE REF: sub_1486+33
		ld	a, (hl) 						; $14C0 ; $7E
		and	a		; end reached?				; $14C1 ; $A7
		jr	z, loc_151B						; $14C2 ; $28,$57
		cp	0E5h		; deleted?				; $14C4 ; $FE,$E5
		jr	z, loc_14D9						; $14C6 ; $28,$11
		ld	c, l							; $14C8 ; $4D
		ld	a, l							; $14C9 ; $7D
		add	a, 0Bh							; $14CA ; $C6,$0B
		ld	l, a							; $14CC ; $6F
		ld	a, (hl) 						; $14CD ; $7E
		ld	l, c							; $14CE ; $69
		cp	0Fh							; $14CF ; $FE,$0F
		jr	nz, loc_1500						; $14D1 ; $20,$2D

loc_14D3:				; CODE REF: sub_1486+56
					; sub_1486+82 ...
		ld	bc, 20h 						; $14D3 ; $01,$20,$00
		add	hl, bc							; $14D6 ; $09
		jr	loc_14B6						; $14D7 ; $18,$DD

; ---------------------------------------------------------------------------

loc_14D9:				; CODE REF: sub_1486+40
		call	sub_14DE						; $14D9 ; $CD,$DE,$14
		jr	loc_14D3						; $14DC ; $18,$F5

; =============== S U B R O U T I N E =======================================

; directory search

sub_14DE:				; CODE REF: sub_1486:loc_14D9
					; sub_1486:loc_151B
		bit	1, (iy+34h)						; $14DE ; $FD,$CB,$34,$4E
		ret	nz							; $14E2 ; $C0
		set	1, (iy+34h)						; $14E3 ; $FD,$CB,$34,$CE
		ld	a, (ix+6)
		ld	(ix+1Eh), a
		ld	a, (ix+13h)						; $14E6 ; $DD,$7E,$06
		ld	(ix+1Fh), a						; $14E6 ; $DD,$7E,$06
		call	RD_BCDE24						; $14F3 ; $CD,$6B,$11
		call	sub_19F8						; $14F6 ; $CD,$F8,$19
		call	RD_BCDE20						; $14F9 ; $CD,$51,$11
		call	WR_BCDE15						; $14FC ; $CD,$DE,$19
		ret								; $14FF ; $C9

; ---------------------------------------------------------------------------

loc_1500:				; CODE REF: sub_1486+4B
		ld	e, a							; $1500 ; $5F
		ld	a, (iy+33h)						; $1501 ; $FD,$7E,$33
		and	a							; $1504 ; $A7
		jr	z, loc_150A						; $1505 ; $28,$03
		and	e							; $1507 ; $A3
		jr	z, loc_14D3						; $1508 ; $28,$C9

; compare the short 8.3 name against the requested name

loc_150A:				; CODE REF: sub_1486+7F
		ld	de, (3C04h)						; $150A ; $ED,$5B,$04,$3C
		call	COMPFNAME	; compare filename			; $150E ; $CD,$2D,$14
		jr	nz, loc_14D3	; not the same				; $1511 ; $20,$C0
		ld	(ix+1Ch), l						; $1513 ; $DD,$75,$1C
		ld	(ix+1Dh), h						; $1516 ; $DD,$74,$1D
		or	a							; $1519 ; $B7
		ret								; $151A ; $C9

; ---------------------------------------------------------------------------

; end of directory

loc_151B:				; CODE REF: sub_1486+3C
		call	sub_14DE						; $151B ; $CD,$DE,$14
		ld	a, (ix+1Eh)						; $151E ; $DD,$7E,$1E
		ld	(ix+6), a						; $1521 ; $DD,$77,$06
		ld	a, (ix+1Fh)						; $1524 ; $DD,$7E,$1F
		ld	(ix+13h), a						; $1527 ; $DD,$77,$13
		call	sub_1A05						; $152A ; $CD,$05,$1A
		call	WR_BCDE24						; $152D ; $CD,$5E,$11
		call	RD_BCDE15						; $1530 ; $CD,$EB,$19
		call	WR_BCDE20						; $1533 ; $CD,$44,$11
		ld	a, 5		; "No such file/folder" 		; $1536 ; $3E,$05
		scf			; error flag				; $1538 ; $37
		ret								; $1539 ; $C9

; =============== S U B R O U T I N E =======================================

; search path

sub_153A:				; CODE REF: ROM:16FE

		ld	bc, 0FFFFh						; $153A ; $01,$FF,$FF
		ld	(3C1Fh), bc						; $153D ; $ED,$43,$1F,$3C
		ld	(3C20h), bc						; $1541 ; $ED,$43,$20,$3C
		ld	de, 2C00h						; $1545 ; $11,$00,$2C
		push	de							; $1548 ; $D5
		rst	30h							; $1549 ; $F7
		db	5							; $154A ; $05
		pop	hl							; $154B ; $E1
		ld	(iy+34h), a						; $154C ; $FD,$77,$34
		rra								; $154F ; $1F
		jr	nc, loc_156B						; $1550 ; $30,$19
		push	hl							; $1552 ; $E5
		push	iy							; $1553 ; $FD,$E5
		pop	hl							; $1555 ; $E1
		ld	l, 80h							; $1556 ; $2E,$80
		ld	de, 2C80h						; $1558 ; $11,$80,$2C
		push	de							; $155B ; $D5
		ld	a, (iy+7Fh)						; $155C ; $FD,$7E,$7F
		push	af							; $155F ; $F5
		sub	80h							; $1560 ; $D6,$80
		ld	b, 0							; $1562 ; $06,$00
		ld	c, a							; $1564 ; $4F
		ldir								; $1565 ; $ED,$B0
		pop	af							; $1567 ; $F1
		pop	de							; $1568 ; $D1
		ld	e, a							; $1569 ; $5F
		pop	hl							; $156A ; $E1

; pathname parsing

loc_156B:				; CODE REF: sub_153A+16
		xor	a							; $156B ; $AF
		ld	(ix+1Dh), a						; $156C ; $DD,$77,$1D
		ld	a, (hl) 						; $156F ; $7E
		and	a							; $1570 ; $A7
		jp	z, loc_161F						; $1571 ; $CA,$1F,$16
		cp	2Fh							; $1574 ; $FE,$2F
		jr	nz, loc_1584						; $1576 ; $20,$0C
		bit	0, (iy+34h)						; $1578 ; $FD,$CB,$34,$46
		jr	z, loc_1583						; $157C ; $28,$05
		cp	a							; $157E ; $BF
		ld	e, 80h							; $157F ; $1E,$80
		ld	(de), a 						; $1581 ; $12
		inc	de							; $1582 ; $13

loc_1583:				; CODE REF: sub_153A+42
		inc	hl							; $1583 ; $23

loc_1584:				; CODE REF: sub_153A+3C
		ld	(3DEAh), de						; $1584 ; $ED,$53,$EA,$3D
		call	z, sub_1178						; $1588 ; $CC,$78,$11
		call	nz, RD_BCDE46						; $158B ; $C4,$AB,$11

; convert path component to 8.3 and search it in the current directory
loc_158E:				; CODE REF: sub_153A+E2
		ld	(3DECh), hl						; $158E ; $22,$EC,$3D
		ld	a, (hl) 						; $1591 ; $7E
		and	a							; $1592 ; $A7
		jp	z, loc_1623						; $1593 ; $CA,$23,$16
		call	WR_BCDE7						; $1596 ; $CD,$12,$1A
		call	sub_12BC						; $1599 ; $CD,$BC,$12
		ld	de, 3C06h						; $159C ; $11,$06,$3C
		push	de							; $159F ; $D5
		call	sub_13B1						; $15A0 ; $CD,$B1,$13
		pop	de							; $15A3 ; $D1
		ret	c							; $15A4 ; $D8
		push	hl							; $15A5 ; $E5
		ex	de, hl							; $15A6 ; $EB
		xor	a							; $15A7 ; $AF
		call	loc_1491						; $15A8 ; $CD,$91,$14
		pop	de							; $15AB ; $D1
		jp	c, loc_1644						; $15AC ; $DA,$44,$16
		ld	c, l							; $15AF ; $4D
		ld	a, l							; $15B0 ; $7D
		add	a, 0Bh							; $15B1 ; $C6,$0B
		ld	l, a							; $15B3 ; $6F
		bit	4, (hl) 						; $15B4 ; $CB,$66
		ld	l, c							; $15B6 ; $69
		ex	de, hl							; $15B7 ; $EB
		jr	nz, loc_15CB						; $15B8 ; $20,$11
		ld	a, (hl) 						; $15BA ; $7E
		and	a							; $15BB ; $A7
		jr	z, loc_15C2						; $15BC ; $28,$04
		ld	a, 13h		; "Bad path"				; $15BE ; $3E,$13
		scf			; error flag				; $15C0 ; $37
		ret								; $15C1 ; $C9

; ---------------------------------------------------------------------------

loc_15C2:				; CODE REF: sub_153A+82
		ld	a, (iy+34h)						; $15C2 ; $FD,$7E,$34
		rla								; $15C5 ; $17
		ld	a, 11h							; $15C6 ; $3E,$11
		ret	c							; $15C8 ; $D8
		jr	loc_162B						; $15C9 ; $18,$60

; ---------------------------------------------------------------------------

; direcory found

loc_15CB:				; CODE REF: sub_153A+7E
		bit	0, (iy+34h)						; $15CB ; $FD,$CB,$34,$46
		jr	z, loc_1612						; $15CF ; $28,$41
		push	hl							; $15D1 ; $E5
		ld	hl, (3DECh)						; $15D2 ; $2A,$EC,$3D
		ld	de, (3DEAh)						; $15D5 ; $ED,$5B,$EA,$3D
		ld	a, (hl) 						; $15D9 ; $7E
		cp	2Eh							; $15DA ; $FE,$2E
		jr	z, loc_15EB						; $15DC ; $28,$0D

loc_15DE:				; CODE REF: sub_153A+AF
		ld	a, (hl) 						; $15DE ; $7E
		inc	hl							; $15DF ; $23
		and	a							; $15E0 ; $A7
		jr	z, loc_15FE						; $15E1 ; $28,$1B
		cp	2Fh							; $15E3 ; $FE,$2F
		jr	z, loc_15FE						; $15E5 ; $28,$17
		ld	(de), a 						; $15E7 ; $12
		inc	de							; $15E8 ; $13
		jr	loc_15DE						; $15E9 ; $18,$F3

; ---------------------------------------------------------------------------

; ".." means previous directory

loc_15EB:				; CODE REF: sub_153A+A2
		inc	hl							; $15EB ; $23
		ld	a, (hl) 						; $15EC ; $7E
		cp	2Eh							; $15ED ; $FE,$2E
		jr	nz, loc_1602	; "."					; $15EF ; $20,$11
		dec	de							; $15F1 ; $1B
		dec	de							; $15F2 ; $1B

loc_15F3:				; CODE REF: sub_153A+BF
		ld	a, (de) 						; $15F3 ; $1A
		cp	2Fh		; "."					; $15F4 ; $FE,$2F
		jr	z, loc_15FB						; $15F6 ; $28,$03
		dec	de							; $15F8 ; $1B
		jr	loc_15F3						; $15F9 ; $18,$F8

; ---------------------------------------------------------------------------

loc_15FB:				; CODE REF: sub_153A+BC
		inc	de							; $15FB ; $13
		jr	loc_1602						; $15FC ; $18,$04

; ---------------------------------------------------------------------------

loc_15FE:				; CODE REF: sub_153A+A7
					; sub_153A+AB
		ld	a, 2Fh							; $15FE ; $3E,$2F
		ld	(de), a 						; $1600 ; $12
		inc	de							; $1601 ; $13

loc_1602:				; CODE REF: sub_153A+B5
					; sub_153A+C2
		ld	(3DEAh), de						; $1602 ; $ED,$53,$EA,$3D
		pop	hl							; $1606 ; $E1
		ld	a, e							; $1607 ; $7B
		cp	81h							; $1608 ; $FE,$81
		ld	a, 15h							; $160A ; $3E,$15
		ret	c							; $160C ; $D8
		call	z, sub_1178						; $160D ; $CC,$78,$11
		jr	z, loc_1615						; $1610 ; $28,$03

; next path

loc_1612:				; CODE REF: sub_153A+95
		call	sub_1654						; $1612 ; $CD,$54,$16

loc_1615:				; CODE REF: sub_153A+D6
		ld	a, (hl) 						; $1615 ; $7E
		and	a							; $1616 ; $A7
		jr	z, loc_1623						; $1617 ; $28,$0A
		cp	2Fh							; $1619 ; $FE,$2F
		inc	hl							; $161B ; $23
		jp	z, loc_158E						; $161C ; $CA,$8E,$15

loc_161F:				; CODE REF: sub_153A+37
		scf								; $161F ; $37
		ld	a, 13h							; $1620 ; $3E,$13
		ret								; $1622 ; $C9

; ---------------------------------------------------------------------------

loc_1623:				; CODE REF: sub_153A+59
					; sub_153A+DD
		ld	a, (iy+34h)						; $1623 ; $FD,$7E,$34
		rla								; $1626 ; $17
		ccf			; neg CF				; $1627 ; $3F
		ld	a, 10h							; $1628 ; $3E,$10
		ret	c		; never happen				; $162A ; $D8

loc_162B:				; CODE REF: sub_153A+8F
		call	sub_1630						; $162B ; $CD,$30,$16
		or	a							; $162E ; $B7
		ret								; $162F ; $C9

; =============== S U B R O U T I N E =======================================

; restore path if modified

sub_1630:				; CODE REF: sub_153A:loc_162B
					; sub_153A:loc_164D
		bit	0, (iy+34h)						; $1630 ; $FD,$CB,$34,$46
		ret	z							; $1634 ; $C8
		ld	hl, (3DECh)						; $1635 ; $2A,$EC,$3D
		ld	de, (3DEAh)						; $1638 ; $ED,$5B,$EA,$3D

loc_163C:				; CODE REF: sub_1630+12
		ld	a, (hl) 						; $163C ; $7E
		ld	(de), a 						; $163D ; $12
		inc	hl							; $163E ; $23
		inc	de							; $163F ; $13
		or	a							; $1640 ; $B7
		ret	z							; $1641 ; $C8
		jr	loc_163C						; $1642 ; $18,$F8

; ---------------------------------------------------------------------------

; file/dir not found

loc_1644:				; CODE REF: sub_153A+72
		ex	de, hl							; $1644 ; $EB
		ld	a, (hl) 						; $1645 ; $7E
		and	a							; $1646 ; $A7
		jr	z, loc_164D						; $1647 ; $28,$04
		scf								; $1649 ; $37
		ld	a, 13h							; $164A ; $3E,$13
		ret								; $164C ; $C9

; ---------------------------------------------------------------------------

loc_164D:				; CODE REF: sub_153A+10D
		call	sub_1630						; $164D ; $CD,$30,$16
		scf			; error flag				; $1650 ; $37
		ld	a, 5		; "No such file/folder" 		; $1651 ; $3E,$05
		ret								; $1653 ; $C9

; =============== S U B R O U T I N E =======================================

; read file first cluster number

sub_1654:				; CODE REF: sub_153A:loc_1612
					; ROM:loc_183A
		push	hl							; $1654 ; $E5
		ld	a, (ix+1Dh)						; $1655 ; $DD,$7E,$1D
		and	a							; $1658 ; $A7
		jr	nz, loc_1660						; $1659 ; $20,$05
		call	sub_1178						; $165B ; $CD,$78,$11
		jr	loc_166A						; $165E ; $18,$0A

; ---------------------------------------------------------------------------

loc_1660:				; CODE REF: sub_1654+5
		ld	h, a							; $1660 ; $67
		ld	a, (ix+1Ch)						; $1661 ; $DD,$7E,$1C
		add	a, 14h							; $1664 ; $C6,$14
		ld	l, a							; $1666 ; $6F
		call	sub_1675						; $1667 ; $CD,$75,$16

loc_166A:				; CODE REF: sub_1654+A
		pop	hl							; $166A ; $E1

loc_166B:				; CODE REF: sub_1675+A
		ld	a, (iy+1Ch)						; $166B ; $FD,$7E,$1C
		cp	1							; $166E ; $FE,$01
		ret	z							; $1670 ; $C8
		ld	bc, 0							; $1671 ; $01,$00,$00
		ret								; $1674 ; $C9

; =============== S U B R O U T I N E =======================================

; decode directory cluster number

sub_1675:				; CODE REF: sub_1654+13
		call	sub_1681						; $1675 ; $CD,$81,$16
		ld	a, b		; is BCDE zero? 			; $1678 ; $78
		or	c							; $1679 ; $B1
		or	d							; $167A ; $B2
		or	e							; $167B ; $B3
		call	z, sub_1178						; $167C ; $CC,$78,$11
		jr	loc_166B						; $167F ; $18,$EA

; =============== S U B R O U T I N E =======================================

; get FAT directory cluster (+20/+21 and +26/+27 into BCDE)

sub_1681:				; CODE REF: sub_1675
		ld	c, (hl) 						; $1681 ; $4E
		inc	l							; $1682 ; $2C
		ld	b, (hl) 						; $1683 ; $46
		ld	a, l							; $1684 ; $7D
		add	a, 5							; $1685 ; $C6,$05
		ld	l, a							; $1687 ; $6F
		ld	e, (hl) 						; $1688 ; $5E
		inc	l							; $1689 ; $2C
		ld	d, (hl) 						; $168A ; $56
		inc	l							; $168B ; $2C
		ret								; $168C ; $C9

; ---------------------------------------------------------------------------

; get path

		ex	de, hl							; $168D ; $EB
		push	iy							; $168E ; $FD,$E5
		pop	hl							; $1690 ; $E1
		ld	l, 80h							; $1691 ; $2E,$80
		rst	30h							; $1693 ; $F7
		db	04h							; $1694 ; $04
		or	a							; $1695 ; $B7
		ret								; $1696 ; $C9

; =============== S U B R O U T I N E =======================================

; block transfer add-on

sub_1697:				; CODE REF: ROM:189C
		push	hl							; $1697 ; $E5
		set	5, (ix+1)						; $1698 ; $DD,$CB,$01,$EE
		call	sub_1913						; $169B ; $CD,$13,$19
		res	5, (ix+1)						; $169F ; $DD,$CB,$01,$AE
		pop	hl							; $16A3 ; $E1
		ret								; $16A4 ; $C9

; ---------------------------------------------------------------------------

; close file, mark descriptor as free
CLOSE:		call	sub_16AD						; $16A5 ; $CD,$AD,$16
		ld	(ix+0), 0						; $16A8 ; $DD,$36,$00,$00
		ret								; $16AC ; $C9

; =============== S U B R O U T I N E =======================================

; flush modified file descriptor to FAT

sub_16AD:				; CODE REF: ROM:16A5 ROM:1779
		or	a							; $16AD ; $B7
		bit	3, (ix+1)						; $16AE ; $DD,$CB,$01,$5E
		jp	z, sub_1102						; $16B2 ; $CA,$02,$11
		call	loc_16E1						; $16B5 ; $CD,$E1,$16
		ret	c							; $16B8 ; $D8
		ld	de, 14h 						; $16B9 ; $11,$14,$00
		add	hl, de							; $16BC ; $19
		call	sub_1A1F						; $16BD ; $CD,$1F,$1A
		ld	(hl), c 						; $16C0 ; $71
		inc	hl							; $16C1 ; $23
		ld	(hl), b 						; $16C2 ; $70
		inc	hl							; $16C3 ; $23
		inc	hl							; $16C4 ; $23
		inc	hl							; $16C5 ; $23
		inc	hl							; $16C6 ; $23
		inc	hl							; $16C7 ; $23
		ld	(hl), e 						; $16C8 ; $73
		inc	hl							; $16C9 ; $23
		ld	(hl), d 						; $16CA ; $72
		inc	hl							; $16CB ; $23
		call	sub_1A05						; $16CC ; $CD,$05,$1A
		rst	30h							; $16CF ; $F7
		db	00h							; $16D0 ; $00
		call	sub_180C						; $16D1 ; $CD,$0C,$18
		push	af							; $16D4 ; $F5
		ld	hl, 3C1Bh						; $16D5 ; $21,$1B,$3C
		rst	30h							; $16D8 ; $F7
		db	01h
		call	WR_BCDE24
		pop	af
		jp	sub_1102

; locate directory entry

loc_16E1:

		call	RD_BCDE24						; $16E0 ; $11,$CD,$6B
		ld	hl, 3C1Bh						; $16E6 ; $21,$1B,$3C
		rst	30h							; $16E7 ; $F7
		db	0							; $16E8 ; $00
		call	sub_1A39						; $16E9 ; $CD,$39,$1A
		call	WR_BCDE24						; $16EC ; $CD,$5E,$11
		call	sub_1819						; $16EF ; $CD,$19,$18
		ex	de, hl							; $16F2 ; $EB
		ret								; $16F3 ; $C9

; ---------------------------------------------------------------------------

; open file

OPEN:

		ld	a, b							; $16F4 ; $78
		ld	(3C01h), a						; $16F5 ; $32,$01,$3C
		ld	(3C23h), de						; $16F8 ; $ED,$53,$23,$3C
		ld	a, 1							; $16FC ; $3E,$01
		call	sub_153A						; $16FE ; $CD,$3A,$15
		jr	nc, loc_1713						; $1701 ; $30,$10
		cp	5							; $1703 ; $FE,$05
		scf								; $1705 ; $37
		ret	nz							; $1706 ; $C0
		ld	a, (3C01h)						; $1707 ; $3A,$01,$3C
		and	0Ch							; $170A ; $E6,$0C
		scf			; error flag				; $170C ; $37
		ld	a, 5		; "Nosuch file/folder"			; $170D ; $3E,$05
		ret	z							; $170F ; $C8
		jp	loc_1728						; $1710 ; $C3,$28,$17

; ---------------------------------------------------------------------------

loc_1713:				; CODE REF: ROM:1701
		ld	a, (3C01h)						; $1713 ; $3A,$01,$3C
		and	0Ch							; $1716 ; $E6,$0C
		cp	4							; $1718 ; $FE,$04
		jr	nz, link_506						; $171A ; $20,$04
		scf			; error flag				; $171C ; $37
		ld	a, 12h		; "File exists" 			; $171D ; $3E,$12
		ret								; $171F ; $C9

; ---------------------------------------------------------------------------

link_506:	cp	0Ch							; $1720 ; $FE,$0C
		jp	z, loc_183A						; $1722 ; $CA,$3A,$18
		jp	loc_186F						; $1725 ; $C3,$6F,$18

; ---------------------------------------------------------------------------

; new file path, verify free space
loc_1728:				; CODE REF: ROM:1710
		call	sub_134A						; $1728 ; $CD,$4A,$13
		ret	c							; $172B ; $D8
		call	sub_1819						; $172C ; $CD,$19,$18
		ret	c							; $172F ; $D8
		ld	a, (de) 						; $1730 ; $1A
		push	af							; $1731 ; $F5
		call	sub_17C2						; $1732 ; $CD,$C2,$17
		pop	de							; $1735 ; $D1
		ret	c							; $1736 ; $D8
		ld	a, d							; $1737 ; $7A
		cp	0E5h							; $1738 ; $FE,$E5
		jr	z, loc_1740						; $173A ; $28,$04
		call	sub_1790						; $173C ; $CD,$90,$17
		ret	c							; $173F ; $D8

loc_1740:				; CODE REF: ROM:173A ROM:186C
		ld	hl, 3C1Bh						; $1740 ; $21,$1B,$3C
		rst	30h							; $1743 ; $F7
		db	1							; $1744 ; $01
		call	WR_BCDE2						; $1747 ; $1A
		call	WR_ZERO20						; $1748 ; $CD,$00,$18
		call	WR_BCDE15						; $174B ; $CD,$DE,$19
		ld	a, (3C01h)						; $174E ; $3A,$01,$3C
		push	af							; $1751 ; $F5
		and	3							; $1752 ; $E6,$03
		or	2							; $1754 ; $F6,$02
		ld	(ix+1), a						; $1756 ; $DD,$77,$01
		pop	af							; $1759 ; $F1
		or	a							; $175A ; $B7
		bit	6, a							; $175B ; $CB,$77
		jr	z, loc_177D						; $175D ; $28,$1E
		call	unk_34DF						; $175F ; $CD,$DF,$34
		call	unk_318E						; $1762 ; $CD,$8E,$31
		ret	c							; $1765 ; $D8
		ld	hl, 2D00h						; $1766 ; $21,$00,$2D
		call	unk_3138						; $1769 ; $CD,$38,$31
		ret	c							; $176C ; $D8
		set	3, (ix+1)						; $176D ; $DD,$CB,$01,$DE
		ld	a, 80h							; $1770 ; $3E,$80
		ld	(ix+0Bh), a						; $1773 ; $DD,$77,$0B
		ld	(ix+0Fh), a						; $1776 ; $DD,$77,$0F
		call	sub_16AD						; $1779 ; $CD,$AD,$16
		ret	c							; $177C ; $D8

loc_177D:				; CODE REF: ROM:175D ROM:18B9
		call	sub_1789						; $177D ; $CD,$89,$17
		ld	hl, 2C80h						; $1780 ; $21,$80,$2C
		ld	a, (3DF9h)						; $1783 ; $3A,$F9,$3D
		ld	b, a							; $1786 ; $47
		or	a							; $1787 ; $B7
		ret								; $1788 ; $C9

; =============== S U B R O U T I N E =======================================

; copy device/partition identifier from the partition descriptor into the file descriptor

sub_1789:				; CODE REF: ROM:loc_177D ROM:185C
		ld	a, (iy+0)						; $1789 ; $FD,$7E,$00
		ld	(ix+0), a						; $178C ; $DD,$77,$00
		ret								; $178F ; $C9

; =============== S U B R O U T I N E =======================================

; prepare free directory entry

sub_1790:				; CODE REF: ROM:173C
		ld	a, h							; $1790 ; $7C
		and	1							; $1791 ; $E6,$01
		add	a, l							; $1793 ; $85
		ld	bc, 1Fh 						; $1794 ; $01,$1F,$00
		jr	nz, loc_17B8						; $1797 ; $20,$1F
		call	RD_BCDE24						; $1799 ; $CD,$6B,$11
		push	bc							; $179C ; $C5
		push	de							; $179D ; $D5
		set	2, (ix+1)						; $179E ; $DD,$CB,$01,$D6
		call	sub_1266						; $17A1 ; $CD,$66,$12
		res	2, (ix+1)						; $17A5 ; $DD,$CB,$01,$96
		ld	a, (ix+13h)						; $17A9 ; $DD,$7E,$13
		cp	(iy+25h)						; $17AC ; $FD,$BE,$25
		call	z, unk_36B3						; $17AF ; $CC,$B3,$36
		pop	de							; $17B2 ; $D1
		pop	bc							; $17B3 ; $C1
		or	a							; $17B4 ; $B7
		jp	WR_BCDE24						; $17B5 ; $C3,$5E,$11

; ---------------------------------------------------------------------------

loc_17B8:				; CODE REF: sub_1790+7
		ld	d, h							; $17B8 ; $54
		ld	e, l							; $17B9 ; $5D
		inc	de							; $17BA ; $13
		ld	(hl), 0 						; $17BB ; $36,$00
		ldir								; $17BD ; $ED,$B0
		jp	sub_180C						; $17BF ; $C3,$0C,$18

; =============== S U B R O U T I N E =======================================

; copy 8.3 filename from $3C06 to FAT directory entry

sub_17C2:				; CODE REF: ROM:1732
		ld	hl, 3C06h						; $17C2 ; $21,$06,$3C
		ld	bc, 0Bh 						; $17C5 ; $01,$0B,$00
		ldir								; $17C8 ; $ED,$B0
		xor	a							; $17CA ; $AF
		ld	(de), a 						; $17CB ; $12
		ex	de, hl							; $17CC ; $EB
		inc	hl							; $17CD ; $23

; =============== S U B R O U T I N E =======================================

; writes timestamp

sub_17CE:				; CODE REF: ROM:1849
		ld	(hl), a 						; $17CE ; $77
		inc	hl							; $17CF ; $23
		ld	(hl), a 						; $17D0 ; $77
		inc	hl							; $17D1 ; $23
		rst	08h		; API					; $17D2 ; $CF
		db	8Eh		; get date				; $17D3 ; $8E
		call	c, sub_120A						; $17D4 ; $DC,$0A,$12
		rst	30h							; $17D7 ; $F7
		db	0							; $17D8 ; $00
		xor	a		; save 4 zeros				; $17D9 ; $AF
		ld	(hl), a 						; $17DA ; $77
		inc	l							; $17DB ; $2C
		ld	(hl), a 						; $17DC ; $77
		inc	l							; $17DD ; $2C
		ld	(hl), a 						; $17DE ; $77
		inc	l							; $17DF ; $2C
		ld	(hl), a 						; $17E0 ; $77
		inc	l							; $17E1 ; $2C
		rst	30h							; $17E2 ; $F7
		db	0							; $17E3 ; $00
		ld	(hl), a 						; $17E4 ; $77
		inc	l							; $17E5 ; $2C
		ld	(hl), a 						; $17E6 ; $77
		inc	l							; $17E7 ; $2C
		ld	b, a							; $17E8 ; $47
		ld	c, b							; $17E9 ; $48
		ld	d, c							; $17EA ; $51
		ld	e, d							; $17EB ; $5A
		rst	30h							; $17EC ; $F7
		db	0							; $17ED ; $00
		push	hl							; $17EE ; $E5
		call	sub_180C						; $17EF ; $CD,$0C,$18
		pop	hl							; $17F2 ; $E1
		ret	c							; $17F3 ; $D8
		push	hl							; $17F4 ; $E5
		call	RD_BCDE24						; $17F5 ; $CD,$6B,$11
		ld	hl, 3C1Bh						; $17F8 ; $21,$1B,$3C
		rst	30h							; $17FB ; $F7
		db	0							; $17FC ; $00
		pop	hl							; $17FD ; $E1
		or	a							; $17FE ; $B7
		ret								; $17FF ; $C9

; =============== S U B R O U T I N E =======================================

; set current file cluster (IX+$14..+$17) to zero

WR_ZERO20:				; CODE REF: ROM:1748 ROM:1856
		ld	b, 0							; $1800 ; $06,$00
		ld	c, b							; $1802 ; $48
		ld	d, c							; $1803 ; $51
		ld	e, d							; $1804 ; $5A
		call	WR_BCDE20						; $1805 ; $CD,$44,$11
		call	sub_19F8						; $1808 ; $CD,$F8,$19
		ret								; $180B ; $C9

; =============== S U B R O U T I N E =======================================

; write sector buffer at $2600

sub_180C:				; CODE REF: sub_16AD+24
					; sub_1790+2F ...
		ld	hl, 2600h						; $180C ; $21,$00,$26
		call	unk_3138						; $180F ; $CD,$38,$31
		push	af							; $1812 ; $F5
		xor	a							; $1813 ; $AF
		ld	(3C26h), a						; $1814 ; $32,$26,$3C
		pop	af							; $1817 ; $F1
		ret								; $1818 ; $C9

; =============== S U B R O U T I N E =======================================

; read sector into $2600

sub_1819:				; CODE REF: ROM:16EF ROM:172C
		ld	hl, 2600h						; $1819 ; $21,$00,$26
		push	hl							; $181C ; $E5
		call	sub_1211						; $181D ; $CD,$11,$12
		pop	hl							; $1820 ; $E1
		ret	c							; $1821 ; $D8
		ld	a, 10h							; $1822 ; $3E,$10
		sub	(ix+6)							; $1824 ; $DD,$96,$06
		sla	a							; $1827 ; $CB,$27
		sla	a							; $1829 ; $CB,$27
		sla	a							; $182B ; $CB,$27
		sla	a							; $182D ; $CB,$27
		sla	a							; $182F ; $CB,$27
		ld	e, a							; $1831 ; $5F
		ld	d, 0							; $1832 ; $16,$00
		rl	d							; $1834 ; $CB,$12
		add	hl, de							; $1836 ; $19
		ex	de, hl							; $1837 ; $EB
		or	a							; $1838 ; $B7
		ret								; $1839 ; $C9

; ---------------------------------------------------------------------------

; create file

loc_183A:				; CODE REF: ROM:1722
		call	sub_1654						; $183A ; $CD,$54,$16
		push	bc							; $183D ; $C5
		push	de							; $183E ; $D5
		ld	l, (ix+1Ch)						; $183F ; $DD,$6E,$1C
		ld	h, (ix+1Dh)						; $1842 ; $DD,$66,$1D
		ld	de, 0Ch 						; $1845 ; $11,$0C,$00
		add	hl, de							; $1848 ; $19
		call	sub_17CE						; $1849 ; $CD,$CE,$17
		pop	de							; $184C ; $D1
		pop	bc							; $184D ; $C1
		ret	c							; $184E ; $D8
		call	unk_3104						; $184F ; $CD,$04,$31
		call	nc, sub_1102						; $1852 ; $D4,$02,$11
		ret	c							; $1855 ; $D8
		call	WR_ZERO20						; $1856 ; $CD,$00,$18
		call	WR_BCDE15						; $1859 ; $CD,$DE,$19
		call	sub_1789						; $185C ; $CD,$89,$17
		ld	hl, 1AA1h						; $185F ; $21,$A1,$1A

loc_1862:				; CODE REF: ROM:loc_1883
		ld	(3DEEh), hl						; $1862 ; $22,$EE,$3D
		call	sub_1A46						; $1865 ; $CD,$46,$1A
		ld	(ix+0), 0						; $1868 ; $DD,$36,$00,$00
		jp	loc_1740						; $186C ; $C3,$40,$17

; ---------------------------------------------------------------------------

; open file

loc_186F:				; CODE REF: ROM:1725
		ld	a, (3C01h)						; $186F ; $3A,$01,$3C
		push	af							; $1872 ; $F5
		and	3							; $1873 ; $E6,$03
		ld	(ix+1), a						; $1875 ; $DD,$77,$01
		call	RD_BCDE24						; $1878 ; $CD,$6B,$11
		call	WR_BCDE2						; $187B ; $CD,$2C,$1A
		call	sub_1654						; $187E ; $CD,$54,$16
		call	sub_18F5						; $1881 ; $CD,$F5,$18
		ld	l,(ix+28)						; $1884 ; $DD,$6E,$1C
		ld	h,(ix+29)						; $1887 ; $DD,$66,$1D
		ld	de,$001C						; $188A ; $11,$1C,$00
		add	hl,de							; $188D ; $19
		call	sub_18BC						; $188E ; $CD,$BC,$18
		pop	af							; $1891 ; $F1
		bit	6,a							; $1892 ; $CB,$77
		jr	z,loc_18B9						; $1894 ; $28,$23
		ld	hl, DRVDATA						; $1896 ; $21,$00,$2D
		ld	bc, 80h 						; $1899 ; $01,$80,$00
		call	sub_1697						; $189C ; $CD,$97,$16
		ret	c							; $189F ; $D8
		call	sub_18D8						; $18A0 ; $CD,$D8,$18
		ld	l, 0Fh							; $18A3 ; $2E,$0F
		jr	z, loc_18B0						; $18A5 ; $28,$09
		ld	(ix+0Fh), 0						; $18A7 ; $DD,$36,$0F,$00
		push	hl							; $18AB ; $E5
		call	sub_18C3						; $18AC ; $CD,$C3,$18
		pop	hl							; $18AF ; $E1

loc_18B0:				; CODE REF: ROM:18A5
		ld	de, (3C23h)						; $18B0 ; $ED,$5B,$23,$3C
		ld	bc, 8							; $18B4 ; $01,$08,$00
		rst	30h							; $18B7 ; $F7
		db	6							; $18B8 ; $06
loc_18B9:	jp	loc_177D						; $18B9 ; $C3,$7D,$17

; =============== S U B R O U T I N E =======================================

; read value from the directory entry

sub_18BC:
		rst	30h							; $18BC ; $F7
		db	1							; $18BC ; $F7
		call	sub_19F8						; $18BD ; $01,$CD,$F8,$19
		or	a							; $18C1 ; $B7
		ret								; $18C2 ; $C9

; =============== S U B R O U T I N E =======================================

; 3DOS metadata

sub_18C3:				; CODE REF: ROM:18AC
		push	af							; $18C3 ; $F5
		ld	a, 0FFh 						; $18C4 ; $3E,$FF
		ld	(hl), a 						; $18C6 ; $77
		inc	l							; $18C7 ; $2C
		call	sub_1A05						; $18C8 ; $CD,$05,$1A
		ld	(hl), e 						; $18CB ; $73
		inc	l							; $18CC ; $2C
		ld	(hl), d 						; $18CD ; $72
		inc	l							; $18CE ; $2C
		ld	b, 5							; $18CF ; $06,$05
		xor	a							; $18D1 ; $AF

loc_18D2:				; CODE REF: sub_18C3+11
		ld	(hl), a 						; $18D2 ; $77
		inc	l							; $18D3 ; $2C
		djnz	loc_18D2						; $18D4 ; $10,$FC
		pop	af							; $18D6 ; $F1
		ret								; $18D7 ; $C9

; =============== S U B R O U T I N E =======================================

; check +3DOS header

sub_18D8:				; CODE REF: ROM:18A0
		push	hl							; $18D8 ; $E5
		ld	de, 40h 						; $18D9 ; $11,$40,$00
		ld	bc, 9							; $18DC ; $01,$09,$00

loc_18DF:				; CODE REF: sub_18D8+D
		ld	a, (de) 						; $18DF ; $1A
		cpi								; $18E0 ; $ED,$A1
		jr	nz, loc_18E8						; $18E2 ; $20,$04
		inc	de							; $18E4 ; $13
		jp	pe, loc_18DF						; $18E5 ; $EA,$DF,$18

loc_18E8:				; CODE REF: sub_18D8+A
		pop	hl							; $18E8 ; $E1
		ret	nz							; $18E9 ; $C0
		ld	c, 7Fh							; $18EA ; $0E,$7F
		xor	a							; $18EC ; $AF

loc_18ED:				; CODE REF: sub_18D8+18
		add	a, (hl) 						; $18ED ; $86
		cpi								; $18EE ; $ED,$A1
		jp	pe, loc_18ED						; $18F0 ; $EA,$ED,$18
		cp	(hl)							; $18F3 ; $BE
		ret								; $18F4 ; $C9

; =============== S U B R O U T I N E =======================================

; set offset to zero.

sub_18F5:
		call	WR_BCDE7						; $18F5 ; $CD,$12,$1A
		call	sub_12BC						; $18F8 ; $CD,$BC,$12
		ld	b, 0		; BCDE to 00 00 00 00			; $18FB ; $06,$00
		ld	c, b							; $18FD ; $48
		ld	d, c							; $18FE ; $51
		ld	e, d							; $18FF ; $5A
		jp	WR_BCDE15	; save					; $1900 ; $C3,$DE,$19


; =============== S U B R O U T I N E =======================================

; read permisions

		bit	0, (ix+1)						; $1903 ; $DD,$CB,$01,$46
		ld	a, 8		; "Access denied"			; $1907 ; $3E,$08
		scf			; error flag				; $1909 ; $37
		ret	z							; $190A ; $C8
		push	hl							; $190B ; $E5
		call	sub_19AE						; $190C ; $CD,$AE,$19
		pop	hl							; $190F ; $E1
		ld	a, b							; $1910 ; $78
		or	c							; $1911 ; $B1
		ret	z							; $1912 ; $C8

; ---------------------------------------------------------------------------

; file block transfer

sub_1913:				; CODE REF: sub_1697+5
		res	2, (ix+1)						; $1913 ; $DD,$CB,$01,$96
		push	bc							; $1917 ; $C5

loc_1918:				; CODE REF: sub_1913+38
		ld	e, (ix+0Fh)						; $1918 ; $DD,$5E,$0F
		ld	a, (ix+10h)						; $191B ; $DD,$7E,$10
		and	1							; $191E ; $E6,$01
		ld	d, a							; $1920 ; $57
		call	sub_1959						; $1921 ; $CD,$59,$19
		jr	c, loc_194E						; $1924 ; $38,$28
		push	bc							; $1926 ; $C5
		push	hl							; $1927 ; $E5
		ld	hl, 200h	; 512 byte				; $1928 ; $21,$00,$02
		sbc	hl, de							; $192B ; $ED,$52
		ex	de, hl							; $192D ; $EB
		ld	h, b							; $192E ; $60
		ld	l, c							; $192F ; $69
		sbc	hl, de							; $1930 ; $ED,$52
		jr	c, loc_1936						; $1932 ; $38,$02
		ld	b, d							; $1934 ; $42
		ld	c, e							; $1935 ; $4B

loc_1936:				; CODE REF: sub_1913+1F
		pop	hl							; $1936 ; $E1
		push	bc							; $1937 ; $C5
		call	sub_196A						; $1938 ; $CD,$6A,$19
		pop	de							; $193B ; $D1
		pop	bc							; $193C ; $C1
		jr	c, loc_194E						; $193D ; $38,$0F
		ld	a, c							; $193F ; $79
		sub	e							; $1940 ; $93
		ld	c, a							; $1941 ; $4F
		ld	a, b							; $1942 ; $78
		sbc	a, d							; $1943 ; $9A
		ld	b, a							; $1944 ; $47
		or	c							; $1945 ; $B1
		ex	de, hl							; $1946 ; $EB
		call	sub_19D0						; $1947 ; $CD,$D0,$19
		ex	de, hl							; $194A ; $EB
		jr	nz, loc_1918						; $194B ; $20,$CB
		or	a							; $194D ; $B7

loc_194E:				; CODE REF: sub_1913+11
					; sub_1913+2A
		pop	de							; $194E ; $D1
		push	af							; $194F ; $F5
		ex	de, hl							; $1950 ; $EB
		or	a							; $1951 ; $B7
		sbc	hl, bc							; $1952 ; $ED,$42
		ld	b, h							; $1954 ; $44
		ld	c, l							; $1955 ; $4D
		ex	de, hl							; $1956 ; $EB
		pop	af							; $1957 ; $F1
		ret								; $1958 ; $C9

; =============== S U B R O U T I N E =======================================

;

sub_1959:				; CODE REF: sub_1913+E
		or	e							; $1959 ; $B3
		ret	nz							; $195A ; $C0
		push	de							; $195B ; $D5
		push	bc							; $195C ; $C5
		push	hl							; $195D ; $E5
		call	RD_BCDE15						; $195E ; $CD,$EB,$19
		rst	30h							; $1961 ; $F7
		db	0Dh							; $1962 ; $0D
		call	nz, sub_1266						; $1963 ; $C4,$66,$12
		pop	hl							; $1966 ; $E1
		pop	bc							; $1967 ; $C1
		pop	de							; $1968 ; $D1
		ret								; $1969 ; $C9

; =============== S U B R O U T I N E =======================================

; read sector using 2A00 cache

sub_196A:				; CODE REF: sub_1913+25

		ld	a, b							; $196A ; $78
		sub	2							; $196B ; $D6,$02
		or	c							; $196D ; $B1
		jr	nz, loc_1981						; $196E ; $20,$11
		bit	2, (ix+1)
		jp	nz, loc_1358						; $1974 ; $C2,$58,$13
		bit	5, (ix+1)						; $1977 ; $DD,$CB,$01,$6E
		jp	nz, sub_1211						; $197B ; $C2,$11,$12
		jp	loc_124B						; $197E ; $C3,$4B,$12

; ---------------------------------------------------------------------------

loc_1981:				; CODE REF: sub_196A+4
		push	bc							; $1981 ; $C5
		push	hl							; $1982 ; $E5
		call	sub_1218						; $1983 ; $CD,$18,$12
		pop	de							; $1986 ; $D1
		pop	bc							; $1987 ; $C1
		ret	c							; $1988 ; $D8
		ld	l, (ix+0Fh)						; $1989 ; $DD,$6E,$0F
		ld	a, (ix+10h)						; $198C ; $DD,$7E,$10
		and	1							; $198F ; $E6,$01
		add	a, h							; $1991 ; $84
		ld	h, a							; $1992 ; $67
		bit	2, (ix+1)						; $1993 ; $DD,$CB,$01,$56
		jr	nz, loc_19A8						; $1997 ; $20,$0F
		bit	5, (ix+1)						; $1999 ; $DD,$CB,$01,$6E
		jr	z, loc_19A4						; $199D ; $28,$05
		ldir								; $199F ; $ED,$B0
		ex	de, hl							; $19A1 ; $EB
		or	a							; $19A2 ; $B7
		ret								; $19A3 ; $C9

; ---------------------------------------------------------------------------

loc_19A4:				; CODE REF: sub_196A+33
		rst	30h							; $19A4 ; $F7
		db	6							; $19A4 ; $F7
		ex	de, hl							; $19A5 ; $06,$EB
		ret								; $19A7 ; $C9

; ---------------------------------------------------------------------------

loc_19A8:				; CODE REF: sub_196A+2D
		ex	de, hl							; $19A8 ; $EB
		rst	30h							; $19A9 ; $F7
		db	7							; $19AA ; $07
		jp	loc_1242						; $19AB ; $C3,$42,$12

; =============== S U B R O U T I N E =======================================

; end of file

sub_19AE:				; CODE REF: ROM:190C
		push	bc							; $19AE ; $C5
		call	RD_BCDE15						; $19AF ; $CD,$EB,$19
		ld	h, (ix+0Ch)						; $19B2 ; $DD,$66,$0C
		ld	l, (ix+0Bh)						; $19B5 ; $DD,$6E,$0B
		or	a							; $19B8 ; $B7
		sbc	hl, de							; $19B9 ; $ED,$52
		ex	de, hl							; $19BB ; $EB
		ld	h, (ix+0Eh)						; $19BC ; $DD,$66,$0E
		ld	l, (ix+0Dh)						; $19BF ; $DD,$6E,$0D
		sbc	hl, bc							; $19C2 ; $ED,$42
		pop	bc							; $19C4 ; $C1
		ld	a, h							; $19C5 ; $7C
		or	l							; $19C6 ; $B5
		ret	nz							; $19C7 ; $C0
		ld	h, d							; $19C8 ; $62
		ld	l, e							; $19C9 ; $6B
		sbc	hl, bc							; $19CA ; $ED,$42
		ret	nc							; $19CC ; $D0
		ld	b, d							; $19CD ; $42
		ld	c, e							; $19CE ; $4B
		ret								; $19CF ; $C9

; =============== S U B R O U T I N E =======================================

; update value

sub_19D0:				; CODE REF: sub_1913+34
		push	de							; $19D0 ; $D5
		push	bc							; $19D1 ; $C5
		call	RD_BCDE15						; $19D2 ; $CD,$EB,$19
		call	PLUS_BCDE						; $19D5 ; $CD,$42,$08
		call	WR_BCDE15						; $19D8 ; $CD,$DE,$19
		pop	bc							; $19DB ; $C1
		pop	de							; $19DC ; $D1
		ret								; $19DD ; $C9

; =============== S U B R O U T I N E =======================================

; change file offset

WR_BCDE15:				; CODE REF: sub_14DE+1E ROM:174B
					; ...
		ld	(ix+0Fh), e						; $19DE ; $DD,$73,$0F
		ld	(ix+10h), d						; $19E1 ; $DD,$72,$10
		ld	(ix+11h), c						; $19E4 ; $DD,$71,$11
		ld	(ix+12h), b						; $19E7 ; $DD,$70,$12
		ret								; $19EA ; $C9

; =============== S U B R O U T I N E =======================================

; read file offset

RD_BCDE15:				; CODE REF: sub_1486+AA
					; sub_1959+5 ...
		ld	e, (ix+0Fh)						; $19EB ; $DD,$5E,$0F
		ld	d, (ix+10h)						; $19EE ; $DD,$56,$10
		ld	c, (ix+11h)						; $19F1 ; $DD,$4E,$11
		ld	b, (ix+12h)						; $19F4 ; $DD,$46,$12
		ret								; $19F7 ; $C9

; =============== S U B R O U T I N E =======================================

; save sector

sub_19F8:				; CODE REF: sub_14DE+18
					; WR_ZERO20+8 ...
		ld	(ix+0Bh), e						; $19F8 ; $DD,$73,$0B
		ld	(ix+0Ch), d						; $19FB ; $DD,$72,$0C
		ld	(ix+0Dh), c						; $19FE ; $DD,$71,$0D
		ld	(ix+0Eh), b						; $1A01 ; $DD,$70,$0E
		ret								; $1A04 ; $C9

; =============== S U B R O U T I N E =======================================


sub_1A05:				; CODE REF: sub_1486+A4
					; sub_16AD+1F ...
		ld	e, (ix+0Bh)						; $1A05 ; $DD,$5E,$0B
		ld	d, (ix+0Ch)						; $1A08 ; $DD,$56,$0C
		ld	c, (ix+0Dh)						; $1A0B ; $DD,$4E,$0D
		ld	b, (ix+0Eh)						; $1A0E ; $DD,$46,$0E
		ret								; $1A11 ; $C9

; =============== S U B R O U T I N E =======================================

; save file/directory first cluster value

WR_BCDE7:				; CODE REF: sub_1486+4
					; sub_153A+5C ...
		ld	(ix+7), e						; $1A12 ; $DD,$73,$07
		ld	(ix+8), d						; $1A15 ; $DD,$72,$08
		ld	(ix+9), c						; $1A18 ; $DD,$71,$09
		ld	(ix+0Ah), b						; $1A1B ; $DD,$70,$0A
		ret								; $1A1E ; $C9

; =============== S U B R O U T I N E =======================================

; read size

sub_1A1F:				; CODE REF: sub_16AD+10
		ld	e, (ix+7)						; $1A1F ; $DD,$5E,$07
		ld	d, (ix+8)						; $1A22 ; $DD,$56,$08
		ld	c, (ix+9)						; $1A25 ; $DD,$4E,$09
		ld	b, (ix+0Ah)						; $1A28 ; $DD,$46,$0A
		ret								; $1A2B ; $C9

; =============== S U B R O U T I N E =======================================

; store directory sector number
WR_BCDE2:				; CODE REF: ROM:1745 ROM:187B
		ld	(ix+2), e						; $1A2C ; $DD,$73,$02
		ld	(ix+3), d						; $1A2F ; $DD,$72,$03
		ld	(ix+4), c						; $1A32 ; $DD,$71,$04
		ld	(ix+5), b						; $1A35 ; $DD,$70,$05
		ret								; $1A38 ; $C9

; =============== S U B R O U T I N E =======================================

;
sub_1A39:				; CODE REF: ROM:16E9 sub_1A68+16
		ld	e, (ix+2)						; $1A39 ; $DD,$5E,$02
		ld	d, (ix+3)						; $1A3C ; $DD,$56,$03
		ld	c, (ix+4)						; $1A3F ; $DD,$4E,$04
		ld	b, (ix+5)						; $1A42 ; $DD,$46,$05
		ret								; $1A45 ; $C9

; =============== S U B R O U T I N E =======================================

; find (opened) file

;
sub_1A46:				; CODE REF: ROM:1865
		push	bc							; $1A46 ; $C5
		push	de							; $1A47 ; $D5
		ld	hl, 2420h						; $1A48 ; $21,$20,$24
		ld	b, 0Fh							; $1A4B ; $06,$0F

loc_1A4D:				; CODE REF: sub_1A46+1C
		ld	a, (hl) 						; $1A4D ; $7E
		and	a							; $1A4E ; $A7
		jr	z, loc_1A5E						; $1A4F ; $28,$0D
		ld	a, ixh							; $1A51 ; $DD,$7C
		cp	h							; $1A53 ; $BC
		jr	nz, loc_1A5B						; $1A54 ; $20,$05
		ld	a, ixl							; $1A56 ; $DD,$7D
		cp	l							; $1A58 ; $BD
		jr	z, loc_1A5E						; $1A59 ; $28,$03

loc_1A5B:				; CODE REF: sub_1A46+E
		call	sub_1A68						; $1A5B ; $CD,$68,$1A

loc_1A5E:				; CODE REF: sub_1A46+9
					; sub_1A46+13
		ld	de, 20h 						; $1A5E ; $11,$20,$00
		add	hl, de							; $1A61 ; $19
		djnz	loc_1A4D						; $1A62 ; $10,$E9
		pop	de							; $1A64 ; $D1
		pop	bc							; $1A65 ; $C1
		or	a							; $1A66 ; $B7
		ret								; $1A67 ; $C9

; =============== S U B R O U T I N E =======================================

;

sub_1A68:				; CODE REF: sub_1A46:loc_1A5B
		ld	a, (hl) 						; $1A68 ; $7E
		cp	(ix+0)							; $1A69 ; $DD,$BE,$00
		ret	nz							; $1A6C ; $C0
		push	hl							; $1A6D ; $E5
		ld	a, 6							; $1A6E ; $3E,$06
		add	a, l							; $1A70 ; $85
		ld	l, a							; $1A71 ; $6F
		ld	a, (hl) 						; $1A72 ; $7E
		cp	(ix+6)							; $1A73 ; $DD,$BE,$06
		pop	hl							; $1A76 ; $E1
		ret	nz							; $1A77 ; $C0
		push	bc							; $1A78 ; $C5
		push	hl							; $1A79 ; $E5
		ld	a, 5							; $1A7A ; $3E,$05
		add	a, l							; $1A7C ; $85
		ld	l, a							; $1A7D ; $6F
		call	sub_1A39						; $1A7E ; $CD,$39,$1A
		call	COMP_BCDE						; $1A81 ; $CD,$A6,$06
		call	z, RST28	; ; procedure call, address saved at	; $1A84 ; $CC,$28,$00
					; 3DEE
		pop	hl							; $1A87 ; $E1
		pop	bc							; $1A88 ; $C1
		ret								; $1A89 ; $C9

; ---------------------------------------------------------------------------

		pop	hl							; $1A8A ; $E1
		pop	hl							; $1A8B ; $E1
		pop	hl							; $1A8C ; $E1
		pop	hl							; $1A8D ; $E1
		pop	de							; $1A8E ; $D1
		pop	bc							; $1A8F ; $C1
		scf								; $1A90 ; $37
		ret								; $1A91 ; $C9

; ---------------------------------------------------------------------------

; clear directory attribute bit4
		dec	l							; $1A92 ; $2D
		dec	l							; $1A93 ; $2D
		dec	l							; $1A94 ; $2D
		res	4, (hl) 						; $1A95 ; $CB,$A6
		ld	a, 0Ah							; $1A97 ; $3E,$0A
		add	a, l							; $1A99 ; $85
		ld	l, a							; $1A9A ; $6F
		call	sub_1A05						; $1A9B ; $CD,$05,$1A
		jp	WR_BCDE 						; $1A9E ; $C3,$BB,$06

; ---------------------------------------------------------------------------

; mark descriptors
		dec	l							; $1AA1 ; $2D
		dec	l							; $1AA2 ; $2D
		dec	l							; $1AA3 ; $2D
		set	4, (hl) 						; $1AA4 ; $CB,$E6
		res	3, (hl) 						; $1AA6 ; $CB,$9E
		ld	a, 6							; $1AA8 ; $3E,$06
		add	a, l							; $1AAA ; $85
		ld	l, a							; $1AAB ; $6F
		ex	de, hl							; $1AAC ; $EB
		push	ix							; $1AAD ; $DD,$E5
		pop	hl							; $1AAF ; $E1
		ld	a, 7							; $1AB0 ; $3E,$07
		add	a, l							; $1AB2 ; $85
		ld	l, a							; $1AB3 ; $6F
		ld	bc, 15h 						; $1AB4 ; $01,$15,$00
		ldir								; $1AB7 ; $ED,$B0
		ret								; $1AB9 ; $C9

; ---------------------------------------------------------------------------

; maybe data????

		rla								; $1ABA ; $17
		ld	h, 0EEh 						; $1ABB ; $26,$EE
		ld	a, (de) 						; $1ABD ; $1A
		ret	z							; $1ABE ; $C8
		ld	a, (de) 						; $1ABF ; $1A
		add	a, 1Ah							; $1AC0 ; $C6,$1A
		nop								; $1AC2 ; $00
		nop								; $1AC3 ; $00
		ld	de, 0B726h						; $1AC4 ; $11,$26,$B7
		ret								; $1AC7 ; $C9

; ---------------------------------------------------------------------------

; write one sector

		call	sub_12652						; $1AC8 ; $CD,$52,$26
		ld	a, ixl							; $1ACB ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1ACD ; $D3,$E3
		ld	a, (3DF8h)						; $1ACF ; $3A,$F8,$3D
		ld	ixh, a							; $1AD2 ; $DD,$67
		xor	a							; $1AD4 ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1AD5 ; $D3,$E3
		call	byte_24B4+169h						; $1AD7 ; $CD,$1D,$26
		ret	c							; $1ADA ; $D8
		ld	e, (iy+8)						; $1ADB ; $FD,$5E,$08
		ld	a, ixl							; $1ADE ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1AE0 ; $D3,$E3
		ld	a, e							; $1AE2 ; $7B
		push	de							; $1AE3 ; $D5
		rst	08h		; API					; $1AE4 ; $CF
		db	9Eh		; write file				; $1AE5 ; $9E
		pop	de							; $1AE6 ; $D1
		push	af							; $1AE7 ; $F5
		ld	a, e							; $1AE8 ; $7B
		rst	08h		; API					; $1AE9 ; $CF
		db	9Ch		; file sync				; $1AEA ; $9C
		pop	af							; $1AEB ; $F1
		jr	loc_1B43						; $1AEC ; $18,$55

; ---------------------------------------------------------------------------

; read one sector

		bit	6, (iy+1)	; MMC/SD or SDHC?			; $1AEE ; $FD,$CB,$01,$76
		call	z, byte_24B4+19Eh					; $1AF2 ; $CC,$52,$26
		ld	a, ixl							; $1AF5 ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1AF7 ; $D3,$E3
		ld	a, (3DF8h)						; $1AF9 ; $3A,$F8,$3D
		ld	ixh, a							; $1AFC ; $DD,$67
		xor	a							; $1AFE ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1AFF ; $D3,$E3
		push	hl							; $1B01 ; $E5
		bit	6, (iy+1)						; $1B02 ; $FD,$CB,$01,$76
		jr	z, loc_1B24						; $1B06 ; $28,$1C
		ld	a, b							; $1B08 ; $78
		or	c							; $1B09 ; $B1
		jr	nz, loc_1B15						; $1B0A ; $20,$09
		ld	hl, 0Fh 						; $1B0C ; $21,$0F,$00
		or	a							; $1B0F ; $B7
		sbc	hl, de							; $1B10 ; $ED,$52
		jp	nc, byte_24B4+13Eh					; $1B12 ; $D2,$F2,$25

loc_1B15:				; CODE REF: ROM:1B0A
		ld	hl, 10h 						; $1B15 ; $21,$10,$00
		call	SUB_BCDE						; $1B18 ; $CD,$47,$08
		call	byte_24B4+19Eh						; $1B1B ; $CD,$52,$26
		ld	a, (iy+9)						; $1B1E ; $FD,$7E,$09
		call	sub_12643						; $1B21 ; $CD,$43,$26

loc_1B24:				; CODE REF: ROM:1B06
		pop	hl							; $1B24 ; $E1
		call	byte_24B4+171h						; $1B25 ; $CD,$25,$26
		ret	c							; $1B28 ; $D8
		ld	e, (iy+8)						; $1B29 ; $FD,$5E,$08
		ld	a, ixl							; $1B2C ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1B2E ; $D3,$E3
		ld	a, e							; $1B30 ; $7B
		push	bc							; $1B31 ; $C5
		rst	08h							; $1B32 ; $CF
		db	9Dh							; $1B33 ; $9D
		ex	(sp), hl						; $1B34 ; $E3
		sbc	hl, bc							; $1B35 ; $ED,$42
		ex	(sp), hl						; $1B37 ; $E3
		pop	bc							; $1B38 ; $C1
		jr	z, loc_1B43						; $1B39 ; $28,$08
		ld	d, h							; $1B3B ; $54
		ld	e, l							; $1B3C ; $5D
		inc	de							; $1B3D ; $13
		ld	(hl), 0 						; $1B3E ; $36,$00
		dec	bc							; $1B40 ; $0B
		ldir								; $1B41 ; $ED,$B0

loc_1B43:				; CODE REF: ROM:1AEC ROM:1B39
		ld	iyl, a							; $1B43 ; $FD,$6F
		ld	a, ixh							; $1B45 ; $DD,$7C
		ld	(3DF8h), a						; $1B47 ; $32,$F8,$3D
		ld	a, 0							; $1B4A ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1B4C ; $D3,$E3
		ld	a, iyl							; $1B4E ; $FD,$7D
		ret								; $1B50 ; $C9

; =============== S U B R O U T I N E =======================================

; print null-terminated string and comma with space

PRN_NSTRC:				; CODE REF: PRN_DRV+13 PRN_DRV+19
		call	PRN_NSTR	; print string				; $1B51 ; $CD,$4F,$08
		inc	hl							; $1B54 ; $23
		ld	a, 2Ch		; print comma				; $1B55 ; $3E,$2C
		rst	10h							; $1B57 ; $D7
		ld	a, 20h		; print space char			; $1B58 ; $3E,$20
		rst	10h							; $1B5A ; $D7
		ret								; $1B5B ; $C9

; ---------------------------------------------------------------------------

TXT_DETCT:	db	44h		; DATA REF: RST00+1DA			; $1B5C ; $44	; 'D'
		db	65h							; $1B5D ; $65	; 'e'
		db	74h							; $1B5E ; $74	; 't'
		db	65h							; $1B5F ; $65	; 'e'
		db	63h							; $1B60 ; $63	; 'c'
		db	74h							; $1B61 ; $74	; 't'
		db	69h							; $1B62 ; $69	; 'i'
		db	6Eh							; $1B63 ; $6E	; 'n'
		db	67h							; $1B64 ; $67	; 'g'
		db	20h							; $1B65 ; $20	; ' '
		db	44h							; $1B66 ; $44	; 'D'
		db	65h							; $1B67 ; $65	; 'e'
		db	76h							; $1B68 ; $76	; 'v'
		db	69h							; $1B69 ; $69	; 'i'
		db	63h							; $1B6A ; $63	; 'c'
		db	65h							; $1B6B ; $65	; 'e'
		db	73h							; $1B6C ; $73	; 's'
		db	2Eh							; $1B6D ; $2E	; '.'
		db	2Eh							; $1B6E ; $2E	; '.'
		db	2Eh							; $1B6F ; $2E	; '.'
		db	0Dh							; $1B70 ; $0D
		db	0							; $1B71 ; $00
		db	2Fh							; $1B72 ; $2F	; '/'
		db	53h							; $1B73 ; $53	; 'S'
		db	59h							; $1B74 ; $59	; 'Y'
		db	53h							; $1B75 ; $53	; 'S'
		db	2Fh							; $1B76 ; $2F	; '/'
		db	43h							; $1B77 ; $43	; 'C'
		db	4Fh							; $1B78 ; $4F	; 'O'
		db	4Eh							; $1B79 ; $4E	; 'N'
		db	46h							; $1B7A ; $46	; 'F'
		db	49h							; $1B7B ; $49	; 'I'
		db	47h							; $1B7C ; $47	; 'G'
		db	2Fh							; $1B7D ; $2F	; '/'
		db	45h							; $1B7E ; $45	; 'E'
		db	53h							; $1B7F ; $53	; 'S'
		db	58h							; $1B80 ; $58	; 'X'
		db	44h							; $1B81 ; $44	; 'D'
		db	4Fh							; $1B82 ; $4F	; 'O'
		db	53h							; $1B83 ; $53	; 'S'
		db	2Eh							; $1B84 ; $2E	; '.'
		db	43h							; $1B85 ; $43	; 'C'
		db	46h							; $1B86 ; $46	; 'F'
		db	47h							; $1B87 ; $47	; 'G'
		db	0							; $1B88 ; $00

; =============== S U B R O U T I N E =======================================

; copy last four ROM bytes at LAST4 to HL

COPY4:					; CODE REF: RST00+1AF RST00+21B
		ex	de, hl							; $1B89 ; $EB
		ld	hl, LAST4	; last 4 bytes from ESX ROM to (DE)	; $1B8A ; $21,$FC,$1F
		ldi								; $1B8D ; $ED,$A0
		ldi								; $1B8F ; $ED,$A0
		ldi								; $1B91 ; $ED,$A0
		ldi								; $1B93 ; $ED,$A0
		ret								; $1B95 ; $C9

; =============== S U B R O U T I N E =======================================

; write to card

sub_1B96:				; CODE REF: SD_WR:SD_WR2
		push	ix							; $1B96 ; $DD,$E5
		ld	a, (3DF9h)						; $1B98 ; $3A,$F9,$3D
		ld	ixh, a							; $1B9B ; $DD,$67
		ld	a, 0		; page 00				; $1B9D ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1B9F ; $D3,$E3
		ld	a, 0EBh 						; $1BA1 ; $3E,$EB
		call	loc_26A0						; $1BA3 ; $CD,$A0,$26
		jr	CALL_REMAP						; $1BA6 ; $18,$10

; =============== S U B R O U T I N E =======================================

; read from card

sub_1BA8:				; CODE REF: SD_RD:loc_1F06
		push	ix							; $1BA8 ; $DD,$E5

loc_1BAA:
		ld	a, (3DF9h)						; $1BAA ; $3A,$F9,$3D
		ld	ixh, a							; $1BAD ; $DD,$67
		ld	a, 0		; page 00				; $1BAF ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1BB1 ; $D3,$E3
		ld	a, 0EBh 						; $1BB3 ; $3E,$EB
		call	loc_26B0						; $1BB5 ; $CD,$B0,$26

CALL_REMAP:				; CODE REF: sub_1B96+10
		ld	a, ixh							; $1BB8 ; $DD,$7C
		out	(0E3h), a						; $1BBA ; $D3,$E3
		pop	ix							; $1BBC ; $DD,$E1
		ld	a, 87h							; $1BBE ; $3E,$87
		out	(0Bh), a						; $1BC0 ; $D3,$0B
		ret								; $1BC2 ; $C9

; ---------------------------------------------------------------------------

ESXGR:					; DATA REF: LOGO
; comprimed graphic data
		db	$A4, $03, $C0, $A2, $30, $AB, $1F, $E1, $C0, $A1	; $1C03 ; $FF
		db	$78, $A9, $03, $E0, $7F, $E0, $78, $A1, $7E, $A9	; $1C1C ; $FF
		db	$1F, $F8, $E0, $C0, $1E, $A1, $EF, $C0, $A3, $3F	; $1C2F ; $FF
		db	$C0, $A3, $78, $FD, $80, $01, $FF, $C1, $CD, $F0	; $1C4F ; $FF
		db	$A1, $07, $80, $F1, $E0, $A3, $E0, $3D, $C0, $3F	; $1CA8 ; $FF
		db	$FE, $F1, $8C, $7E, $A1, $1F, $E1, $C0, $C3, $F0	; $1CC0 ; $FF
		db	$A1, $01, $C0, $1F, $FF, $FE, $1E, $3B, $06, $0F	; $1CDE ; $FF
		db	$C0, $38, $71, $C0, $1F, $FC, $A1, $03, $80, $1F
		db	$3F, $80, $1C, $0E, $06, $01, $F0, $30, $39, $FF
		db	$F8, $1E, $A1, $F3, $80, $0F, $A2, $3C, $0F, $87
		db	$A1, $78, $70, $1C, $7F, $80, $0E, $07, $FF, $80
		db	$0F, $78, $A1, $38, $1B, $C3, $A1, $1E, $70, $0C
		db	$A2, $0E, $1C, $1F, $C0, $3E, $FC, $08, $70, $30
		db	$E3, $A1, $07, $F0, $0E, $18, $A1, $1C, $30, $0F
		db	$FF, $F8, $FC, $10, $E0, $E0, $71, $80, $01, $F8
		db	$06, $3C, $A1, $1C, $60, $0E, $FF, $C0, $F8, $11
		db	$C3, $C0, $19, $80, $A1, $78, $06, $7C, $A1, $38
		db	$E0, $0E, $A1, $01, $F0, $33, $0F, $A1, $0C, $C0
		db	$A1, $3C, $06, $78, $A1, $70, $E0, $26, $01, $01
		db	$E0, $3E, $7C, $A1, $06, $C0, $A1, $3C, $06, $F0
		db	$A1, $E0, $F0, $C7, $06, $01, $C0, $1F, $E0, $A1
		db	$02, $40, $A1, $7F, $0F, $F0, $01, $C0, $FF, $83
		db	$FC, $03, $C0, $1C, $A2, $03, $21, $FF, $FF, $FF
		db	$E0, $03, $80, $7E, $A1, $F0, $03, $80, $30, $A2
		db	$01, $23, $FF, $F9, $FD, $E0, $07, $A4, $03, $80
		db	$F0, $A3, $93, $FF, $E0, $79, $E0, $0E, $A4, $03
		db	$C7, $C0, $A3, $01, $FE, $A1, $01, $C0, $3C, $A4
		db	$01, $FF, $A7, $01, $C0, $F8, $A5, $7C, $A7, $01
		db	$E7, $E0, $AE, $FF, $80, $AE, $3C, $A2, $A0, $F0
		db	$1C, $D4, $1E, $6D, $1E, $F0, $1C, $00, $00, $F0
		db	$1C
; end of graphic data

; ---------------------------------------------------------------------------

; SD card init

SD_PREP:	ld	l, a		; save drive ID 			; $1CF0 ; $6F
		and	0E0h		; just 3 highest bits			; $1CF1 ; $E6,$E0
		cp	80h		; SD?					; $1CF3 ; $FE,$80
		scf			; error flag				; $1CF5 ; $37
		ret	nz		; not a SD card 			; $1CF6 ; $C0
		ld	a, l		; restore drive ID			; $1CF7 ; $7D
		call	SD_START	; initialize SD card			; $1CF8 ; $CD,$0E,$1D
		ret	c		; ret if error				; $1CFB ; $D8
		call	sub_1F8C	; read first block			; $1CFC ; $CD,$8C,$1F
		ld	a, (iy+0)						; $1CFF ; $FD,$7E,$00
		ret								; $1D02 ; $C9

; =============== S U B R O U T I N E =======================================

SD_CARDSEL:				; CODE REF: SD_START+7 SD_WR+13
					; ...
		and	8		; slot 1 or 2?				; $1D03 ; $E6,$08
		ld	a, 0F6h 						; $1D05 ; $3E,$F6
		jr	z, SD_CARDSEL1						; $1D07 ; $28,$01
		dec	a							; $1D09 ; $3D

SD_CARDSEL1:				; CODE REF: SD_CARDSEL+4
		ld	(3DFEh), a	; save F5 or F6 			; $1D0A ; $32,$FE,$3D
		ret								; $1D0D ; $C9

; =============== S U B R O U T I N E =======================================

SD_START:				; CODE REF: ROM:1CF8
		ld	(3DF2h), de	; save regs				; $1D0E ; $ED,$53,$F2,$3D
		ld	(3DFAh), a						; $1D12 ; $32,$FA,$3D
		call	SD_CARDSEL	; select card				; $1D15 ; $CD,$03,$1D
		call	SD_INIT 	; try to init				; $1D18 ; $CD,$C3,$1D
		ret	c		; init error				; $1D1B ; $D8
		call	SD_CMD48	; get card version			; $1D1C ; $CD,$83,$1D
		ret	c		; identification error			; $1D1F ; $D8
		ld	hl, 3E00h	; block buffer for CSD			; $1D20 ; $21,$00,$3E
		ld	a, 49h		; CMD9, ask for CSD			; $1D23 ; $3E,$49
		call	SD_GETID	; read 16+2 bytes			; $1D25 ; $CD,$B2,$1D
		ret	c		; error 				; $1D28 ; $D8
		ld	hl, 3E20h	; block buffer + 20h			; $1D29 ; $21,$20,$3E
		ld	a, 4Ah		; CMD10, ask for CID			; $1D2C ; $3E,$4A
		call	SD_GETID	; read 16+2 bytes			; $1D2E ; $CD,$B2,$1D
		ret	c		; error 				; $1D31 ; $D8
		ld	a, (3DFAh)	; restore ACC				; $1D32 ; $3A,$FA,$3D
		call	SD_ADDDEV	; ? unknown				; $1D35 ; $CD,$12,$1F
		ld	a, 7Ah		; CMD58, read OCR			; $1D38 ; $3E,$7A
		ld	de, 0		; argument 00 00 00 00			; $1D3A ; $11,$00,$00
		call	SD_CMD_R7	; read OCR				; $1D3D ; $CD,$04,$1E
		ret	c		; error 				; $1D40 ; $D8
		ld	a, b		; highest response byte 		; $1D41 ; $78
		and	40h		; check CCS bit 			; $1D42 ; $E6,$40
		or	3		; add 3 				; $1D44 ; $F6,$03
		ld	(iy+1), a	; save to esxvars as card type		; $1D46 ; $FD,$77,$01
		and	40h		; CCS again				; $1D49 ; $E6,$40
		call	z, SD_CMD50	; CCS not set, try CMD16 to set block	; $1D4B ; $CC,$7A,$1D
					; 512 bytes
		ld	hl, 3E05h	; block buffer + 5			; $1D4E ; $21,$05,$3E
		call	SD_CSD		; modify CSD				; $1D51 ; $CD,$2B,$1F
		push	iy							; $1D54 ; $FD,$E5
		pop	hl							; $1D56 ; $E1
		inc	hl							; $1D57 ; $23
		inc	hl							; $1D58 ; $23
		inc	hl							; $1D59 ; $23
		inc	hl							; $1D5A ; $23
		rst	30h							; $1D5B ; $F7
		db	0							; $1D5C ; $00
		ld	hl, 3E21h	; move OEM ID to start at BLOCK BUFFER	; $1D5D ; $21,$21,$3E
					; + 20h
		ld	de, 3E20h						; $1D60 ; $11,$20,$3E
		push	de							; $1D63 ; $D5
		ldi								; $1D64 ; $ED,$A0
		ldi								; $1D66 ; $ED,$A0
		ld	a, 20h		; insert " " after OEM ID		; $1D68 ; $3E,$20
		ld	(de), a 						; $1D6A ; $12
		pop	hl							; $1D6B ; $E1
		ld	de, (3DF2h)	; restore reg				; $1D6C ; $ED,$5B,$F2,$3D
		ld	bc, 8							; $1D70 ; $01,$08,$00
		rst	30h							; $1D73 ; $F7
		db	6		; block copy				; $1D74 ; $06
		ld	a, (iy+0)						; $1D74 ; $06,$FD
		or	a		; flag: OK				; $1D78 ; $B7
		ret								; $1D79 ; $C9

; =============== S U B R O U T I N E =======================================

SD_CMD50:				; CODE REF: SD_START+3D
		ld	a, 50h		; CMD16 				; $1D7A ; $3E,$50
		ld	de, 200h	; 512 bytes per block			; $1D7C ; $11,$00,$02
		ld	b, e		; argument 00 02 00 00			; $1D7F ; $43
		ld	c, e							; $1D80 ; $4B
		jr	SD_ANYCMD	; send cmd to SD			; $1D81 ; $18,$6C

; =============== S U B R O U T I N E =======================================

SD_CMD48:				; CODE REF: SD_START+E
		ld	a, 48h		; CMD8					; $1D83 ; $3E,$48
		ld	de, 1AAh	; argument 00 00 01 AA			; $1D85 ; $11,$AA,$01
		call	SD_CMD_R7	; awaiting 4 bytes as response		; $1D88 ; $CD,$04,$1E
		ld	hl, SD_CMD41	; continue with CMD1			; $1D8B ; $21,$E8,$1D
		jr	c, SD_CMD48A	; unknown cmd, it is v1 card		; $1D8E ; $38,$03
		ld	hl, SD_ACMD41	; continue with ACMD41			; $1D90 ; $21,$A3,$1D

SD_CMD48A:				; CODE REF: SD_CMD48+B
		ld	bc, 78h 	; two counters				; $1D93 ; $01,$78,$00

SD_CMD48B:				; CODE REF: SD_CMD48+19
					; SD_CMD48+1C
		push	bc							; $1D96 ; $C5
		call	CALL_HL 	; try CMD1/ACMD41			; $1D97 ; $CD,$B1,$1D
		pop	bc							; $1D9A ; $C1
		ret	nc							; $1D9B ; $D0
		djnz	SD_CMD48B	; try many, many times			; $1D9C ; $10,$F8
		dec	c							; $1D9E ; $0D
		jr	nz, SD_CMD48B						; $1D9F ; $20,$F5
		scf			; no response, error			; $1DA1 ; $37
		ret								; $1DA2 ; $C9

; =============== S U B R O U T I N E =======================================

SD_ACMD41:				; DATA REF: SD_CMD48+D
		ld	a, 77h		; ACMD prefix				; $1DA3 ; $3E,$77
		call	SD_CMDNOARG	; no arguments				; $1DA5 ; $CD,$EA,$1D
		ld	a, 69h		; ACMD41				; $1DA8 ; $3E,$69
		ld	bc, 4000h	; argument 40 00 00 00			; $1DAA ; $01,$00,$40
		ld	d, c							; $1DAD ; $51
		ld	e, c							; $1DAE ; $59
		jr	SD_ANYCMD	; send to SD				; $1DAF ; $18,$3E

; =============== S U B R O U T I N E =======================================

CALL_HL:				; CODE REF: SD_CMD48+14
		jp	(hl)		; substitution of CALL (HL)		; $1DB1 ; $E9

; =============== S U B R O U T I N E =======================================

; get card identification

SD_GETID:				; CODE REF: SD_START+17
					; SD_START+20
		call	SD_CMDNOARG	; send command				; $1DB2 ; $CD,$EA,$1D
		ret	c		; error 				; $1DB5 ; $D8
		call	SD_R1B		; wait for data token			; $1DB6 ; $CD,$47,$1E
		ret	c		; error 				; $1DB9 ; $D8
		ld	b, 12h		; 16 + 2 bytes to read			; $1DBA ; $06,$12
		ld	c, SPI		; SD card SPI data			; $1DBC ; $0E,$EB
		inir			; read data from SD			; $1DBE ; $ED,$B2
		or	a		; flag: OK				; $1DC0 ; $B7
		jr	SD_DEACT	; disable CS				; $1DC1 ; $18,$1E

; =============== S U B R O U T I N E =======================================

; initialize SD card

SD_INIT:				; CODE REF: SD_START+A
		call	SD_DEACT						; $1DC3 ; $CD,$E1,$1D
		ld	b, 0Ah		; 10 x 8 bit burst			; $1DC6 ; $06,$0A

SD_INIT1:				; CODE REF: SD_INIT+9
		ld	a, 0FFh 	; send FF				; $1DC8 ; $3E,$FF
		out	(SPI), a	; SD card SPI data			; $1DCA ; $D3,$EB
		djnz	SD_INIT1	; send burst				; $1DCC ; $10,$FA
		call	SD_ACT		; enable CS				; $1DCE ; $CD,$63,$1E
		ld	b, 8		; try 8 times				; $1DD1 ; $06,$08

SD_INIT2:				; CODE REF: SD_INIT+1B
		ld	a, 40h		; CMD0 (init)				; $1DD3 ; $3E,$40
		ld	de, 0		; argument 00 00 00 00			; $1DD5 ; $11,$00,$00
		push	bc		; save counter				; $1DD8 ; $C5
		call	SD_CMDZERO	; send cmd				; $1DD9 ; $CD,$F7,$1D
		pop	bc		; restore counter			; $1DDC ; $C1
		ret	nc		; card initialized			; $1DDD ; $D0
		djnz	SD_INIT2	; try again				; $1DDE ; $10,$F3
		scf			; error flag				; $1DE0 ; $37

SD_DEACT:				; CODE REF: SD_GETID+F SD_INIT
					; ...
		push	af		; save error flag			; $1DE1 ; $F5
		ld	a, 0FFh 	; disable both CS lines 		; $1DE2 ; $3E,$FF
		out	(SDCS), a	; SD card CS signal			; $1DE4 ; $D3,$E7
		pop	af		; restore error flag			; $1DE6 ; $F1
		ret								; $1DE7 ; $C9

; =============== S U B R O U T I N E =======================================

SD_CMD41:				; DATA REF: SD_CMD48+8
		ld	a, 41h							; $1DE8 ; $3E,$41

SD_CMDNOARG:				; CODE REF: SD_ACMD41+2 SD_GETID
		ld	bc, 0		; argument is 00 00 00 00		; $1DEA ; $01,$00,$00
		ld	d, b							; $1DED ; $50
		ld	e, c							; $1DEE ; $59

SD_ANYCMD:				; CODE REF: SD_CMD50+7
					; SD_ACMD41+C ...
		call	SD_CMD		; send to SD				; $1DEF ; $CD,$1D,$1E
		or	a		; R1 is 00?				; $1DF2 ; $B7
		ret	z		; cmd accepted				; $1DF3 ; $C8

SD_BADRESP:				; CODE REF: SD_CMDZERO+A
		scf			; cmd error				; $1DF4 ; $37
		jr	SD_DEACT	; deactivate SD 			; $1DF5 ; $18,$EA

; =============== S U B R O U T I N E =======================================

SD_CMDZERO:				; CODE REF: SD_INIT+16 SD_CMD_R7
		ld	bc, 0		; first two bytes are zeros		; $1DF7 ; $01,$00,$00
		call	SD_CMD		; send cmd				; $1DFA ; $CD,$1D,$1E
		ld	b, a							; $1DFD ; $47
		and	0FEh		; check response			; $1DFE ; $E6,$FE
		ld	a, b							; $1E00 ; $78
		jr	nz, SD_BADRESP						; $1E01 ; $20,$F1
		ret								; $1E03 ; $C9

; =============== S U B R O U T I N E =======================================

; read R7 response

SD_CMD_R7:				; CODE REF: SD_START+2F
					; SD_CMD48+5
		call	SD_CMDZERO	; send command and consume R1	; $1E04 ; $CD,$F7,$1D
		ret	c		; error 				; $1E07 ; $D8
		push	af							; $1E08 ; $F5
; CMD58 OCR is a fixed four-byte payload. Unlike R1/NCR polling,
; each byte must be read exactly once: FF is valid payload data.
		in	a, (SPI)	; OCR byte 3				; $1E09
		ld	h, a		; to HLDE				; $1E0B
		in	a, (SPI)	; OCR byte 2				; $1E0C
		ld	l, a							; $1E0E
		in	a, (SPI)	; OCR byte 1				; $1E0F
		ld	d, a							; $1E11
		in	a, (SPI)	; OCR byte 0				; $1E12
		ld	e, a							; $1E14
		ld	b, h		; HL to BC				; $1E15
		ld	c, l							; $1E16
		pop	af							; $1E17
		ret							; $1E18
		defs	4, 0		; preserve original addresses through $1E1C

; =============== S U B R O U T I N E =======================================

; set command to sd card

SD_CMD: 				; CODE REF: SD_CMD41:SD_ANYCMD
					; SD_CMDZERO+3
		call	SD_ACT		; activate SD card			; $1E1D ; $CD,$63,$1E
		out	(SPI), a	; SD card SPI data			; $1E20 ; $D3,$EB
		push	af							; $1E22 ; $F5
		ld	a, b		; fourg bytes as argument		; $1E23 ; $78
		nop								; $1E24 ; $00
		out	(SPI), a	; SD card SPI data			; $1E25 ; $D3,$EB
		ld	a, c							; $1E27 ; $79
		nop								; $1E28 ; $00
		out	(SPI), a	; SD card SPI data			; $1E29 ; $D3,$EB
		ld	a, d							; $1E2B ; $7A
		nop								; $1E2C ; $00
		out	(SPI), a	; SD card SPI data			; $1E2D ; $D3,$EB
		ld	a, e							; $1E2F ; $7B
		nop								; $1E30 ; $00
		out	(SPI), a	; SD card SPI data			; $1E31 ; $D3,$EB
		pop	af							; $1E33 ; $F1
		cp	40h		; CMD0? 				; $1E34 ; $FE,$40
		ld	b, 95h		; CRC is 95h				; $1E36 ; $06,$95
		jr	z, SD_CMD1						; $1E38 ; $28,$08
		cp	48h		; CMD8? 				; $1E3A ; $FE,$48
		ld	b, 87h		; CRC is 87				; $1E3C ; $06,$87
		jr	z, SD_CMD1						; $1E3E ; $28,$02
		ld	b, 0FFh 	; other commands do not need CRC	; $1E40 ; $06,$FF

SD_CMD1:				; CODE REF: SD_CMD+1B SD_CMD+21
		ld	a, b		; CRC to ACC (why not put CRC to ACC	; $1E42 ; $78
					; directly?????)
		out	(SPI), a	; SD card SPI data			; $1E43 ; $D3,$EB
		jr	SD_R1		; wait for R1 response			; $1E45 ; $18,$0E

; ---------------------------------------------------------------------------

SD_R1B: 				; CODE REF: SD_GETID+4
					; SD_RD:SD_RD1
		ld	b, 0Ah		; timer 				; $1E47 ; $06,$0A

SD_R1B1:				; CODE REF: SD_CMD+34
		push	bc							; $1E49 ; $C5
		call	SD_R1		; read response 			; $1E4A ; $CD,$55,$1E
		pop	bc							; $1E4D ; $C1
		cp	0FEh		; FE is token				; $1E4E ; $FE,$FE
		ret	z							; $1E50 ; $C8
		djnz	SD_R1B1 	; wait more				; $1E51 ; $10,$F6
		scf			; error, timeout			; $1E53 ; $37
		ret								; $1E54 ; $C9

; ---------------------------------------------------------------------------

SD_R1:					; CODE REF: SD_CMD_R7+5
					; SD_CMD_R7+9 ...
		ld	bc, 32h 	; two timers				; $1E55 ; $01,$32,$00

SD_R11: 				; CODE REF: SD_CMD+40 SD_CMD+43
		in	a, (SPI)	; SD card SPI data			; $1E58 ; $DB,$EB
		cp	0FFh		; no response?				; $1E5A ; $FE,$FF
		ret	nz		; response received			; $1E5C ; $C0
		djnz	SD_R11		; repeat				; $1E5D ; $10,$F9
		dec	c		; timer countdown			; $1E5F ; $0D
		jr	nz, SD_R11	; wait more				; $1E60 ; $20,$F6
		ret								; $1E62 ; $C9

; =============== S U B R O U T I N E =======================================

; activate SD card

SD_ACT: 				; CODE REF: SD_INIT+B SD_CMD
		push	af		; save ACC				; $1E63 ; $F5
		in	a, (SPI)	; dummy read				; $1E64 ; $DB,$EB
		ld	a, (3DFEh)	; read card slot			; $1E66 ; $3A,$FE,$3D
		out	(SDCS), a	; SD card CS signal			; $1E69 ; $D3,$E7
		pop	af							; $1E6B ; $F1
		ret								; $1E6C ; $C9

; =============== S U B R O U T I N E =======================================

; write block to SD

SD_WR:
		ld	a, (iy+1)	; MMC/SD or SDHC?			; $1E6D ; $FD,$7E,$01
		and	40h		; get flag				; $1E70 ; $E6,$40
		call	z, MUL512_BCDE	; if MMC, BCDE*512			; $1E72 ; $CC,$1F,$1F
		ld	a, (iy+0)	; get CS status 			; $1E75 ; $FD,$7E,$00
		ld	ixh, a		; save for a while			; $1E78 ; $DD,$67
		ld	a, ixl		; mem ctrl reg, map page		; $1E7A ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1E7C ; $D3,$E3
		ld	a, ixh		; restore CS				; $1E7E ; $DD,$7C
		call	SD_CARDSEL	; save to CS reg			; $1E80 ; $CD,$03,$1D
		ld	a, 58h		; CMD24 - WRITE 			; $1E83 ; $3E,$58
		call	SD_ANYCMD	; send to SD				; $1E85 ; $CD,$EF,$1D
		ld	a, 6		; "I/O error"				; $1E88 ; $3E,$06
		jr	c, SD_FIN	; stop reading, deactivate CS		; $1E8A ; $38,$3C
		ld	a, 0FEh 	; start data token			; $1E8C ; $3E,$FE
		out	(SPI), a	; to SD 				; $1E8E ; $D3,$EB
		ld	bc, SPI 	; set SPI port, B (counter) to zero	; $1E90 ; $01,$EB,$00
		ld	a, h		; check if HL points to buffer		; $1E93 ; $7C
		cp	3Dh							; $1E94 ; $FE,$3D
		jr	nz, SD_WR1	; write block				; $1E96 ; $20,$0B
		ld	b, 0		; 512 bytes to read			; $1E98 ; $06,$00
					; ???? Error, B was already set to zero !!!! by ld bc, SPI
		ld	a, b		; zero					; $1E9A ; $78

SD_WR512:				; CODE REF: SD_WR+32
		out	(c), a		; write 512 zeros ???? OUT (SPI), A	; $1E9B ; $ED,$79
					; takes 1T less
		out	(c), a							; $1E9D ; $ED,$79
		djnz	SD_WR512						; $1E9F ; $10,$FA
		jr	SD_WR3							; $1EA1 ; $18,$0C

; ---------------------------------------------------------------------------

SD_WR1: 				; CODE REF: SD_WR+29
		call	sub_1FC7	; check 2E8E var			; $1EA3 ; $CD,$C7,$1F
		jr	nz, SD_WR2	; if not zero, skip data writing	; $1EA6 ; $20,$04
		otir			; send 256 + 256 bytes from RAM to	; $1EA8 ; $ED,$B3
		otir			; card					; $1EAA ; $ED,$B3

SD_WR2: 				; CODE REF: SD_WR+39
		call	nz, sub_1B96	; ? unknown				; $1EAC ; $C4,$96,$1B

SD_WR3: 				; CODE REF: SD_WR+34
		ld	a, 0FFh 	; send dummy CRC1			; $1EAF ; $3E,$FF
		out	(SPI), a	; SD card SPI data			; $1EB1 ; $D3,$EB
		nop			; send dummy CRC2 to card		; $1EB3 ; $00
		out	(SPI), a	; SD card SPI data			; $1EB4 ; $D3,$EB
		call	SD_R1		; read R1 response			; $1EB6 ; $CD,$55,$1E
		and	1Fh		; only bits 5 to 1 needed		; $1EB9 ; $E6,$1F
		cp	5		; data accepted/rejected?		; $1EBB ; $FE,$05
		ld	a, 6		; "I/O error"				; $1EBD ; $3E,$06
		scf			; error flag				; $1EBF ; $37
		jr	nz, SD_FIN	; disable CS				; $1EC0 ; $20,$06

SD_WR4: 				; CODE REF: SD_WR+59
		call	SD_R1		; read R1 response			; $1EC2 ; $CD,$55,$1E
		or	a		; 00 means busy 			; $1EC5 ; $B7
		jr	z, SD_WR4	; wait more (no timeout ??????) 	; $1EC6 ; $28,$FA

SD_FIN: 				; CODE REF: SD_WR+1D SD_WR+53 ...
		call	SD_DEACT	; deactivate CS line			; $1EC8 ; $CD,$E1,$1D
		ld	ixl, a		; save return code			; $1ECB ; $DD,$6F
		ld	a, 0		; map page 00 back			; $1ECD ; $3E,$00
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1ECF ; $D3,$E3
		ld	a, ixl		; restore return code			; $1ED1 ; $DD,$7D
		ret								; $1ED3 ; $C9

; =============== S U B R O U T I N E =======================================

; read block from SD

SD_RD:
		ld	a, (iy+1)	; SD/SDHC				; $1ED4 ; $FD,$7E,$01
		and	40h		; get flag				; $1ED7 ; $E6,$40
		call	z, MUL512_BCDE	; convert address if SDHC		; $1ED9 ; $CC,$1F,$1F
		ld	a, (iy+0)	; get CS status 			; $1EDC ; $FD,$7E,$00
		ld	ixh, a		; save for a while			; $1EDF ; $DD,$67
		ld	a, ixl		; map page				; $1EE1 ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1EE3 ; $D3,$E3
		ld	a, ixh		; restore CS				; $1EE5 ; $DD,$7C
		call	SD_CARDSEL	; select card slot			; $1EE7 ; $CD,$03,$1D
		ld	a, 51h		; CMD17 - READ				; $1EEA ; $3E,$51
		call	SD_ANYCMD	; send command				; $1EEC ; $CD,$EF,$1D
		jr	nc, SD_RD1	; command OK				; $1EEF ; $30,$04

SD_RDERR:				; CODE REF: SD_RD+24
		ld	a, 6		; "I/O error"				; $1EF1 ; $3E,$06
		jr	SD_FIN		; disable CS and finish reading 	; $1EF3 ; $18,$D3

; ---------------------------------------------------------------------------

SD_RD1: 				; CODE REF: SD_RD+1B
		call	SD_R1B		; wait for token			; $1EF5 ; $CD,$47,$1E
		jr	c, SD_RDERR	; no token, error			; $1EF8 ; $38,$F7
		call	sub_1FC7	; check 2E8E sysvar			; $1EFA ; $CD,$C7,$1F
		jr	nz, loc_1F06	; no data				; $1EFD ; $20,$07
		ld	bc, SPI 	; set port, and length of data = 256	; $1EFF ; $01,$EB,$00
		inir			; read 512 bytes			; $1F02 ; $ED,$B2
		inir			; from SD card and save to memory	; $1F04 ; $ED,$B2

loc_1F06:				; CODE REF: SD_RD+29
		call	nz, sub_1BA8	; ? unknown				; $1F06 ; $C4,$A8,$1B
		nop			; wait a bit				; $1F09 ; $00
		in	a, (SPI)	; read CRC1				; $1F0A ; $DB,$EB
		nop								; $1F0C ; $00
		in	a, (SPI)	; read CRC2				; $1F0D ; $DB,$EB
		or	a		; flag: OK				; $1F0F ; $B7
		jr	SD_FIN		; deactivate CS 			; $1F10 ; $18,$B6

; =============== S U B R O U T I N E =======================================

SD_ADDDEV:				; CODE REF: SD_START+27
		call	DEV_ADD 	; add SD card as a device (no error	; $1F12 ; $CD,$41,$03
					; handling ?????)
		ld	hl, 1CE4h	; some consts?				; $1F15 ; $21,$E4,$1C
		ld	(iy+2), l						; $1F18 ; $FD,$75,$02
		ld	(iy+3), h						; $1F1B ; $FD,$74,$03
		ret								; $1F1E ; $C9

; =============== S U B R O U T I N E =======================================

; multiply BCDE by 512

MUL512_BCDE:				; CODE REF: SD_WR+5 SD_RD+5 ...
		ld	b, c							; $1F1F ; $41
		ld	c, d							; $1F20 ; $4A
		ld	d, e							; $1F21 ; $53
		ld	e, 0							; $1F22 ; $1E,$00

DOUBLE_BCDE:				; CODE REF: SD_CSD+17
		sla	d							; $1F24 ; $CB,$22
		rl	c							; $1F26 ; $CB,$11
		rl	b							; $1F28 ; $CB,$10
		ret								; $1F2A ; $C9

; =============== S U B R O U T I N E =======================================

; get CSD from SD

SD_CSD: 				; CODE REF: SD_START+43
		ld	a, (iy+1)	; SD flag				; $1F2B ; $FD,$7E,$01
		and	40h		; SDHC? 				; $1F2E ; $E6,$40
		jr	z, SD_CSD1	; just MMC/SD				; $1F30 ; $28,$12
		inc	hl		; skip two bytes			; $1F32 ; $23
		inc	hl							; $1F33 ; $23
		ld	a, (hl) 	; read byte				; $1F34 ; $7E
		and	3Fh		; remove highest bits			; $1F35 ; $E6,$3F
		ld	c, a		; save to C				; $1F37 ; $4F
		inc	hl		; next two bytes to DE			; $1F38 ; $23
		ld	d, (hl) 						; $1F39 ; $56
		inc	hl							; $1F3A ; $23
		ld	e, (hl) 						; $1F3B ; $5E
		call	INC_BCDE	; add 1 				; $1F3C ; $CD,$2D,$08
		call	MUL512_BCDE	; multiply by 1024			; $1F3F ; $CD,$1F,$1F
		jr	DOUBLE_BCDE						; $1F42 ; $18,$E0

; ---------------------------------------------------------------------------

SD_CSD1:				; CODE REF: SD_CSD+5
		ld	a, (hl) 	; first byte				; $1F44 ; $7E
		and	0Fh		; just lower nibble			; $1F45 ; $E6,$0F
		push	af		; save for a while			; $1F47 ; $F5
		inc	hl		; next byte				; $1F48 ; $23
		ld	a, (hl) 						; $1F49 ; $7E
		and	3		; two lowest bits			; $1F4A ; $E6,$03
		ld	d, a		; save to D				; $1F4C ; $57
		inc	hl							; $1F4D ; $23
		ld	e, (hl) 	; third byte to E			; $1F4E ; $5E
		inc	hl							; $1F4F ; $23
		ld	a, (hl) 	; fourth byte				; $1F50 ; $7E
		and	0C0h		; highest bits only			; $1F51 ; $E6,$C0
		add	a, a		; double DEA				; $1F53 ; $87
		rl	e							; $1F54 ; $CB,$13
		rl	d							; $1F56 ; $CB,$12
		add	a, a		; double DEA again			; $1F58 ; $87
		rl	e							; $1F59 ; $CB,$13
		rl	d							; $1F5B ; $CB,$12
		inc	de		; +1					; $1F5D ; $13
		inc	hl							; $1F5E ; $23
		ld	a, (hl) 	; fifth byte				; $1F5F ; $7E
		and	3		; two lowest bits			; $1F60 ; $E6,$03
		ld	b, a		; to B					; $1F62 ; $47
		inc	hl							; $1F63 ; $23
		ld	a, (hl) 	; sixth byte				; $1F64 ; $7E
		and	80h		; MSB only				; $1F65 ; $E6,$80
		add	a, a		; double BA				; $1F67 ; $87
		rl	b							; $1F68 ; $CB,$10
		inc	b		; +2					; $1F6A ; $04
		inc	b							; $1F6B ; $04
		pop	af		; restore modified first byte		; $1F6C ; $F1
		add	a, b							; $1F6D ; $80
		ld	bc, 0							; $1F6E ; $01,$00,$00
		call	MUL_BCDE	; BCDE * (A+1)				; $1F71 ; $CD,$80,$1F
		ld	e, d		; BCDE div 256				; $1F74 ; $5A
		ld	d, c							; $1F75 ; $51
		ld	c, b							; $1F76 ; $48
		ld	b, 0							; $1F77 ; $06,$00
		srl	c		; BCDE div 2				; $1F79 ; $CB,$39
		rr	d							; $1F7B ; $CB,$1A
		rr	e							; $1F7D ; $CB,$1B
		ret								; $1F7F ; $C9

; =============== S U B R O U T I N E =======================================

MUL_BCDE:				; CODE REF: SD_CSD+46 MUL_BCDE+9
		sla	e		; double BCDE				; $1F80 ; $CB,$23
		rl	d							; $1F82 ; $CB,$12
		rl	c							; $1F84 ; $CB,$11
		rl	b							; $1F86 ; $CB,$10
		dec	a							; $1F88 ; $3D
		jr	nz, MUL_BCDE						; $1F89 ; $20,$F5
		ret								; $1F8B ; $C9

; =============== S U B R O U T I N E =======================================

sub_1F8C:				; CODE REF: ROM:1CFC
		ld	bc, 0		; BCDE = 00 00 00 00			; $1F8C ; $01,$00,$00
		ld	d, b							; $1F8F ; $50
		ld	e, c							; $1F90 ; $59
		ld	hl, 3E00h	; buffer				; $1F91 ; $21,$00,$3E
		rst	08h							; $1F94 ; $CF

; ---------------------------------------------------------------------------

		db	81h		; disk read				; $1F95 ; $81

; ---------------------------------------------------------------------------

		ret	c		; report error				; $1F96 ; $D8
		ld	hl, (3FFEh)	; last two bytes of buffer data 	; $1F97 ; $2A,$FE,$3F
		ld	a, h		; zeros?				; $1F9A ; $7C
		and	l							; $1F9B ; $A5
		scf			; error flag				; $1F9C ; $37
		ret	nz		; return if not zeros			; $1F9D ; $C0
		push	iy							; $1F9E ; $FD,$E5
		pop	hl							; $1FA0 ; $E1
		ld	de, 8		; 8 bytes				; $1FA1 ; $11,$08,$00
		add	hl, de		; add					; $1FA4 ; $19
		ex	de, hl							; $1FA5 ; $EB
		ld	b, 4							; $1FA6 ; $06,$04
		ld	hl, 3FBEh						; $1FA8 ; $21,$BE,$3F

loc_1FAB:				; CODE REF: sub_1F8C+38
		ld	a, (hl) 						; $1FAB ; $7E
		and	7Fh							; $1FAC ; $E6,$7F
		inc	hl							; $1FAE ; $23
		inc	hl							; $1FAF ; $23
		inc	hl							; $1FB0 ; $23
		inc	hl							; $1FB1 ; $23
		jr	nz, loc_1FBA						; $1FB2 ; $20,$06
		or	(hl)							; $1FB4 ; $B6
		jr	z, loc_1FBA						; $1FB5 ; $28,$03
		inc	(iy+0)							; $1FB7 ; $FD,$34,$00

loc_1FBA:				; CODE REF: sub_1F8C+26
					; sub_1F8C+29
		ld	a, b							; $1FBA ; $78
		ld	bc, 4							; $1FBB ; $01,$04,$00
		add	hl, bc							; $1FBE ; $09
		ld	c, 8							; $1FBF ; $0E,$08
		ldir								; $1FC1 ; $ED,$B0
		ld	b, a							; $1FC3 ; $47
		djnz	loc_1FAB						; $1FC4 ; $10,$E5
		ret								; $1FC6 ; $C9

; =============== S U B R O U T I N E =======================================

sub_1FC7:				; CODE REF: SD_WR:SD_WR1 SD_RD+26
		push	ix		; remap and check esx variable		; $1FC7 ; $DD,$E5
		ld	a, (3DF9h)						; $1FC9 ; $3A,$F9,$3D
		ld	ixl, a							; $1FCC ; $DD,$6F
		xor	a							; $1FCE ; $AF
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1FCF ; $D3,$E3
		ld	a, (2E8Eh)						; $1FD1 ; $3A,$8E,$2E
		and	a							; $1FD4 ; $A7
		ld	a, ixl							; $1FD5 ; $DD,$7D
		out	(MEMPAGE), a	; DIVMMC memory mapping port		; $1FD7 ; $D3,$E3
		pop	ix							; $1FD9 ; $DD,$E1
		ret								; $1FDB ; $C9

; ---------------------------------------------------------------------------

		db	0							; $1FDC ; $00
		db	0							; $1FDD ; $00
		db	0							; $1FDE ; $00
		db	0							; $1FDF ; $00
		db	0							; $1FE0 ; $00
		db	0							; $1FE1 ; $00
		db	0							; $1FE2 ; $00
		db	0							; $1FE3 ; $00
		db	0							; $1FE4 ; $00
		db	0							; $1FE5 ; $00
		db	0							; $1FE6 ; $00
		db	0							; $1FE7 ; $00
		db	0							; $1FE8 ; $00
		db	0							; $1FE9 ; $00
		db	0							; $1FEA ; $00
		db	0							; $1FEB ; $00
		db	0							; $1FEC ; $00
		db	0							; $1FED ; $00
		db	0							; $1FEE ; $00
		db	0							; $1FEF ; $00
		db	0							; $1FF0 ; $00
		db	0							; $1FF1 ; $00
		db	0							; $1FF2 ; $00
		db	0							; $1FF3 ; $00

; ---------------------------------------------------------------------------

JMP2ZX: 				; CODE REF: ROM:003D SAVE+1E ...
		ex	(sp), hl	; discard return address		; $1FF4 ; $E3
		jr	RET2ZX		; jump to HL addr			; $1FF5 ; $18,$03

; ---------------------------------------------------------------------------

		ei								; $1FF7 ; $FB
		ret								; $1FF8 ; $C9

; ---------------------------------------------------------------------------

		ei								; $1FF9 ; $FB

RET2ZX: 				; CODE REF: EXIT+8 RST18A+14 ...
		ret			; ret to ZX ROM 			; $1FFA ; $C9

; =============== S U B R O U T I N E =======================================

JUMP2ZX:				; CODE REF: RST00+270 RST20B+11
					; ...
		jp	(hl)		; jump to ZX ROM			; $1FFB ; $E9

; ---------------------------------------------------------------------------

LAST4:					; DATA REF: COPY4+1
		ld	a, 14h							; $1FFC ; $3E,$14
		scf								; $1FFE ; $37
		ret								; $1FFF ; $C9
; end of 'ROM'

; ---------------------------------------------------------------------------

; ===========================================================================
