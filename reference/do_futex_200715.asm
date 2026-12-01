
C:\Users\Luggi\Downloads\question\boot_extracted\kernel.bin:     file format binary


Disassembly of section .data:

c01dbdd0 <.data+0x1d3dd0>:
c01dbdd0:	e1a0c00d 	mov	ip, sp
c01dbdd4:	e92ddff0 	push	{r4, r5, r6, r7, r8, r9, sl, fp, ip, lr, pc}
c01dbdd8:	e24cb004 	sub	fp, ip, #4
c01dbddc:	e24dd094 	sub	sp, sp, #148	; 0x94
c01dbde0:	e52de004 	push	{lr}		; (str lr, [sp, #-4]!)
c01dbde4:	ebfcde1f 	bl	0xc0113668
c01dbde8:	e301a208 	movw	sl, #4616	; 0x1208
c01dbdec:	e3110080 	tst	r1, #128	; 0x80
c01dbdf0:	e34ca112 	movt	sl, #49426	; 0xc112
c01dbdf4:	03a0c001 	moveq	ip, #1
c01dbdf8:	e59ae000 	ldr	lr, [sl]
c01dbdfc:	13a0c000 	movne	ip, #0
c01dbe00:	e3110c01 	tst	r1, #256	; 0x100
c01dbe04:	e1a09000 	mov	r9, r0
c01dbe08:	e1a05002 	mov	r5, r2
c01dbe0c:	e3c11d06 	bic	r1, r1, #384	; 0x180
c01dbe10:	e1a0400c 	mov	r4, ip
c01dbe14:	e50be030 	str	lr, [fp, #-48]	; 0xffffffd0
c01dbe18:	e59b6004 	ldr	r6, [fp, #4]
c01dbe1c:	0a000003 	beq	0xc01dbe30
c01dbe20:	e3c10002 	bic	r0, r1, #2
c01dbe24:	e38c4002 	orr	r4, ip, #2
c01dbe28:	e3500009 	cmp	r0, #9
c01dbe2c:	1a000137 	bne	0xc01dc310
c01dbe30:	e2410006 	sub	r0, r1, #6
c01dbe34:	e3500006 	cmp	r0, #6
c01dbe38:	979ff100 	ldrls	pc, [pc, r0, lsl #2]
c01dbe3c:	ea00000b 	b	0xc01dbe70
c01dbe40:	c01dbe5c 	andsgt	fp, sp, ip, asr lr
c01dbe44:	c01dbe5c 	andsgt	fp, sp, ip, asr lr
c01dbe48:	c01dbe5c 	andsgt	fp, sp, ip, asr lr
c01dbe4c:	c01dbe70 	andsgt	fp, sp, r0, ror lr
c01dbe50:	c01dbe70 	andsgt	fp, sp, r0, ror lr
c01dbe54:	c01dbe5c 	andsgt	fp, sp, ip, asr lr
c01dbe58:	c01dbe5c 	andsgt	fp, sp, ip, asr lr
c01dbe5c:	e3012318 	movw	r2, #4888	; 0x1318
c01dbe60:	e34c2112 	movt	r2, #49426	; 0xc112
c01dbe64:	e5922008 	ldr	r2, [r2, #8]
c01dbe68:	e3520000 	cmp	r2, #0
c01dbe6c:	0a000127 	beq	0xc01dc310
c01dbe70:	e351000c 	cmp	r1, #12
c01dbe74:	979ff101 	ldrls	pc, [pc, r1, lsl #2]
c01dbe78:	ea000124 	b	0xc01dc310
c01dbe7c:	c01dbef0 			; <UNDEFINED> instruction: 0xc01dbef0
c01dbe80:	c01dbf14 	andsgt	fp, sp, r4, lsl pc
c01dbe84:	c01dc310 	andsgt	ip, sp, r0, lsl r3
c01dbe88:	c01dbf34 	andsgt	fp, sp, r4, lsr pc
c01dbe8c:	c01dbf60 	andsgt	fp, sp, r0, ror #30
c01dbe90:	c01dbf68 	andsgt	fp, sp, r8, ror #30
c01dbe94:	c01dc0f0 	ldrshgt	ip, [sp], -r0
c01dbe98:	c01dc108 	andsgt	ip, sp, r8, lsl #2
c01dbe9c:	c01dc2c8 	andsgt	ip, sp, r8, asr #5
c01dbea0:	c01dc308 	andsgt	ip, sp, r8, lsl #6
c01dbea4:	c01dc2e0 	andsgt	ip, sp, r0, ror #5
c01dbea8:	c01dc2e8 	andsgt	ip, sp, r8, ror #5
c01dbeac:	c01dbeb0 			; <UNDEFINED> instruction: 0xc01dbeb0
c01dbeb0:	e3a0e001 	mov	lr, #1
c01dbeb4:	e59b3008 	ldr	r3, [fp, #8]
c01dbeb8:	e28bc00c 	add	ip, fp, #12
c01dbebc:	e1a02006 	mov	r2, r6
c01dbec0:	e1a01004 	mov	r1, r4
c01dbec4:	e1a00009 	mov	r0, r9
c01dbec8:	e98d5000 	stmib	sp, {ip, lr}
c01dbecc:	e58d3000 	str	r3, [sp]
c01dbed0:	e1a03005 	mov	r3, r5
c01dbed4:	ebfffcc5 	bl	0xc01db1f0
c01dbed8:	e51b2030 	ldr	r2, [fp, #-48]	; 0xffffffd0
c01dbedc:	e59a3000 	ldr	r3, [sl]
c01dbee0:	e1520003 	cmp	r2, r3
c01dbee4:	1a0002be 	bne	0xc01dc9e4
c01dbee8:	e24bd028 	sub	sp, fp, #40	; 0x28
c01dbeec:	e89daff0 	ldm	sp, {r4, r5, r6, r7, r8, r9, sl, fp, sp, pc}
c01dbef0:	e3e01000 	mvn	r1, #0
c01dbef4:	e1a02001 	mov	r2, r1
c01dbef8:	e58b100c 	str	r1, [fp, #12]
c01dbefc:	e58d2000 	str	r2, [sp]
c01dbf00:	e1a01004 	mov	r1, r4
c01dbf04:	e1a02005 	mov	r2, r5
c01dbf08:	e1a00009 	mov	r0, r9
c01dbf0c:	ebfff636 	bl	0xc01d97ec
c01dbf10:	eafffff0 	b	0xc01dbed8
c01dbf14:	e3e02000 	mvn	r2, #0
c01dbf18:	e1a03002 	mov	r3, r2
c01dbf1c:	e58b200c 	str	r2, [fp, #12]
c01dbf20:	e1a02005 	mov	r2, r5
c01dbf24:	e1a01004 	mov	r1, r4
c01dbf28:	e1a00009 	mov	r0, r9
c01dbf2c:	ebfff5c5 	bl	0xc01d9648
c01dbf30:	eaffffe8 	b	0xc01dbed8
c01dbf34:	e59b3008 	ldr	r3, [fp, #8]
c01dbf38:	e3a0c000 	mov	ip, #0
c01dbf3c:	e1a02006 	mov	r2, r6
c01dbf40:	e1a01004 	mov	r1, r4
c01dbf44:	e1a00009 	mov	r0, r9
c01dbf48:	e58dc008 	str	ip, [sp, #8]
c01dbf4c:	e58d3000 	str	r3, [sp]
c01dbf50:	e1a03005 	mov	r3, r5
c01dbf54:	e58dc004 	str	ip, [sp, #4]
c01dbf58:	ebfffca4 	bl	0xc01db1f0
c01dbf5c:	eaffffdd 	b	0xc01dbed8
c01dbf60:	e3a0e000 	mov	lr, #0
c01dbf64:	eaffffd2 	b	0xc01dbeb4
c01dbf68:	e59b300c 	ldr	r3, [fp, #12]
c01dbf6c:	e1a0100d 	mov	r1, sp
c01dbf70:	e3c17d7f 	bic	r7, r1, #8128	; 0x1fc0
c01dbf74:	e50b5094 	str	r5, [fp, #-148]	; 0xffffff6c
c01dbf78:	e3c7703f 	bic	r7, r7, #63	; 0x3f
c01dbf7c:	e1a02003 	mov	r2, r3
c01dbf80:	e50b307c 	str	r3, [fp, #-124]	; 0xffffff84
c01dbf84:	e3a03001 	mov	r3, #1
c01dbf88:	e0041003 	and	r1, r4, r3
c01dbf8c:	e7ab4652 	sbfx	r4, r2, #12, #12
c01dbf90:	e50b1078 	str	r1, [fp, #-120]	; 0xffffff88
c01dbf94:	e24b102c 	sub	r1, fp, #44	; 0x2c
c01dbf98:	e1a00001 	mov	r0, r1
c01dbf9c:	e7e21e52 	ubfx	r1, r2, #28, #3
c01dbfa0:	e354001f 	cmp	r4, #31
c01dbfa4:	e50b108c 	str	r1, [fp, #-140]	; 0xffffff74
c01dbfa8:	e1a01002 	mov	r1, r2
c01dbfac:	e7e32c52 	ubfx	r2, r2, #24, #4
c01dbfb0:	e50b2098 	str	r2, [fp, #-152]	; 0xffffff68
c01dbfb4:	8204201f 	andhi	r2, r4, #31
c01dbfb8:	91a02004 	movls	r2, r4
c01dbfbc:	e3510000 	cmp	r1, #0
c01dbfc0:	e7ab1051 	sbfx	r1, r1, #0, #12
c01dbfc4:	a1a02004 	movge	r2, r4
c01dbfc8:	b1a02213 	lsllt	r2, r3, r2
c01dbfcc:	e50b109c 	str	r1, [fp, #-156]	; 0xffffff64
c01dbfd0:	e50b2090 	str	r2, [fp, #-144]	; 0xffffff70
c01dbfd4:	e1a01000 	mov	r1, r0
c01dbfd8:	e1e02002 	mvn	r2, r2
c01dbfdc:	e5213044 	str	r3, [r1, #-68]!	; 0xffffffbc
c01dbfe0:	e50b20a4 	str	r2, [fp, #-164]	; 0xffffff5c
c01dbfe4:	e3a03000 	mov	r3, #0
c01dbfe8:	e24b2064 	sub	r2, fp, #100	; 0x64
c01dbfec:	e50b1080 	str	r1, [fp, #-128]	; 0xffffff80
c01dbff0:	e50b2084 	str	r2, [fp, #-132]	; 0xffffff7c
c01dbff4:	e50b106c 	str	r1, [fp, #-108]	; 0xffffff94
c01dbff8:	e50b3064 	str	r3, [fp, #-100]	; 0xffffff9c
c01dbffc:	e50b3060 	str	r3, [fp, #-96]	; 0xffffffa0
c01dc000:	e50b305c 	str	r3, [fp, #-92]	; 0xffffffa4
c01dc004:	e50b3058 	str	r3, [fp, #-88]	; 0xffffffa8
c01dc008:	e50b3054 	str	r3, [fp, #-84]	; 0xffffffac
c01dc00c:	e50b3050 	str	r3, [fp, #-80]	; 0xffffffb0
c01dc010:	e50b304c 	str	r3, [fp, #-76]	; 0xffffffb4
c01dc014:	e50b3048 	str	r3, [fp, #-72]	; 0xffffffb8
c01dc018:	e50b3068 	str	r3, [fp, #-104]	; 0xffffff98
c01dc01c:	e50b40a0 	str	r4, [fp, #-160]	; 0xffffff60
c01dc020:	e51b5084 	ldr	r5, [fp, #-132]	; 0xffffff7c
c01dc024:	e3a03000 	mov	r3, #0
c01dc028:	e51b4078 	ldr	r4, [fp, #-120]	; 0xffffff88
c01dc02c:	e1a00009 	mov	r0, r9
c01dc030:	e1a02005 	mov	r2, r5
c01dc034:	e1a01004 	mov	r1, r4
c01dc038:	ebfff3ce 	bl	0xc01d8f78
c01dc03c:	e2508000 	subs	r8, r0, #0
c01dc040:	1a000130 	bne	0xc01dc508
c01dc044:	e3a03001 	mov	r3, #1
c01dc048:	e24b2054 	sub	r2, fp, #84	; 0x54
c01dc04c:	e1a01004 	mov	r1, r4
c01dc050:	e1a00006 	mov	r0, r6
c01dc054:	ebfff3c7 	bl	0xc01d8f78
c01dc058:	e2508000 	subs	r8, r0, #0
c01dc05c:	1a000127 	bne	0xc01dc500
c01dc060:	e1a00005 	mov	r0, r5
c01dc064:	ebfff133 	bl	0xc01d8538
c01dc068:	e1a04000 	mov	r4, r0
c01dc06c:	e24b0054 	sub	r0, fp, #84	; 0x54
c01dc070:	ebfff130 	bl	0xc01d8538
c01dc074:	e1a05000 	mov	r5, r0
c01dc078:	e2843004 	add	r3, r4, #4
c01dc07c:	e50b3088 	str	r3, [fp, #-136]	; 0xffffff78
c01dc080:	e1540005 	cmp	r4, r5
c01dc084:	9a000139 	bls	0xc01dc570
c01dc088:	e2850004 	add	r0, r5, #4
c01dc08c:	eb270565 	bl	0xc0b9d628
c01dc090:	e51b0088 	ldr	r0, [fp, #-136]	; 0xffffff78
c01dc094:	eb270563 	bl	0xc0b9d628
c01dc098:	e51b307c 	ldr	r3, [fp, #-124]	; 0xffffff84
c01dc09c:	e3530000 	cmp	r3, #0
c01dc0a0:	ba0001fb 	blt	0xc01dc894
c01dc0a4:	e5973008 	ldr	r3, [r7, #8]
c01dc0a8:	e2962004 	adds	r2, r6, #4
c01dc0ac:	30d22003 	sbcscc	r2, r2, r3
c01dc0b0:	33a03000 	movcc	r3, #0
c01dc0b4:	e3530000 	cmp	r3, #0
c01dc0b8:	1a000223 	bne	0xc01dc94c
c01dc0bc:	e597200c 	ldr	r2, [r7, #12]
c01dc0c0:	e59236c8 	ldr	r3, [r2, #1736]	; 0x6c8
c01dc0c4:	e2833001 	add	r3, r3, #1
c01dc0c8:	e58236c8 	str	r3, [r2, #1736]	; 0x6c8
c01dc0cc:	e51b308c 	ldr	r3, [fp, #-140]	; 0xffffff74
c01dc0d0:	e3530004 	cmp	r3, #4
c01dc0d4:	979ff103 	ldrls	pc, [pc, r3, lsl #2]
c01dc0d8:	ea000249 	b	0xc01dca04
c01dc0dc:	c01dc6e8 	andsgt	ip, sp, r8, ror #13
c01dc0e0:	c01dc6a0 	andsgt	ip, sp, r0, lsr #13
c01dc0e4:	c01dc658 	andsgt	ip, sp, r8, asr r6
c01dc0e8:	c01dc610 	andsgt	ip, sp, r0, lsl r6
c01dc0ec:	c01dc58c 	andsgt	ip, sp, ip, lsl #11
c01dc0f0:	e1a02003 	mov	r2, r3
c01dc0f4:	e1a01004 	mov	r1, r4
c01dc0f8:	e1a00009 	mov	r0, r9
c01dc0fc:	e3a03000 	mov	r3, #0
c01dc100:	ebfffb17 	bl	0xc01dad64
c01dc104:	eaffff73 	b	0xc01dbed8
c01dc108:	e1a0300d 	mov	r3, sp
c01dc10c:	e3a02000 	mov	r2, #0
c01dc110:	e3c33d7f 	bic	r3, r3, #8128	; 0x1fc0
c01dc114:	e1a01002 	mov	r1, r2
c01dc118:	e3c3303f 	bic	r3, r3, #63	; 0x3f
c01dc11c:	e593000c 	ldr	r0, [r3, #12]
c01dc120:	e3043317 	movw	r3, #17175	; 0x4317
c01dc124:	e1a05003 	mov	r5, r3
c01dc128:	ebfdfa5e 	bl	0xc015aaa8
c01dc12c:	e1a0300d 	mov	r3, sp
c01dc130:	e50b0078 	str	r0, [fp, #-120]	; 0xffffff88
c01dc134:	e3c37d7f 	bic	r7, r3, #8128	; 0x1fc0
c01dc138:	e2043001 	and	r3, r4, #1
c01dc13c:	e50b307c 	str	r3, [fp, #-124]	; 0xffffff84
c01dc140:	e1a03005 	mov	r3, r5
c01dc144:	e34c311e 	movt	r3, #49438	; 0xc11e
c01dc148:	e3c7703f 	bic	r7, r7, #63	; 0x3f
c01dc14c:	e50b3088 	str	r3, [fp, #-136]	; 0xffffff78
c01dc150:	e3a03000 	mov	r3, #0
c01dc154:	e50b3054 	str	r3, [fp, #-84]	; 0xffffffac
c01dc158:	e50b3050 	str	r3, [fp, #-80]	; 0xffffffb0
c01dc15c:	e50b304c 	str	r3, [fp, #-76]	; 0xffffffb4
c01dc160:	e50b3048 	str	r3, [fp, #-72]	; 0xffffffb8
c01dc164:	e50ba084 	str	sl, [fp, #-132]	; 0xffffff7c
c01dc168:	e5971008 	ldr	r1, [r7, #8]
c01dc16c:	e1a00009 	mov	r0, r9
c01dc170:	ee13cf10 	mrc	15, 0, ip, cr3, cr0, {0}
c01dc174:	e3cc300c 	bic	r3, ip, #12
c01dc178:	e3833004 	orr	r3, r3, #4
c01dc17c:	e2411001 	sub	r1, r1, #1
c01dc180:	ee033f10 	mcr	15, 0, r3, cr3, cr0, {0}
c01dc184:	f57ff06f 	isb	sy
c01dc188:	eb2669b1 	bl	0xc0b76854
c01dc18c:	ee03cf10 	mcr	15, 0, ip, cr3, cr0, {0}
c01dc190:	f57ff06f 	isb	sy
c01dc194:	e3500000 	cmp	r0, #0
c01dc198:	e1a06002 	mov	r6, r2
c01dc19c:	1a0001d7 	bne	0xc01dc900
c01dc1a0:	e3c23103 	bic	r3, r2, #-1073741824	; 0xc0000000
c01dc1a4:	e51b2078 	ldr	r2, [fp, #-120]	; 0xffffff88
c01dc1a8:	e1520003 	cmp	r2, r3
c01dc1ac:	1a0001d6 	bne	0xc01dc90c
c01dc1b0:	e3a03001 	mov	r3, #1
c01dc1b4:	e24b2054 	sub	r2, fp, #84	; 0x54
c01dc1b8:	e51b107c 	ldr	r1, [fp, #-124]	; 0xffffff84
c01dc1bc:	e1a00009 	mov	r0, r9
c01dc1c0:	ebfff36c 	bl	0xc01d8f78
c01dc1c4:	e2504000 	subs	r4, r0, #0
c01dc1c8:	1a0001d2 	bne	0xc01dc918
c01dc1cc:	e24b0054 	sub	r0, fp, #84	; 0x54
c01dc1d0:	ebfff0d8 	bl	0xc01d8538
c01dc1d4:	e2808004 	add	r8, r0, #4
c01dc1d8:	e1a05000 	mov	r5, r0
c01dc1dc:	e1a00008 	mov	r0, r8
c01dc1e0:	eb270510 	bl	0xc0b9d628
c01dc1e4:	e24b1054 	sub	r1, fp, #84	; 0x54
c01dc1e8:	e1a00005 	mov	r0, r5
c01dc1ec:	ebfff0f6 	bl	0xc01d85cc
c01dc1f0:	e2503000 	subs	r3, r0, #0
c01dc1f4:	0a00017d 	beq	0xc01dc7f0
c01dc1f8:	e5935030 	ldr	r5, [r3, #48]	; 0x30
c01dc1fc:	e3550000 	cmp	r5, #0
c01dc200:	0a0001b9 	beq	0xc01dc8ec
c01dc204:	e5952018 	ldr	r2, [r5, #24]
c01dc208:	e597300c 	ldr	r3, [r7, #12]
c01dc20c:	e1520003 	cmp	r2, r3
c01dc210:	1a0001b5 	bne	0xc01dc8ec
c01dc214:	e1a00005 	mov	r0, r5
c01dc218:	e285a008 	add	sl, r5, #8
c01dc21c:	ebfff624 	bl	0xc01d9ab4
c01dc220:	e1a0000a 	mov	r0, sl
c01dc224:	eb270532 	bl	0xc0b9d6f4
c01dc228:	e1a00008 	mov	r0, r8
c01dc22c:	e24b802c 	sub	r8, fp, #44	; 0x2c
c01dc230:	eb2705b9 	bl	0xc0b9d91c
c01dc234:	e3a03001 	mov	r3, #1
c01dc238:	e1a0000a 	mov	r0, sl
c01dc23c:	e5283038 	str	r3, [r8, #-56]!	; 0xffffffc8
c01dc240:	e50b405c 	str	r4, [fp, #-92]	; 0xffffffa4
c01dc244:	e50b8060 	str	r8, [fp, #-96]	; 0xffffffa0
c01dc248:	ebfef9ba 	bl	0xc019a938
c01dc24c:	e2503000 	subs	r3, r0, #0
c01dc250:	e50b3080 	str	r3, [fp, #-128]	; 0xffffff80
c01dc254:	0a00015c 	beq	0xc01dc7cc
c01dc258:	e1a02004 	mov	r2, r4
c01dc25c:	e1a01004 	mov	r1, r4
c01dc260:	ebfdfa10 	bl	0xc015aaa8
c01dc264:	e1a02006 	mov	r2, r6
c01dc268:	e3803102 	orr	r3, r0, #-2147483648	; 0x80000000
c01dc26c:	e1a01009 	mov	r1, r9
c01dc270:	e24b0070 	sub	r0, fp, #112	; 0x70
c01dc274:	ebfff0f9 	bl	0xc01d8660
c01dc278:	e2504000 	subs	r4, r0, #0
c01dc27c:	1a000006 	bne	0xc01dc29c
c01dc280:	e51b3070 	ldr	r3, [fp, #-112]	; 0xffffff90
c01dc284:	e1560003 	cmp	r6, r3
c01dc288:	0a0000a0 	beq	0xc01dc510
c01dc28c:	e3c33103 	bic	r3, r3, #-1073741824	; 0xc0000000
c01dc290:	e1560003 	cmp	r6, r3
c01dc294:	03e0400a 	mvneq	r4, #10
c01dc298:	13e04015 	mvnne	r4, #21
c01dc29c:	e1a0000a 	mov	r0, sl
c01dc2a0:	eb2705ce 	bl	0xc0b9d9e0
c01dc2a4:	e1a00005 	mov	r0, r5
c01dc2a8:	ebfff705 	bl	0xc01d9ec4
c01dc2ac:	e374000e 	cmn	r4, #14
c01dc2b0:	0a000018 	beq	0xc01dc318
c01dc2b4:	e374000b 	cmn	r4, #11
c01dc2b8:	1a000199 	bne	0xc01dc924
c01dc2bc:	e24b0054 	sub	r0, fp, #84	; 0x54
c01dc2c0:	ebfff454 	bl	0xc01d9418
c01dc2c4:	eaffffa7 	b	0xc01dc168
c01dc2c8:	e1a01004 	mov	r1, r4
c01dc2cc:	e1a00009 	mov	r0, r9
c01dc2d0:	e3a03001 	mov	r3, #1
c01dc2d4:	e3a02000 	mov	r2, #0
c01dc2d8:	ebfffaa1 	bl	0xc01dad64
c01dc2dc:	eafffefd 	b	0xc01dbed8
c01dc2e0:	e59b300c 	ldr	r3, [fp, #12]
c01dc2e4:	eaffff0d 	b	0xc01dbf20
c01dc2e8:	e3e0c000 	mvn	ip, #0
c01dc2ec:	e58d6000 	str	r6, [sp]
c01dc2f0:	e1a02005 	mov	r2, r5
c01dc2f4:	e1a01004 	mov	r1, r4
c01dc2f8:	e1a00009 	mov	r0, r9
c01dc2fc:	e58bc00c 	str	ip, [fp, #12]
c01dc300:	ebfff86e 	bl	0xc01da4c0
c01dc304:	eafffef3 	b	0xc01dbed8
c01dc308:	e59b200c 	ldr	r2, [fp, #12]
c01dc30c:	eafffefa 	b	0xc01dbefc
c01dc310:	e3e00025 	mvn	r0, #37	; 0x25
c01dc314:	eafffeef 	b	0xc01dbed8
c01dc318:	e24b0054 	sub	r0, fp, #84	; 0x54
c01dc31c:	ebfff43d 	bl	0xc01d9418
c01dc320:	e1a00009 	mov	r0, r9
c01dc324:	ebfff11f 	bl	0xc01d87a8
c01dc328:	e3500000 	cmp	r0, #0
c01dc32c:	0affff8d 	beq	0xc01dc168
c01dc330:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc334:	eafffee7 	b	0xc01dbed8
c01dc338:	e51b309c 	ldr	r3, [fp, #-156]	; 0xffffff64
c01dc33c:	e50b5090 	str	r5, [fp, #-144]	; 0xffffff70
c01dc340:	e51b5094 	ldr	r5, [fp, #-148]	; 0xffffff6c
c01dc344:	e15c0003 	cmp	ip, r3
c01dc348:	e50b408c 	str	r4, [fp, #-140]	; 0xffffff74
c01dc34c:	b3a04000 	movlt	r4, #0
c01dc350:	a3a04001 	movge	r4, #1
c01dc354:	e51b708c 	ldr	r7, [fp, #-140]	; 0xffffff74
c01dc358:	e5b7c008 	ldr	ip, [r7, #8]!
c01dc35c:	e59c6000 	ldr	r6, [ip]
c01dc360:	e157000c 	cmp	r7, ip
c01dc364:	e24c100c 	sub	r1, ip, #12
c01dc368:	03a08000 	moveq	r8, #0
c01dc36c:	e246600c 	sub	r6, r6, #12
c01dc370:	0a000026 	beq	0xc01dc410
c01dc374:	e51b3080 	ldr	r3, [fp, #-128]	; 0xffffff80
c01dc378:	e1a09004 	mov	r9, r4
c01dc37c:	e50b5078 	str	r5, [fp, #-120]	; 0xffffff88
c01dc380:	e50b307c 	str	r3, [fp, #-124]	; 0xffffff84
c01dc384:	ea000005 	b	0xc01dc3a0
c01dc388:	e286200c 	add	r2, r6, #12
c01dc38c:	e596300c 	ldr	r3, [r6, #12]
c01dc390:	e1570002 	cmp	r7, r2
c01dc394:	e1a01006 	mov	r1, r6
c01dc398:	e243600c 	sub	r6, r3, #12
c01dc39c:	0a00001a 	beq	0xc01dc40c
c01dc3a0:	e3710020 	cmn	r1, #32
c01dc3a4:	0afffff7 	beq	0xc01dc388
c01dc3a8:	e5912028 	ldr	r2, [r1, #40]	; 0x28
c01dc3ac:	e51b305c 	ldr	r3, [fp, #-92]	; 0xffffffa4
c01dc3b0:	e1520003 	cmp	r2, r3
c01dc3b4:	1afffff3 	bne	0xc01dc388
c01dc3b8:	e14b26d4 	ldrd	r2, [fp, #-100]	; 0xffffff9c
c01dc3bc:	e1c142d0 	ldrd	r4, [r1, #32]
c01dc3c0:	e1550003 	cmp	r5, r3
c01dc3c4:	01540002 	cmpeq	r4, r2
c01dc3c8:	1affffee 	bne	0xc01dc388
c01dc3cc:	e591202c 	ldr	r2, [r1, #44]	; 0x2c
c01dc3d0:	e51b3058 	ldr	r3, [fp, #-88]	; 0xffffffa8
c01dc3d4:	e1520003 	cmp	r2, r3
c01dc3d8:	1affffea 	bne	0xc01dc388
c01dc3dc:	e5913030 	ldr	r3, [r1, #48]	; 0x30
c01dc3e0:	e3530000 	cmp	r3, #0
c01dc3e4:	1a00013e 	bne	0xc01dc8e4
c01dc3e8:	e5913034 	ldr	r3, [r1, #52]	; 0x34
c01dc3ec:	e3530000 	cmp	r3, #0
c01dc3f0:	1a00013b 	bne	0xc01dc8e4
c01dc3f4:	e51b007c 	ldr	r0, [fp, #-124]	; 0xffffff84
c01dc3f8:	e2888001 	add	r8, r8, #1
c01dc3fc:	ebfff12c 	bl	0xc01d88b4
c01dc400:	e51b3078 	ldr	r3, [fp, #-120]	; 0xffffff88
c01dc404:	e1530008 	cmp	r3, r8
c01dc408:	caffffde 	bgt	0xc01dc388
c01dc40c:	e1a04009 	mov	r4, r9
c01dc410:	e3540000 	cmp	r4, #0
c01dc414:	0a00002d 	beq	0xc01dc4d0
c01dc418:	e51b6090 	ldr	r6, [fp, #-144]	; 0xffffff70
c01dc41c:	e3a05000 	mov	r5, #0
c01dc420:	e5b6c008 	ldr	ip, [r6, #8]!
c01dc424:	e59c4000 	ldr	r4, [ip]
c01dc428:	e156000c 	cmp	r6, ip
c01dc42c:	e24c100c 	sub	r1, ip, #12
c01dc430:	e244400c 	sub	r4, r4, #12
c01dc434:	0a000024 	beq	0xc01dc4cc
c01dc438:	e50b8078 	str	r8, [fp, #-120]	; 0xffffff88
c01dc43c:	e51b7080 	ldr	r7, [fp, #-128]	; 0xffffff80
c01dc440:	ea000005 	b	0xc01dc45c
c01dc444:	e284200c 	add	r2, r4, #12
c01dc448:	e594300c 	ldr	r3, [r4, #12]
c01dc44c:	e1560002 	cmp	r6, r2
c01dc450:	e1a01004 	mov	r1, r4
c01dc454:	e243400c 	sub	r4, r3, #12
c01dc458:	0a00001a 	beq	0xc01dc4c8
c01dc45c:	e3710020 	cmn	r1, #32
c01dc460:	0afffff7 	beq	0xc01dc444
c01dc464:	e5912028 	ldr	r2, [r1, #40]	; 0x28
c01dc468:	e51b304c 	ldr	r3, [fp, #-76]	; 0xffffffb4
c01dc46c:	e1520003 	cmp	r2, r3
c01dc470:	1afffff3 	bne	0xc01dc444
c01dc474:	e14b25d4 	ldrd	r2, [fp, #-84]	; 0xffffffac
c01dc478:	e1c182d0 	ldrd	r8, [r1, #32]
c01dc47c:	e1590003 	cmp	r9, r3
c01dc480:	01580002 	cmpeq	r8, r2
c01dc484:	1affffee 	bne	0xc01dc444
c01dc488:	e591202c 	ldr	r2, [r1, #44]	; 0x2c
c01dc48c:	e51b3048 	ldr	r3, [fp, #-72]	; 0xffffffb8
c01dc490:	e1520003 	cmp	r2, r3
c01dc494:	1affffea 	bne	0xc01dc444
c01dc498:	e5913030 	ldr	r3, [r1, #48]	; 0x30
c01dc49c:	e3530000 	cmp	r3, #0
c01dc4a0:	1a00010f 	bne	0xc01dc8e4
c01dc4a4:	e5913034 	ldr	r3, [r1, #52]	; 0x34
c01dc4a8:	e3530000 	cmp	r3, #0
c01dc4ac:	1a00010c 	bne	0xc01dc8e4
c01dc4b0:	e1a00007 	mov	r0, r7
c01dc4b4:	e2855001 	add	r5, r5, #1
c01dc4b8:	ebfff0fd 	bl	0xc01d88b4
c01dc4bc:	e59b3008 	ldr	r3, [fp, #8]
c01dc4c0:	e1530005 	cmp	r3, r5
c01dc4c4:	caffffde 	bgt	0xc01dc444
c01dc4c8:	e51b8078 	ldr	r8, [fp, #-120]	; 0xffffff88
c01dc4cc:	e0888005 	add	r8, r8, r5
c01dc4d0:	e51b0088 	ldr	r0, [fp, #-136]	; 0xffffff78
c01dc4d4:	eb270510 	bl	0xc0b9d91c
c01dc4d8:	e51b208c 	ldr	r2, [fp, #-140]	; 0xffffff74
c01dc4dc:	e51b3090 	ldr	r3, [fp, #-144]	; 0xffffff70
c01dc4e0:	e1520003 	cmp	r2, r3
c01dc4e4:	0a000001 	beq	0xc01dc4f0
c01dc4e8:	e2830004 	add	r0, r3, #4
c01dc4ec:	eb27050a 	bl	0xc0b9d91c
c01dc4f0:	e51b0080 	ldr	r0, [fp, #-128]	; 0xffffff80
c01dc4f4:	ebfe42e9 	bl	0xc016d0a0
c01dc4f8:	e24b0054 	sub	r0, fp, #84	; 0x54
c01dc4fc:	ebfff3c5 	bl	0xc01d9418
c01dc500:	e51b0084 	ldr	r0, [fp, #-132]	; 0xffffff7c
c01dc504:	ebfff3c3 	bl	0xc01d9418
c01dc508:	e1a00008 	mov	r0, r8
c01dc50c:	eafffe71 	b	0xc01dbed8
c01dc510:	e1a0700a 	mov	r7, sl
c01dc514:	e1a06008 	mov	r6, r8
c01dc518:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc51c:	e1a00005 	mov	r0, r5
c01dc520:	e50b8084 	str	r8, [fp, #-132]	; 0xffffff7c
c01dc524:	e51b8080 	ldr	r8, [fp, #-128]	; 0xffffff80
c01dc528:	e1a01008 	mov	r1, r8
c01dc52c:	ebfff114 	bl	0xc01d8984
c01dc530:	e1a01006 	mov	r1, r6
c01dc534:	e1a00007 	mov	r0, r7
c01dc538:	eb26f9f2 	bl	0xc0b9ad08
c01dc53c:	e1a06000 	mov	r6, r0
c01dc540:	e1a00007 	mov	r0, r7
c01dc544:	eb270525 	bl	0xc0b9d9e0
c01dc548:	e3560000 	cmp	r6, #0
c01dc54c:	0a000129 	beq	0xc01dc9f8
c01dc550:	e51b0084 	ldr	r0, [fp, #-132]	; 0xffffff7c
c01dc554:	ebfef898 	bl	0xc019a7bc
c01dc558:	e1a00005 	mov	r0, r5
c01dc55c:	ebfff658 	bl	0xc01d9ec4
c01dc560:	e24b0054 	sub	r0, fp, #84	; 0x54
c01dc564:	ebfff3ab 	bl	0xc01d9418
c01dc568:	e1a00004 	mov	r0, r4
c01dc56c:	eafffe59 	b	0xc01dbed8
c01dc570:	e51b0088 	ldr	r0, [fp, #-136]	; 0xffffff78
c01dc574:	eb27042b 	bl	0xc0b9d628
c01dc578:	e1540005 	cmp	r4, r5
c01dc57c:	2afffec5 	bcs	0xc01dc098
c01dc580:	e2850004 	add	r0, r5, #4
c01dc584:	eb270427 	bl	0xc0b9d628
c01dc588:	eafffec2 	b	0xc01dc098
c01dc58c:	f57ff05b 	dmb	ish
c01dc590:	f596f000 	pldw	[r6]
c01dc594:	ee131f10 	mrc	15, 0, r1, cr3, cr0, {0}
c01dc598:	e3c1300c 	bic	r3, r1, #12
c01dc59c:	e3833004 	orr	r3, r3, #4
c01dc5a0:	ee033f10 	mcr	15, 0, r3, cr3, cr0, {0}
c01dc5a4:	f57ff06f 	isb	sy
c01dc5a8:	e3e0200d 	mvn	r2, #13
c01dc5ac:	e51be090 	ldr	lr, [fp, #-144]	; 0xffffff70
c01dc5b0:	e196cf9f 	ldrex	r12, [r6]
c01dc5b4:	e02c300e 	eor	r3, ip, lr
c01dc5b8:	e1860f93 	strex	r0, r3, [r6]
c01dc5bc:	e3300000 	teq	r0, #0
c01dc5c0:	1afffffa 	bne	0xc01dc5b0
c01dc5c4:	e3a03000 	mov	r3, #0
c01dc5c8:	ee031f10 	mcr	15, 0, r1, cr3, cr0, {0}
c01dc5cc:	f57ff06f 	isb	sy
c01dc5d0:	e597100c 	ldr	r1, [r7, #12]
c01dc5d4:	e3530000 	cmp	r3, #0
c01dc5d8:	e59126c8 	ldr	r2, [r1, #1736]	; 0x6c8
c01dc5dc:	e2422001 	sub	r2, r2, #1
c01dc5e0:	e58126c8 	str	r2, [r1, #1736]	; 0x6c8
c01dc5e4:	1a00009a 	bne	0xc01dc854
c01dc5e8:	e51b3098 	ldr	r3, [fp, #-152]	; 0xffffff68
c01dc5ec:	e3530005 	cmp	r3, #5
c01dc5f0:	979ff103 	ldrls	pc, [pc, r3, lsl #2]
c01dc5f4:	ea0000fb 	b	0xc01dc9e8
c01dc5f8:	c01dc7ac 	andsgt	ip, sp, ip, lsr #15
c01dc5fc:	c01dc790 	mulsgt	sp, r0, r7
c01dc600:	c01dc770 	andsgt	ip, sp, r0, ror r7
c01dc604:	c01dc750 	andsgt	ip, sp, r0, asr r7
c01dc608:	c01dc730 	andsgt	ip, sp, r0, lsr r7
c01dc60c:	c01dc338 	andsgt	ip, sp, r8, lsr r3
c01dc610:	f57ff05b 	dmb	ish
c01dc614:	f596f000 	pldw	[r6]
c01dc618:	ee131f10 	mrc	15, 0, r1, cr3, cr0, {0}
c01dc61c:	e3c1300c 	bic	r3, r1, #12
c01dc620:	e3833004 	orr	r3, r3, #4
c01dc624:	ee033f10 	mcr	15, 0, r3, cr3, cr0, {0}
c01dc628:	f57ff06f 	isb	sy
c01dc62c:	e3e0200d 	mvn	r2, #13
c01dc630:	e51be0a4 	ldr	lr, [fp, #-164]	; 0xffffff5c
c01dc634:	e196cf9f 	ldrex	r12, [r6]
c01dc638:	e00c300e 	and	r3, ip, lr
c01dc63c:	e1860f93 	strex	r0, r3, [r6]
c01dc640:	e3300000 	teq	r0, #0
c01dc644:	1afffffa 	bne	0xc01dc634
c01dc648:	e3a03000 	mov	r3, #0
c01dc64c:	ee031f10 	mcr	15, 0, r1, cr3, cr0, {0}
c01dc650:	f57ff06f 	isb	sy
c01dc654:	eaffffdd 	b	0xc01dc5d0
c01dc658:	f57ff05b 	dmb	ish
c01dc65c:	f596f000 	pldw	[r6]
c01dc660:	ee131f10 	mrc	15, 0, r1, cr3, cr0, {0}
c01dc664:	e3c1300c 	bic	r3, r1, #12
c01dc668:	e3833004 	orr	r3, r3, #4
c01dc66c:	ee033f10 	mcr	15, 0, r3, cr3, cr0, {0}
c01dc670:	f57ff06f 	isb	sy
c01dc674:	e3e0200d 	mvn	r2, #13
c01dc678:	e51be090 	ldr	lr, [fp, #-144]	; 0xffffff70
c01dc67c:	e196cf9f 	ldrex	r12, [r6]
c01dc680:	e18c300e 	orr	r3, ip, lr
c01dc684:	e1860f93 	strex	r0, r3, [r6]
c01dc688:	e3300000 	teq	r0, #0
c01dc68c:	1afffffa 	bne	0xc01dc67c
c01dc690:	e3a03000 	mov	r3, #0
c01dc694:	ee031f10 	mcr	15, 0, r1, cr3, cr0, {0}
c01dc698:	f57ff06f 	isb	sy
c01dc69c:	eaffffcb 	b	0xc01dc5d0
c01dc6a0:	f57ff05b 	dmb	ish
c01dc6a4:	f596f000 	pldw	[r6]
c01dc6a8:	ee131f10 	mrc	15, 0, r1, cr3, cr0, {0}
c01dc6ac:	e3c1300c 	bic	r3, r1, #12
c01dc6b0:	e3833004 	orr	r3, r3, #4
c01dc6b4:	ee033f10 	mcr	15, 0, r3, cr3, cr0, {0}
c01dc6b8:	f57ff06f 	isb	sy
c01dc6bc:	e3e0200d 	mvn	r2, #13
c01dc6c0:	e51be090 	ldr	lr, [fp, #-144]	; 0xffffff70
c01dc6c4:	e196cf9f 	ldrex	r12, [r6]
c01dc6c8:	e08c300e 	add	r3, ip, lr
c01dc6cc:	e1860f93 	strex	r0, r3, [r6]
c01dc6d0:	e3300000 	teq	r0, #0
c01dc6d4:	1afffffa 	bne	0xc01dc6c4
c01dc6d8:	e3a03000 	mov	r3, #0
c01dc6dc:	ee031f10 	mcr	15, 0, r1, cr3, cr0, {0}
c01dc6e0:	f57ff06f 	isb	sy
c01dc6e4:	eaffffb9 	b	0xc01dc5d0
c01dc6e8:	f57ff05b 	dmb	ish
c01dc6ec:	f596f000 	pldw	[r6]
c01dc6f0:	ee131f10 	mrc	15, 0, r1, cr3, cr0, {0}
c01dc6f4:	e3c1300c 	bic	r3, r1, #12
c01dc6f8:	e3833004 	orr	r3, r3, #4
c01dc6fc:	ee033f10 	mcr	15, 0, r3, cr3, cr0, {0}
c01dc700:	f57ff06f 	isb	sy
c01dc704:	e3e0200d 	mvn	r2, #13
c01dc708:	e51be090 	ldr	lr, [fp, #-144]	; 0xffffff70
c01dc70c:	e196cf9f 	ldrex	r12, [r6]
c01dc710:	e1a0300e 	mov	r3, lr
c01dc714:	e1860f93 	strex	r0, r3, [r6]
c01dc718:	e3300000 	teq	r0, #0
c01dc71c:	1afffffa 	bne	0xc01dc70c
c01dc720:	e3a03000 	mov	r3, #0
c01dc724:	ee031f10 	mcr	15, 0, r1, cr3, cr0, {0}
c01dc728:	f57ff06f 	isb	sy
c01dc72c:	eaffffa7 	b	0xc01dc5d0
c01dc730:	e51b309c 	ldr	r3, [fp, #-156]	; 0xffffff64
c01dc734:	e50b408c 	str	r4, [fp, #-140]	; 0xffffff74
c01dc738:	e50b5090 	str	r5, [fp, #-144]	; 0xffffff70
c01dc73c:	e15c0003 	cmp	ip, r3
c01dc740:	e51b5094 	ldr	r5, [fp, #-148]	; 0xffffff6c
c01dc744:	d3a04000 	movle	r4, #0
c01dc748:	c3a04001 	movgt	r4, #1
c01dc74c:	eaffff00 	b	0xc01dc354
c01dc750:	e51b309c 	ldr	r3, [fp, #-156]	; 0xffffff64
c01dc754:	e50b408c 	str	r4, [fp, #-140]	; 0xffffff74
c01dc758:	e50b5090 	str	r5, [fp, #-144]	; 0xffffff70
c01dc75c:	e15c0003 	cmp	ip, r3
c01dc760:	e51b5094 	ldr	r5, [fp, #-148]	; 0xffffff6c
c01dc764:	c3a04000 	movgt	r4, #0
c01dc768:	d3a04001 	movle	r4, #1
c01dc76c:	eafffef8 	b	0xc01dc354
c01dc770:	e51b309c 	ldr	r3, [fp, #-156]	; 0xffffff64
c01dc774:	e50b408c 	str	r4, [fp, #-140]	; 0xffffff74
c01dc778:	e50b5090 	str	r5, [fp, #-144]	; 0xffffff70
c01dc77c:	e15c0003 	cmp	ip, r3
c01dc780:	e51b5094 	ldr	r5, [fp, #-148]	; 0xffffff6c
c01dc784:	a3a04000 	movge	r4, #0
c01dc788:	b3a04001 	movlt	r4, #1
c01dc78c:	eafffef0 	b	0xc01dc354
c01dc790:	e51b309c 	ldr	r3, [fp, #-156]	; 0xffffff64
c01dc794:	e50b408c 	str	r4, [fp, #-140]	; 0xffffff74
c01dc798:	e50b5090 	str	r5, [fp, #-144]	; 0xffffff70
c01dc79c:	e05c4003 	subs	r4, ip, r3
c01dc7a0:	e51b5094 	ldr	r5, [fp, #-148]	; 0xffffff6c
c01dc7a4:	13a04001 	movne	r4, #1
c01dc7a8:	eafffee9 	b	0xc01dc354
c01dc7ac:	e51b309c 	ldr	r3, [fp, #-156]	; 0xffffff64
c01dc7b0:	e50b408c 	str	r4, [fp, #-140]	; 0xffffff74
c01dc7b4:	e50b5090 	str	r5, [fp, #-144]	; 0xffffff70
c01dc7b8:	e063400c 	rsb	r4, r3, ip
c01dc7bc:	e51b5094 	ldr	r5, [fp, #-148]	; 0xffffff6c
c01dc7c0:	e16f4f14 	clz	r4, r4
c01dc7c4:	e1a042a4 	lsr	r4, r4, #5
c01dc7c8:	eafffee1 	b	0xc01dc354
c01dc7cc:	e51b3088 	ldr	r3, [fp, #-136]	; 0xffffff78
c01dc7d0:	e5d33009 	ldrb	r3, [r3, #9]
c01dc7d4:	e3530000 	cmp	r3, #0
c01dc7d8:	0a000053 	beq	0xc01dc92c
c01dc7dc:	e1a0000a 	mov	r0, sl
c01dc7e0:	eb27047e 	bl	0xc0b9d9e0
c01dc7e4:	e1a00005 	mov	r0, r5
c01dc7e8:	ebfff5b5 	bl	0xc01d9ec4
c01dc7ec:	eafffeb2 	b	0xc01dc2bc
c01dc7f0:	e1a02006 	mov	r2, r6
c01dc7f4:	e1a01009 	mov	r1, r9
c01dc7f8:	e24b0074 	sub	r0, fp, #116	; 0x74
c01dc7fc:	ebffef97 	bl	0xc01d8660
c01dc800:	e2504000 	subs	r4, r0, #0
c01dc804:	0a000071 	beq	0xc01dc9d0
c01dc808:	e1a00008 	mov	r0, r8
c01dc80c:	eb270442 	bl	0xc0b9d91c
c01dc810:	e374000e 	cmn	r4, #14
c01dc814:	0afffebf 	beq	0xc01dc318
c01dc818:	e374000b 	cmn	r4, #11
c01dc81c:	0afffea6 	beq	0xc01dc2bc
c01dc820:	e3043317 	movw	r3, #17175	; 0x4317
c01dc824:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc828:	e34c311e 	movt	r3, #49438	; 0xc11e
c01dc82c:	e5d3200a 	ldrb	r2, [r3, #10]
c01dc830:	e3520000 	cmp	r2, #0
c01dc834:	1affff49 	bne	0xc01dc560
c01dc838:	e3000814 	movw	r0, #2068	; 0x814
c01dc83c:	e3a02001 	mov	r2, #1
c01dc840:	e34c00e5 	movt	r0, #49381	; 0xc0e5
c01dc844:	e3001c77 	movw	r1, #3191	; 0xc77
c01dc848:	e5c3200a 	strb	r2, [r3, #10]
c01dc84c:	ebfd6fc6 	bl	0xc013876c
c01dc850:	eaffff42 	b	0xc01dc560
c01dc854:	ba00006d 	blt	0xc01dca10
c01dc858:	e1a07004 	mov	r7, r4
c01dc85c:	e50b5090 	str	r5, [fp, #-144]	; 0xffffff70
c01dc860:	e5b7c008 	ldr	ip, [r7, #8]!
c01dc864:	e50b408c 	str	r4, [fp, #-140]	; 0xffffff74
c01dc868:	e51b5094 	ldr	r5, [fp, #-148]	; 0xffffff6c
c01dc86c:	e59c6000 	ldr	r6, [ip]
c01dc870:	e157000c 	cmp	r7, ip
c01dc874:	e24c100c 	sub	r1, ip, #12
c01dc878:	e246600c 	sub	r6, r6, #12
c01dc87c:	0afffee5 	beq	0xc01dc418
c01dc880:	e1a09003 	mov	r9, r3
c01dc884:	e51b3080 	ldr	r3, [fp, #-128]	; 0xffffff80
c01dc888:	e50b5078 	str	r5, [fp, #-120]	; 0xffffff88
c01dc88c:	e50b307c 	str	r3, [fp, #-124]	; 0xffffff84
c01dc890:	eafffec2 	b	0xc01dc3a0
c01dc894:	e51b30a0 	ldr	r3, [fp, #-160]	; 0xffffff60
c01dc898:	e353001f 	cmp	r3, #31
c01dc89c:	9afffe00 	bls	0xc01dc0a4
c01dc8a0:	e3061a88 	movw	r1, #27272	; 0x6a88
c01dc8a4:	e30e0e54 	movw	r0, #61012	; 0xee54
c01dc8a8:	e34c10c0 	movt	r1, #49344	; 0xc0c0
c01dc8ac:	e34c0113 	movt	r0, #49427	; 0xc113
c01dc8b0:	eb269536 	bl	0xc0b81d90
c01dc8b4:	e3500000 	cmp	r0, #0
c01dc8b8:	0afffdf9 	beq	0xc01dc0a4
c01dc8bc:	e597200c 	ldr	r2, [r7, #12]
c01dc8c0:	e3a01010 	mov	r1, #16
c01dc8c4:	e24b0040 	sub	r0, fp, #64	; 0x40
c01dc8c8:	eb04ed22 	bl	0xc0317d58
c01dc8cc:	e1a01000 	mov	r1, r0
c01dc8d0:	e3000840 	movw	r0, #2112	; 0x840
c01dc8d4:	e51b20a0 	ldr	r2, [fp, #-160]	; 0xffffff60
c01dc8d8:	e34c00e5 	movt	r0, #49381	; 0xc0e5
c01dc8dc:	eb26cc7f 	bl	0xc0b8fae0
c01dc8e0:	eafffdef 	b	0xc01dc0a4
c01dc8e4:	e3e08015 	mvn	r8, #21
c01dc8e8:	eafffef8 	b	0xc01dc4d0
c01dc8ec:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc8f0:	e3e04015 	mvn	r4, #21
c01dc8f4:	e1a00008 	mov	r0, r8
c01dc8f8:	eb270407 	bl	0xc0b9d91c
c01dc8fc:	eaffff17 	b	0xc01dc560
c01dc900:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc904:	e3e0000d 	mvn	r0, #13
c01dc908:	eafffd72 	b	0xc01dbed8
c01dc90c:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc910:	e3e00000 	mvn	r0, #0
c01dc914:	eafffd6f 	b	0xc01dbed8
c01dc918:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc91c:	e1a00004 	mov	r0, r4
c01dc920:	eafffd6c 	b	0xc01dbed8
c01dc924:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc928:	eaffff0c 	b	0xc01dc560
c01dc92c:	e51b2088 	ldr	r2, [fp, #-136]	; 0xffffff78
c01dc930:	e3000814 	movw	r0, #2068	; 0x814
c01dc934:	e3a03001 	mov	r3, #1
c01dc938:	e300162b 	movw	r1, #1579	; 0x62b
c01dc93c:	e34c00e5 	movt	r0, #49381	; 0xc0e5
c01dc940:	e5c23009 	strb	r3, [r2, #9]
c01dc944:	ebfd6f88 	bl	0xc013876c
c01dc948:	eaffffa3 	b	0xc01dc7dc
c01dc94c:	e3a03000 	mov	r3, #0
c01dc950:	e50b30ac 	str	r3, [fp, #-172]	; 0xffffff54
c01dc954:	e3e0300d 	mvn	r3, #13
c01dc958:	e51b0088 	ldr	r0, [fp, #-136]	; 0xffffff78
c01dc95c:	e50b30a8 	str	r3, [fp, #-168]	; 0xffffff58
c01dc960:	eb2703ed 	bl	0xc0b9d91c
c01dc964:	e1540005 	cmp	r4, r5
c01dc968:	e51b30a8 	ldr	r3, [fp, #-168]	; 0xffffff58
c01dc96c:	0a000002 	beq	0xc01dc97c
c01dc970:	e2850004 	add	r0, r5, #4
c01dc974:	eb2703e8 	bl	0xc0b9d91c
c01dc978:	e51b30a8 	ldr	r3, [fp, #-168]	; 0xffffff58
c01dc97c:	e51b20ac 	ldr	r2, [fp, #-172]	; 0xffffff54
c01dc980:	e3520000 	cmp	r2, #0
c01dc984:	1a00000f 	bne	0xc01dc9c8
c01dc988:	e373000e 	cmn	r3, #14
c01dc98c:	0a000007 	beq	0xc01dc9b0
c01dc990:	e51b3078 	ldr	r3, [fp, #-120]	; 0xffffff88
c01dc994:	e3530000 	cmp	r3, #0
c01dc998:	0afffdb8 	beq	0xc01dc080
c01dc99c:	e24b0054 	sub	r0, fp, #84	; 0x54
c01dc9a0:	ebfff29c 	bl	0xc01d9418
c01dc9a4:	e51b0084 	ldr	r0, [fp, #-132]	; 0xffffff7c
c01dc9a8:	ebfff29a 	bl	0xc01d9418
c01dc9ac:	eafffd9b 	b	0xc01dc020
c01dc9b0:	e1a00006 	mov	r0, r6
c01dc9b4:	ebffef7b 	bl	0xc01d87a8
c01dc9b8:	e3500000 	cmp	r0, #0
c01dc9bc:	0afffff3 	beq	0xc01dc990
c01dc9c0:	e1a08000 	mov	r8, r0
c01dc9c4:	eafffecb 	b	0xc01dc4f8
c01dc9c8:	e1a08003 	mov	r8, r3
c01dc9cc:	eafffec9 	b	0xc01dc4f8
c01dc9d0:	e51b3074 	ldr	r3, [fp, #-116]	; 0xffffff8c
c01dc9d4:	e51ba084 	ldr	sl, [fp, #-132]	; 0xffffff7c
c01dc9d8:	e1560003 	cmp	r6, r3
c01dc9dc:	13e0400a 	mvnne	r4, #10
c01dc9e0:	eaffffc3 	b	0xc01dc8f4
c01dc9e4:	ebfd6e6f 	bl	0xc01383a8
c01dc9e8:	e3a03001 	mov	r3, #1
c01dc9ec:	e50b30ac 	str	r3, [fp, #-172]	; 0xffffff54
c01dc9f0:	e3e03025 	mvn	r3, #37	; 0x25
c01dc9f4:	eaffffd7 	b	0xc01dc958
c01dc9f8:	e1a00005 	mov	r0, r5
c01dc9fc:	ebfff530 	bl	0xc01d9ec4
c01dca00:	eafffed6 	b	0xc01dc560
c01dca04:	e3e03025 	mvn	r3, #37	; 0x25
c01dca08:	e3a0c000 	mov	ip, #0
c01dca0c:	eafffeef 	b	0xc01dc5d0
c01dca10:	e373000e 	cmn	r3, #14
c01dca14:	1373000b 	cmnne	r3, #11
c01dca18:	13a02001 	movne	r2, #1
c01dca1c:	03a02000 	moveq	r2, #0
c01dca20:	e50b20ac 	str	r2, [fp, #-172]	; 0xffffff54
c01dca24:	eaffffcb 	b	0xc01dc958
