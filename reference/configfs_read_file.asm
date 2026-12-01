
C:\Users\Luggi\Downloads\exploitTest\ab1432.elf:     file format elf32-littlearm


Disassembly of section .kernel:

c03a8b38 <configfs_read_file>:
c03a8b38:	e1a0c00d 	mov	ip, sp
c03a8b3c:	e92ddff0 	push	{r4, r5, r6, r7, r8, r9, sl, fp, ip, lr, pc}
c03a8b40:	e24cb004 	sub	fp, ip, #4
c03a8b44:	e24dd014 	sub	sp, sp, #20
c03a8b48:	e52de004 	push	{lr}		; (str lr, [sp, #-4]!)
c03a8b4c:	ebf5aac5 	bl	c0113668 <__gnu_mcount_nc>
c03a8b50:	e5904094 	ldr	r4, [r0, #148]	; 0x94
c03a8b54:	e1a05000 	mov	r5, r0
c03a8b58:	e1a09003 	mov	r9, r3
c03a8b5c:	e1a07001 	mov	r7, r1
c03a8b60:	e1a08002 	mov	r8, r2
c03a8b64:	e2846018 	add	r6, r4, #24
c03a8b68:	e1a00006 	mov	r0, r6
c03a8b6c:	eb1fc20d 	bl	c0b993a8 <mutex_lock>
c03a8b70:	e594302c 	ldr	r3, [r4, #44]	; 0x2c
c03a8b74:	e3530000 	cmp	r3, #0
c03a8b78:	0a00000f 	beq	c03a8bbc <configfs_read_file+0x84>
c03a8b7c:	e595300c 	ldr	r3, [r5, #12]
c03a8b80:	e5942010 	ldr	r2, [r4, #16]
c03a8b84:	e5933064 	ldr	r3, [r3, #100]	; 0x64
c03a8b88:	e3520000 	cmp	r2, #0
c03a8b8c:	e5935034 	ldr	r5, [r3, #52]	; 0x34
c03a8b90:	0a00002d 	beq	c03a8c4c <configfs_read_file+0x114>
c03a8b94:	e285a004 	add	sl, r5, #4
c03a8b98:	e1a0000a 	mov	r0, sl
c03a8b9c:	eb1fc638 	bl	c0b9a484 <down_read>
c03a8ba0:	e5d53020 	ldrb	r3, [r5, #32]
c03a8ba4:	e3530000 	cmp	r3, #0
c03a8ba8:	0a000010 	beq	c03a8bf0 <configfs_read_file+0xb8>
c03a8bac:	e1a0000a 	mov	r0, sl
c03a8bb0:	e3e05001 	mvn	r5, #1
c03a8bb4:	ebf7c0f2 	bl	c0198f84 <up_read>
c03a8bb8:	ea000007 	b	c03a8bdc <configfs_read_file+0xa4>
c03a8bbc:	e5945000 	ldr	r5, [r4]
c03a8bc0:	e5943010 	ldr	r3, [r4, #16]
c03a8bc4:	e1a02009 	mov	r2, r9
c03a8bc8:	e58d5000 	str	r5, [sp]
c03a8bcc:	e1a01008 	mov	r1, r8
c03a8bd0:	e1a00007 	mov	r0, r7
c03a8bd4:	ebfe5797 	bl	c033ea38 <simple_read_from_buffer>
c03a8bd8:	e1a05000 	mov	r5, r0
c03a8bdc:	e1a00006 	mov	r0, r6
c03a8be0:	eb1fbff7 	bl	c0b98bc4 <mutex_unlock>
c03a8be4:	e1a00005 	mov	r0, r5
c03a8be8:	e24bd028 	sub	sp, fp, #40	; 0x28
c03a8bec:	e89daff0 	ldm	sp, {r4, r5, r6, r7, r8, r9, sl, fp, sp, pc}
c03a8bf0:	e5942048 	ldr	r2, [r4, #72]	; 0x48
c03a8bf4:	e5941010 	ldr	r1, [r4, #16]
c03a8bf8:	e5940040 	ldr	r0, [r4, #64]	; 0x40
c03a8bfc:	e592200c 	ldr	r2, [r2, #12]
c03a8c00:	e50b3030 	str	r3, [fp, #-48]	; 0xffffffd0
c03a8c04:	e12fff32 	blx	r2
c03a8c08:	e1a05000 	mov	r5, r0
c03a8c0c:	e1a0000a 	mov	r0, sl
c03a8c10:	ebf7c0db 	bl	c0198f84 <up_read>
c03a8c14:	e3550000 	cmp	r5, #0
c03a8c18:	baffffef 	blt	c03a8bdc <configfs_read_file+0xa4>
c03a8c1c:	e51b3030 	ldr	r3, [fp, #-48]	; 0xffffffd0
c03a8c20:	e3550a01 	cmp	r5, #4096	; 0x1000
c03a8c24:	d5845000 	strle	r5, [r4]
c03a8c28:	d584302c 	strle	r3, [r4, #44]	; 0x2c
c03a8c2c:	daffffe3 	ble	c03a8bc0 <configfs_read_file+0x88>
c03a8c30:	e3043490 	movw	r3, #17552	; 0x4490
c03a8c34:	e34c311e 	movt	r3, #49438	; 0xc11e
c03a8c38:	e5d32000 	ldrb	r2, [r3]
c03a8c3c:	e3520000 	cmp	r2, #0
c03a8c40:	0a000009 	beq	c03a8c6c <configfs_read_file+0x134>
c03a8c44:	e3e05004 	mvn	r5, #4
c03a8c48:	eaffffe3 	b	c03a8bdc <configfs_read_file+0xa4>
c03a8c4c:	e3a000c0 	mov	r0, #192	; 0xc0
c03a8c50:	e3400060 	movt	r0, #96	; 0x60
c03a8c54:	ebfbae82 	bl	c0294664 <get_zeroed_page>
c03a8c58:	e3500000 	cmp	r0, #0
c03a8c5c:	e5840010 	str	r0, [r4, #16]
c03a8c60:	1affffcb 	bne	c03a8b94 <configfs_read_file+0x5c>
c03a8c64:	e3e0500b 	mvn	r5, #11
c03a8c68:	eaffffdb 	b	c03a8bdc <configfs_read_file+0xa4>
c03a8c6c:	e30b0380 	movw	r0, #45952	; 0xb380
c03a8c70:	e3a02001 	mov	r2, #1
c03a8c74:	e34c00e6 	movt	r0, #49382	; 0xc0e6
c03a8c78:	e3a01059 	mov	r1, #89	; 0x59
c03a8c7c:	e5c32000 	strb	r2, [r3]
c03a8c80:	ebf63eb9 	bl	c013876c <warn_slowpath_null>
c03a8c84:	eaffffee 	b	c03a8c44 <configfs_read_file+0x10c>

c03a8c88 <configfs_release_bin_file>:
c03a8c88:	e1a0c00d 	mov	ip, sp
c03a8c8c:	e92ddbf0 	push	{r4, r5, r6, r7, r8, r9, fp, ip, lr, pc}
c03a8c90:	e24cb004 	sub	fp, ip, #4
c03a8c94:	e52de004 	push	{lr}		; (str lr, [sp, #-4]!)
c03a8c98:	ebf5aa72 	bl	c0113668 <__gnu_mcount_nc>
c03a8c9c:	e3a03000 	mov	r3, #0
c03a8ca0:	e1a05001 	mov	r5, r1
c03a8ca4:	e5914094 	ldr	r4, [r1, #148]	; 0x94
c03a8ca8:	e1a06000 	mov	r6, r0
c03a8cac:	e5d42031 	ldrb	r2, [r4, #49]	; 0x31
c03a8cb0:	e5c43030 	strb	r3, [r4, #48]	; 0x30
c03a8cb4:	e1520003 	cmp	r2, r3
c03a8cb8:	1a000004 	bne	c03a8cd0 <configfs_release_bin_file+0x48>
c03a8cbc:	e1a01005 	mov	r1, r5
c03a8cc0:	e1a00006 	mov	r0, r6
c03a8cc4:	ebfffe94 	bl	c03a871c <configfs_release>
c03a8cc8:	e3a00000 	mov	r0, #0
c03a8ccc:	e89dabf0 	ldm	sp, {r4, r5, r6, r7, r8, r9, fp, sp, pc}
c03a8cd0:	e591200c 	ldr	r2, [r1, #12]
c03a8cd4:	e5922064 	ldr	r2, [r2, #100]	; 0x64
c03a8cd8:	e5928034 	ldr	r8, [r2, #52]	; 0x34
c03a8cdc:	e5c43031 	strb	r3, [r4, #49]	; 0x31
c03a8ce0:	e2887004 	add	r7, r8, #4
c03a8ce4:	e1a00007 	mov	r0, r7
c03a8ce8:	eb1fc5e5 	bl	c0b9a484 <down_read>
c03a8cec:	e5d83020 	ldrb	r3, [r8, #32]
c03a8cf0:	e3530000 	cmp	r3, #0
c03a8cf4:	0a000009 	beq	c03a8d20 <configfs_release_bin_file+0x98>
c03a8cf8:	e1a00007 	mov	r0, r7
c03a8cfc:	ebf7c0a0 	bl	c0198f84 <up_read>
c03a8d00:	e5940034 	ldr	r0, [r4, #52]	; 0x34
c03a8d04:	ebfcc861 	bl	c02dae90 <vfree>
c03a8d08:	e3a03000 	mov	r3, #0
c03a8d0c:	e3a02001 	mov	r2, #1
c03a8d10:	e5843034 	str	r3, [r4, #52]	; 0x34
c03a8d14:	e5843038 	str	r3, [r4, #56]	; 0x38
c03a8d18:	e584202c 	str	r2, [r4, #44]	; 0x2c
c03a8d1c:	eaffffe6 	b	c03a8cbc <configfs_release_bin_file+0x34>
c03a8d20:	e5943048 	ldr	r3, [r4, #72]	; 0x48
c03a8d24:	e5942038 	ldr	r2, [r4, #56]	; 0x38
c03a8d28:	e5941034 	ldr	r1, [r4, #52]	; 0x34
c03a8d2c:	e5933020 	ldr	r3, [r3, #32]
c03a8d30:	e5940040 	ldr	r0, [r4, #64]	; 0x40
c03a8d34:	e12fff33 	blx	r3
c03a8d38:	eaffffee 	b	c03a8cf8 <configfs_release_bin_file+0x70>

c03a8d3c <configfs_read_bin_file>:
c03a8d3c:	e1a0c00d 	mov	ip, sp
