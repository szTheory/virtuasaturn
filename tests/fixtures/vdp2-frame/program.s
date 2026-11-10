/* Original finite bitmap guest for VirtuaSaturn's profile-3 software model. */
	.text
	.balign 4
	.global _start
	.type _start,@function

_start:
	/* Fill the full 512x256 backing while the modeled display is still off. */
	mov.l	.L_VRAM_START,r1
	mov.l	.L_FILL_WORDS,r2
	mov	#0,r0
	mov	#0,r3
.L_FILL_VRAM:
	mov.w	r0,@r1
	add	#2,r1
	add	#1,r3
	cmp/ge	r2,r3
	bf	.L_FILL_VRAM

	/* Distinctive source words cover corners, adjacent rows and crop edges. */
	mov.l	.L_PIXEL_00_ADDR,r1
	mov.l	.L_RED,r0
	mov.w	r0,@r1
	mov.l	.L_PIXEL_10_ADDR,r1
	mov.l	.L_GREEN,r0
	mov.w	r0,@r1
	mov.l	.L_PIXEL_01_ADDR,r1
	mov.l	.L_BLUE,r0
	mov.w	r0,@r1
	mov.l	.L_PIXEL_0_223_ADDR,r1
	mov.l	.L_YELLOW,r0
	mov.w	r0,@r1
	mov.l	.L_PIXEL_319_223_ADDR,r1
	mov.l	.L_WHITE,r0
	mov.w	r0,@r1
	/* x=320 and y=224 are sentinels outside the copied crop. */
	mov.l	.L_PIXEL_320_0_ADDR,r1
	mov.l	.L_MAGENTA,r0
	mov.w	r0,@r1
	mov.l	.L_PIXEL_0_224_ADDR,r1
	mov.l	.L_CYAN,r0
	mov.w	r0,@r1

	/* Guest writes the complete admitted register tuple from reset. */
	mov.l	.L_ADDR_RAMCTL,r1
	mov.l	.L_ZERO,r0
	mov.w	r0,@r1
	mov.l	.L_ADDR_CYCA0L,r1
	mov.l	.L_CYCA0L,r0
	mov.w	r0,@r1
	mov.l	.L_ADDR_CYCA0U,r1
	mov.l	.L_FFFF,r0
	mov.w	r0,@r1
	mov.l	.L_ADDR_BGON,r1
	mov.l	.L_BGON,r0
	mov.w	r0,@r1
	mov.l	.L_ADDR_CHCTLA,r1
	mov.l	.L_CHCTLA,r0
	mov.w	r0,@r1
	mov.l	.L_ADDR_MPOFN,r1
	mov.l	.L_ZERO,r0
	mov.w	r0,@r1
	mov.l	.L_ADDR_PRINA,r1
	mov.l	.L_ONE,r0
	mov.w	r0,@r1

	/* Zero base scroll on both axes and unit 16.16 coordinate increments. */
	mov.l	.L_ADDR_SCXIN0,r1
	mov.l	.L_ZERO,r0
	mov.w	r0,@r1
	mov.l	.L_ADDR_SCXDN0,r1
	mov.w	r0,@r1
	mov.l	.L_ADDR_SCYIN0,r1
	mov.w	r0,@r1
	mov.l	.L_ADDR_SCYDN0,r1
	mov.w	r0,@r1
	mov.l	.L_ADDR_ZMXIN0,r1
	mov.l	.L_UNIT_INCREMENT,r0
	mov.l	r0,@r1
	mov.l	.L_ADDR_ZMYIN0,r1
	mov.l	r0,@r1

	/* Enable normal 320x224 display only after pixels/configuration are ready. */
	mov.l	.L_ADDR_TVMD,r1
	mov.l	.L_TVMD,r0
	mov.w	r0,@r1

	/* Publish an independent completion word before the bounded host stops us. */
	mov.l	.L_COMPLETION_ADDR,r1
	mov.l	.L_COMPLETION_VALUE,r0
	mov.l	r0,@r1
.L_TERMINAL_LOOP:
	bra	.L_TERMINAL_LOOP
	nop

	.balign 4
.L_VRAM_START:         .long 0x05e00000
.L_FILL_WORDS:         .long 131072
.L_PIXEL_00_ADDR:      .long 0x05e00000
.L_PIXEL_10_ADDR:      .long 0x05e00002
.L_PIXEL_01_ADDR:      .long 0x05e00400
.L_PIXEL_0_223_ADDR:   .long 0x05e37c00
.L_PIXEL_319_223_ADDR: .long 0x05e37e7e
.L_PIXEL_320_0_ADDR:   .long 0x05e00280
.L_PIXEL_0_224_ADDR:   .long 0x05e38000
.L_ADDR_RAMCTL:        .long 0x05f8000e
.L_ADDR_CYCA0L:        .long 0x05f80010
.L_ADDR_CYCA0U:        .long 0x05f80012
.L_ADDR_BGON:          .long 0x05f80020
.L_ADDR_CHCTLA:        .long 0x05f80028
.L_ADDR_MPOFN:         .long 0x05f8003c
.L_ADDR_SCXIN0:        .long 0x05f80070
.L_ADDR_SCXDN0:        .long 0x05f80072
.L_ADDR_SCYIN0:        .long 0x05f80074
.L_ADDR_SCYDN0:        .long 0x05f80076
.L_ADDR_ZMXIN0:        .long 0x05f80078
.L_ADDR_ZMYIN0:        .long 0x05f8007c
.L_ADDR_PRINA:         .long 0x05f800f8
.L_ADDR_TVMD:          .long 0x05f80000
.L_COMPLETION_ADDR:    .long 0x06020100
.L_ZERO:               .long 0x00000000
.L_ONE:                .long 0x00000001
.L_FFFF:               .long 0x0000ffff
.L_CYCA0L:             .long 0x000044ef
.L_BGON:               .long 0x00000101
.L_CHCTLA:             .long 0x00000032
.L_UNIT_INCREMENT:     .long 0x00010000
.L_TVMD:               .long 0x00008000
.L_COMPLETION_VALUE:   .long 0x56535031
.L_RED:                .long 0x0000001f
.L_GREEN:              .long 0x000003e0
.L_BLUE:               .long 0x00007c00
.L_YELLOW:             .long 0x000003ff
.L_WHITE:              .long 0x00007fff
.L_MAGENTA:            .long 0x00007c1f
.L_CYAN:               .long 0x00007fe0
