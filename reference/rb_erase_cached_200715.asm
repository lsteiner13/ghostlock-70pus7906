
C:\Users\Luggi\Downloads\question\boot_extracted\kernel.bin:     file format binary


Disassembly of section .data:

c0b82c84 <.data+0xb7ac84>:
c0b82c84:	e1a0c00d 	mov	ip, sp
c0b82c88:	e92dd870 	push	{r4, r5, r6, fp, ip, lr, pc}
c0b82c8c:	e24cb004 	sub	fp, ip, #4
c0b82c90:	e24dd00c 	sub	sp, sp, #12
c0b82c94:	e3710004 	cmn	r1, #4
c0b82c98:	e1a04000 	mov	r4, r0
c0b82c9c:	e9900060 	ldmib	r0, {r5, r6}
c0b82ca0:	0a000002 	beq	0xc0b82cb0
c0b82ca4:	e5913004 	ldr	r3, [r1, #4]
c0b82ca8:	e1500003 	cmp	r0, r3
c0b82cac:	0a0000e4 	beq	0xc0b83044
c0b82cb0:	e3560000 	cmp	r6, #0
c0b82cb4:	0a000028 	beq	0xc0b82d5c
c0b82cb8:	e3550000 	cmp	r5, #0
c0b82cbc:	0a000038 	beq	0xc0b82da4
c0b82cc0:	e5952008 	ldr	r2, [r5, #8]
c0b82cc4:	e3520000 	cmp	r2, #0
c0b82cc8:	11a03005 	movne	r3, r5
c0b82ccc:	1a000002 	bne	0xc0b82cdc
c0b82cd0:	ea00003e 	b	0xc0b82dd0
c0b82cd4:	e1a03002 	mov	r3, r2
c0b82cd8:	e1a0200c 	mov	r2, ip
c0b82cdc:	e592c008 	ldr	ip, [r2, #8]
c0b82ce0:	e35c0000 	cmp	ip, #0
c0b82ce4:	1afffffa 	bne	0xc0b82cd4
c0b82ce8:	e592c004 	ldr	ip, [r2, #4]
c0b82cec:	e1a0e002 	mov	lr, r2
c0b82cf0:	e583c008 	str	ip, [r3, #8]
c0b82cf4:	e5825004 	str	r5, [r2, #4]
c0b82cf8:	e5950000 	ldr	r0, [r5]
c0b82cfc:	e2000001 	and	r0, r0, #1
c0b82d00:	e1820000 	orr	r0, r2, r0
c0b82d04:	e5850000 	str	r0, [r5]
c0b82d08:	e5945008 	ldr	r5, [r4, #8]
c0b82d0c:	e5825008 	str	r5, [r2, #8]
c0b82d10:	e5950000 	ldr	r0, [r5]
c0b82d14:	e2000001 	and	r0, r0, #1
c0b82d18:	e18e0000 	orr	r0, lr, r0
c0b82d1c:	e5850000 	str	r0, [r5]
c0b82d20:	e5940000 	ldr	r0, [r4]
c0b82d24:	e3d05003 	bics	r5, r0, #3
c0b82d28:	0581e000 	streq	lr, [r1]
c0b82d2c:	0a000003 	beq	0xc0b82d40
c0b82d30:	e5956008 	ldr	r6, [r5, #8]
c0b82d34:	e1540006 	cmp	r4, r6
c0b82d38:	0585e008 	streq	lr, [r5, #8]
c0b82d3c:	1585e004 	strne	lr, [r5, #4]
c0b82d40:	e35c0000 	cmp	ip, #0
c0b82d44:	0a000026 	beq	0xc0b82de4
c0b82d48:	e3833001 	orr	r3, r3, #1
c0b82d4c:	e5820000 	str	r0, [r2]
c0b82d50:	e58c3000 	str	r3, [ip]
c0b82d54:	e24bd018 	sub	sp, fp, #24
c0b82d58:	e89da870 	ldm	sp, {r4, r5, r6, fp, sp, pc}
c0b82d5c:	e5940000 	ldr	r0, [r4]
c0b82d60:	e3c02003 	bic	r2, r0, #3
c0b82d64:	e3520000 	cmp	r2, #0
c0b82d68:	e1a03002 	mov	r3, r2
c0b82d6c:	05815000 	streq	r5, [r1]
c0b82d70:	0a000003 	beq	0xc0b82d84
c0b82d74:	e592c008 	ldr	ip, [r2, #8]
c0b82d78:	e154000c 	cmp	r4, ip
c0b82d7c:	05825008 	streq	r5, [r2, #8]
c0b82d80:	15825004 	strne	r5, [r2, #4]
c0b82d84:	e3550000 	cmp	r5, #0
c0b82d88:	15850000 	strne	r0, [r5]
c0b82d8c:	1afffff0 	bne	0xc0b82d54
c0b82d90:	e3100001 	tst	r0, #1
c0b82d94:	0affffee 	beq	0xc0b82d54
c0b82d98:	e3520000 	cmp	r2, #0
c0b82d9c:	1a000014 	bne	0xc0b82df4
c0b82da0:	eaffffeb 	b	0xc0b82d54
c0b82da4:	e5943000 	ldr	r3, [r4]
c0b82da8:	e3d32003 	bics	r2, r3, #3
c0b82dac:	e5863000 	str	r3, [r6]
c0b82db0:	05816000 	streq	r6, [r1]
c0b82db4:	0affffe6 	beq	0xc0b82d54
c0b82db8:	e5923008 	ldr	r3, [r2, #8]
c0b82dbc:	e1540003 	cmp	r4, r3
c0b82dc0:	05826008 	streq	r6, [r2, #8]
c0b82dc4:	15826004 	strne	r6, [r2, #4]
c0b82dc8:	e24bd018 	sub	sp, fp, #24
c0b82dcc:	e89da870 	ldm	sp, {r4, r5, r6, fp, sp, pc}
c0b82dd0:	e1a0e005 	mov	lr, r5
c0b82dd4:	e595c004 	ldr	ip, [r5, #4]
c0b82dd8:	e1a02005 	mov	r2, r5
c0b82ddc:	e1a03005 	mov	r3, r5
c0b82de0:	eaffffc8 	b	0xc0b82d08
c0b82de4:	e592c000 	ldr	ip, [r2]
c0b82de8:	e5820000 	str	r0, [r2]
c0b82dec:	e31c0001 	tst	ip, #1
c0b82df0:	0affffd7 	beq	0xc0b82d54
c0b82df4:	e3a00000 	mov	r0, #0
c0b82df8:	ea000025 	b	0xc0b82e94
c0b82dfc:	e5920000 	ldr	r0, [r2]
c0b82e00:	e3100001 	tst	r0, #1
c0b82e04:	1a00000e 	bne	0xc0b82e44
c0b82e08:	e592c008 	ldr	ip, [r2, #8]
c0b82e0c:	e3830001 	orr	r0, r3, #1
c0b82e10:	e583c004 	str	ip, [r3, #4]
c0b82e14:	e5823008 	str	r3, [r2, #8]
c0b82e18:	e58c0000 	str	r0, [ip]
c0b82e1c:	e5930000 	ldr	r0, [r3]
c0b82e20:	e3d0e003 	bics	lr, r0, #3
c0b82e24:	e5820000 	str	r0, [r2]
c0b82e28:	e5832000 	str	r2, [r3]
c0b82e2c:	0a000058 	beq	0xc0b82f94
c0b82e30:	e59e0008 	ldr	r0, [lr, #8]
c0b82e34:	e1530000 	cmp	r3, r0
c0b82e38:	058e2008 	streq	r2, [lr, #8]
c0b82e3c:	158e2004 	strne	r2, [lr, #4]
c0b82e40:	e1a0200c 	mov	r2, ip
c0b82e44:	e592c004 	ldr	ip, [r2, #4]
c0b82e48:	e35c0000 	cmp	ip, #0
c0b82e4c:	0a000002 	beq	0xc0b82e5c
c0b82e50:	e59c0000 	ldr	r0, [ip]
c0b82e54:	e3100001 	tst	r0, #1
c0b82e58:	0a000054 	beq	0xc0b82fb0
c0b82e5c:	e5920008 	ldr	r0, [r2, #8]
c0b82e60:	e3500000 	cmp	r0, #0
c0b82e64:	0a000002 	beq	0xc0b82e74
c0b82e68:	e590c000 	ldr	ip, [r0]
c0b82e6c:	e31c0001 	tst	ip, #1
c0b82e70:	0a000066 	beq	0xc0b83010
c0b82e74:	e5823000 	str	r3, [r2]
c0b82e78:	e5932000 	ldr	r2, [r3]
c0b82e7c:	e3120001 	tst	r2, #1
c0b82e80:	0a000046 	beq	0xc0b82fa0
c0b82e84:	e3d22003 	bics	r2, r2, #3
c0b82e88:	0affffb1 	beq	0xc0b82d54
c0b82e8c:	e1a00003 	mov	r0, r3
c0b82e90:	e1a03002 	mov	r3, r2
c0b82e94:	e5932004 	ldr	r2, [r3, #4]
c0b82e98:	e1520000 	cmp	r2, r0
c0b82e9c:	1affffd6 	bne	0xc0b82dfc
c0b82ea0:	e5932008 	ldr	r2, [r3, #8]
c0b82ea4:	e5920000 	ldr	r0, [r2]
c0b82ea8:	e3100001 	tst	r0, #1
c0b82eac:	1a00000e 	bne	0xc0b82eec
c0b82eb0:	e592c004 	ldr	ip, [r2, #4]
c0b82eb4:	e3830001 	orr	r0, r3, #1
c0b82eb8:	e583c008 	str	ip, [r3, #8]
c0b82ebc:	e5823004 	str	r3, [r2, #4]
c0b82ec0:	e58c0000 	str	r0, [ip]
c0b82ec4:	e5930000 	ldr	r0, [r3]
c0b82ec8:	e3d0e003 	bics	lr, r0, #3
c0b82ecc:	e5820000 	str	r0, [r2]
c0b82ed0:	e5832000 	str	r2, [r3]
c0b82ed4:	0a000057 	beq	0xc0b83038
c0b82ed8:	e59e0008 	ldr	r0, [lr, #8]
c0b82edc:	e1530000 	cmp	r3, r0
c0b82ee0:	058e2008 	streq	r2, [lr, #8]
c0b82ee4:	158e2004 	strne	r2, [lr, #4]
c0b82ee8:	e1a0200c 	mov	r2, ip
c0b82eec:	e592c008 	ldr	ip, [r2, #8]
c0b82ef0:	e35c0000 	cmp	ip, #0
c0b82ef4:	0a000002 	beq	0xc0b82f04
c0b82ef8:	e59c0000 	ldr	r0, [ip]
c0b82efc:	e3100001 	tst	r0, #1
c0b82f00:	0a000054 	beq	0xc0b83058
c0b82f04:	e5920004 	ldr	r0, [r2, #4]
c0b82f08:	e3500000 	cmp	r0, #0
c0b82f0c:	0affffd8 	beq	0xc0b82e74
c0b82f10:	e590c000 	ldr	ip, [r0]
c0b82f14:	e31c0001 	tst	ip, #1
c0b82f18:	1affffd5 	bne	0xc0b82e74
c0b82f1c:	e590c008 	ldr	ip, [r0, #8]
c0b82f20:	e35c0000 	cmp	ip, #0
c0b82f24:	e582c004 	str	ip, [r2, #4]
c0b82f28:	1382e001 	orrne	lr, r2, #1
c0b82f2c:	e5802008 	str	r2, [r0, #8]
c0b82f30:	e5830008 	str	r0, [r3, #8]
c0b82f34:	158ce000 	strne	lr, [ip]
c0b82f38:	e1a0c002 	mov	ip, r2
c0b82f3c:	e1a02000 	mov	r2, r0
c0b82f40:	e592e004 	ldr	lr, [r2, #4]
c0b82f44:	e3804001 	orr	r4, r0, #1
c0b82f48:	e35e0000 	cmp	lr, #0
c0b82f4c:	e583e008 	str	lr, [r3, #8]
c0b82f50:	e5823004 	str	r3, [r2, #4]
c0b82f54:	e58c4000 	str	r4, [ip]
c0b82f58:	159ec000 	ldrne	ip, [lr]
c0b82f5c:	120cc001 	andne	ip, ip, #1
c0b82f60:	1183c00c 	orrne	ip, r3, ip
c0b82f64:	158ec000 	strne	ip, [lr]
c0b82f68:	e593c000 	ldr	ip, [r3]
c0b82f6c:	e3dce003 	bics	lr, ip, #3
c0b82f70:	e582c000 	str	ip, [r2]
c0b82f74:	e5834000 	str	r4, [r3]
c0b82f78:	05810000 	streq	r0, [r1]
c0b82f7c:	0affff74 	beq	0xc0b82d54
c0b82f80:	e59e2008 	ldr	r2, [lr, #8]
c0b82f84:	e1530002 	cmp	r3, r2
c0b82f88:	058e0008 	streq	r0, [lr, #8]
c0b82f8c:	158e0004 	strne	r0, [lr, #4]
c0b82f90:	eaffff6f 	b	0xc0b82d54
c0b82f94:	e5812000 	str	r2, [r1]
c0b82f98:	e1a0200c 	mov	r2, ip
c0b82f9c:	eaffffa8 	b	0xc0b82e44
c0b82fa0:	e3822001 	orr	r2, r2, #1
c0b82fa4:	e5832000 	str	r2, [r3]
c0b82fa8:	e24bd018 	sub	sp, fp, #24
c0b82fac:	e89da870 	ldm	sp, {r4, r5, r6, fp, sp, pc}
c0b82fb0:	e1a00002 	mov	r0, r2
c0b82fb4:	e1a05002 	mov	r5, r2
c0b82fb8:	e590e008 	ldr	lr, [r0, #8]
c0b82fbc:	e3854001 	orr	r4, r5, #1
c0b82fc0:	e35e0000 	cmp	lr, #0
c0b82fc4:	e583e004 	str	lr, [r3, #4]
c0b82fc8:	e5803008 	str	r3, [r0, #8]
c0b82fcc:	e58c4000 	str	r4, [ip]
c0b82fd0:	159e2000 	ldrne	r2, [lr]
c0b82fd4:	12022001 	andne	r2, r2, #1
c0b82fd8:	11832002 	orrne	r2, r3, r2
c0b82fdc:	158e2000 	strne	r2, [lr]
c0b82fe0:	e5932000 	ldr	r2, [r3]
c0b82fe4:	e3d2c003 	bics	ip, r2, #3
c0b82fe8:	e5802000 	str	r2, [r0]
c0b82fec:	e5834000 	str	r4, [r3]
c0b82ff0:	05815000 	streq	r5, [r1]
c0b82ff4:	0affff56 	beq	0xc0b82d54
c0b82ff8:	e59c2008 	ldr	r2, [ip, #8]
c0b82ffc:	e1530002 	cmp	r3, r2
c0b83000:	058c5008 	streq	r5, [ip, #8]
c0b83004:	158c5004 	strne	r5, [ip, #4]
c0b83008:	e24bd018 	sub	sp, fp, #24
c0b8300c:	e89da870 	ldm	sp, {r4, r5, r6, fp, sp, pc}
c0b83010:	e590c004 	ldr	ip, [r0, #4]
c0b83014:	e1a05000 	mov	r5, r0
c0b83018:	e35c0000 	cmp	ip, #0
c0b8301c:	e582c008 	str	ip, [r2, #8]
c0b83020:	1382e001 	orrne	lr, r2, #1
c0b83024:	e5802004 	str	r2, [r0, #4]
c0b83028:	e5830004 	str	r0, [r3, #4]
c0b8302c:	158ce000 	strne	lr, [ip]
c0b83030:	e1a0c002 	mov	ip, r2
c0b83034:	eaffffdf 	b	0xc0b82fb8
c0b83038:	e5812000 	str	r2, [r1]
c0b8303c:	e1a0200c 	mov	r2, ip
c0b83040:	eaffffa9 	b	0xc0b82eec
c0b83044:	e50b1020 	str	r1, [fp, #-32]	; 0xffffffe0
c0b83048:	ebfffef1 	bl	0xc0b82c14
c0b8304c:	e51b1020 	ldr	r1, [fp, #-32]	; 0xffffffe0
c0b83050:	e5810004 	str	r0, [r1, #4]
c0b83054:	eaffff15 	b	0xc0b82cb0
c0b83058:	e1a00002 	mov	r0, r2
c0b8305c:	eaffffb7 	b	0xc0b82f40
