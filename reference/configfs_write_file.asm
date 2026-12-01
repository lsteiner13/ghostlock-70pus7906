
C:\Users\Luggi\Downloads\exploitTest\ab1432.elf:     file format elf32-littlearm


Disassembly of section .kernel:

c03a8978 <configfs_write_file>:
c03a8978:	e1a0c00d 	mov	ip, sp
c03a897c:	e92ddff0 	push	{r4, r5, r6, r7, r8, r9, sl, fp, ip, lr, pc}
c03a8980:	e24cb004 	sub	fp, ip, #4
c03a8984:	e24dd00c 	sub	sp, sp, #12
c03a8988:	e52de004 	push	{lr}		; (str lr, [sp, #-4]!)
c03a898c:	ebf5ab35 	bl	c0113668 <__gnu_mcount_nc>
c03a8990:	e5909094 	ldr	r9, [r0, #148]	; 0x94
c03a8994:	e1a08000 	mov	r8, r0
c03a8998:	e1a05001 	mov	r5, r1
c03a899c:	e1a04002 	mov	r4, r2
c03a89a0:	e1a07003 	mov	r7, r3
c03a89a4:	e2896018 	add	r6, r9, #24
c03a89a8:	e1a00006 	mov	r0, r6
c03a89ac:	eb1fc27d 	bl	c0b993a8 <mutex_lock>
c03a89b0:	e599a010 	ldr	sl, [r9, #16]
c03a89b4:	e35a0000 	cmp	sl, #0
c03a89b8:	0a000050 	beq	c03a8b00 <configfs_write_file+0x188>
c03a89bc:	e3003fff 	movw	r3, #4095	; 0xfff
c03a89c0:	e3a02000 	mov	r2, #0
c03a89c4:	e1540003 	cmp	r4, r3
c03a89c8:	e1a0000a 	mov	r0, sl
c03a89cc:	21a04003 	movcs	r4, r3
c03a89d0:	e1a01004 	mov	r1, r4
c03a89d4:	ebfd8272 	bl	c03093a4 <__check_object_size>
c03a89d8:	e1a0300d 	mov	r3, sp
c03a89dc:	e3c33d7f 	bic	r3, r3, #8128	; 0x1fc0
c03a89e0:	e3c3303f 	bic	r3, r3, #63	; 0x3f
c03a89e4:	e5932008 	ldr	r2, [r3, #8]
c03a89e8:	e0951004 	adds	r1, r5, r4
c03a89ec:	30d11002 	sbcscc	r1, r1, r2
c03a89f0:	33a02000 	movcc	r2, #0
c03a89f4:	e3520000 	cmp	r2, #0
c03a89f8:	1a000032 	bne	c03a8ac8 <configfs_write_file+0x150>
c03a89fc:	ee13cf10 	mrc	15, 0, ip, cr3, cr0, {0}
c03a8a00:	e3cc300c 	bic	r3, ip, #12
c03a8a04:	e50bc030 	str	ip, [fp, #-48]	; 0xffffffd0
c03a8a08:	e3833004 	orr	r3, r3, #4
c03a8a0c:	ee033f10 	mcr	15, 0, r3, cr3, cr0, {0}
c03a8a10:	f57ff06f 	isb	sy
c03a8a14:	e1a01005 	mov	r1, r5
c03a8a18:	e1a02004 	mov	r2, r4
c03a8a1c:	e1a0000a 	mov	r0, sl
c03a8a20:	eb1f3214 	bl	c0b75278 <arm_copy_from_user>
c03a8a24:	e51bc030 	ldr	ip, [fp, #-48]	; 0xffffffd0
c03a8a28:	ee03cf10 	mcr	15, 0, ip, cr3, cr0, {0}
c03a8a2c:	f57ff06f 	isb	sy
c03a8a30:	e3500000 	cmp	r0, #0
c03a8a34:	1a000025 	bne	c03a8ad0 <configfs_write_file+0x158>
c03a8a38:	e5993010 	ldr	r3, [r9, #16]
c03a8a3c:	e3540000 	cmp	r4, #0
c03a8a40:	e3a02001 	mov	r2, #1
c03a8a44:	01a05004 	moveq	r5, r4
c03a8a48:	e589202c 	str	r2, [r9, #44]	; 0x2c
c03a8a4c:	e7c30004 	strb	r0, [r3, r4]
c03a8a50:	0a000017 	beq	c03a8ab4 <configfs_write_file+0x13c>
c03a8a54:	e598300c 	ldr	r3, [r8, #12]
c03a8a58:	e5933064 	ldr	r3, [r3, #100]	; 0x64
c03a8a5c:	e5935034 	ldr	r5, [r3, #52]	; 0x34
c03a8a60:	e2858004 	add	r8, r5, #4
c03a8a64:	e1a00008 	mov	r0, r8
c03a8a68:	eb1fc685 	bl	c0b9a484 <down_read>
c03a8a6c:	e5d53020 	ldrb	r3, [r5, #32]
c03a8a70:	e3530000 	cmp	r3, #0
c03a8a74:	1a00002b 	bne	c03a8b28 <configfs_write_file+0x1b0>
c03a8a78:	e5993048 	ldr	r3, [r9, #72]	; 0x48
c03a8a7c:	e1a02004 	mov	r2, r4
c03a8a80:	e5991010 	ldr	r1, [r9, #16]
c03a8a84:	e5990040 	ldr	r0, [r9, #64]	; 0x40
c03a8a88:	e5933010 	ldr	r3, [r3, #16]
c03a8a8c:	e12fff33 	blx	r3
c03a8a90:	e1a05000 	mov	r5, r0
c03a8a94:	e1a00008 	mov	r0, r8
c03a8a98:	ebf7c139 	bl	c0198f84 <up_read>
c03a8a9c:	e3550000 	cmp	r5, #0
c03a8aa0:	da000003 	ble	c03a8ab4 <configfs_write_file+0x13c>
c03a8aa4:	e1c720d0 	ldrd	r2, [r7]
c03a8aa8:	e0922005 	adds	r2, r2, r5
c03a8aac:	e0a33fc5 	adc	r3, r3, r5, asr #31
c03a8ab0:	e1c720f0 	strd	r2, [r7]
c03a8ab4:	e1a00006 	mov	r0, r6
c03a8ab8:	eb1fc041 	bl	c0b98bc4 <mutex_unlock>
c03a8abc:	e1a00005 	mov	r0, r5
c03a8ac0:	e24bd028 	sub	sp, fp, #40	; 0x28
c03a8ac4:	e89daff0 	ldm	sp, {r4, r5, r6, r7, r8, r9, sl, fp, sp, pc}
c03a8ac8:	e1a00004 	mov	r0, r4
c03a8acc:	eaffffd7 	b	c03a8a30 <configfs_write_file+0xb8>
c03a8ad0:	e0603004 	rsb	r3, r0, r4
c03a8ad4:	e1a02000 	mov	r2, r0
c03a8ad8:	e3a01000 	mov	r1, #0
c03a8adc:	e08a0003 	add	r0, sl, r3
c03a8ae0:	eb1f3b8e 	bl	c0b77920 <memset>
c03a8ae4:	e5993010 	ldr	r3, [r9, #16]
c03a8ae8:	e3a01001 	mov	r1, #1
c03a8aec:	e3a02000 	mov	r2, #0
c03a8af0:	e589102c 	str	r1, [r9, #44]	; 0x2c
c03a8af4:	e3e0500d 	mvn	r5, #13
c03a8af8:	e7c32004 	strb	r2, [r3, r4]
c03a8afc:	eaffffec 	b	c03a8ab4 <configfs_write_file+0x13c>
c03a8b00:	e3a000c0 	mov	r0, #192	; 0xc0
c03a8b04:	e1a0100a 	mov	r1, sl
c03a8b08:	e3400060 	movt	r0, #96	; 0x60
c03a8b0c:	ebfbaec5 	bl	c0294628 <__get_free_pages>
c03a8b10:	e3500000 	cmp	r0, #0
c03a8b14:	e1a0a000 	mov	sl, r0
c03a8b18:	e5890010 	str	r0, [r9, #16]
c03a8b1c:	1affffa6 	bne	c03a89bc <configfs_write_file+0x44>
c03a8b20:	e3e0500b 	mvn	r5, #11
c03a8b24:	eaffffe2 	b	c03a8ab4 <configfs_write_file+0x13c>
c03a8b28:	e1a00008 	mov	r0, r8
c03a8b2c:	e3e05001 	mvn	r5, #1
c03a8b30:	ebf7c113 	bl	c0198f84 <up_read>
c03a8b34:	eaffffde 	b	c03a8ab4 <configfs_write_file+0x13c>
