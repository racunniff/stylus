#NO_APP
	.text
	.align 2

	.globl	_Bits0
_Bits0:
	move.l d2,-(a7)
	movea.l 8(a7),a0
	movea.l 12(a7),a1
	move.l 16(a7),d0
	lsr.l #3,d0
	beq.b End00
	subq.l #1,d0
Head0:
	move.b (a0)+,d1

	moveq #0,d2
	btst #7,d1
	beq.b Ovr07
	moveq #1,d2
Ovr07:	move.b d2,(a1)+

	moveq #0,d2
	btst #6,d1
	beq.b Ovr06
	moveq #1,d2
Ovr06:	move.b d2,(a1)+

	moveq #0,d2
	btst #5,d1
	beq.b Ovr05
	moveq #1,d2
Ovr05:	move.b d2,(a1)+

	moveq #0,d2
	btst #4,d1
	beq.b Ovr04
	moveq #1,d2
Ovr04:	move.b d2,(a1)+

	moveq #0,d2
	btst #3,d1
	beq.b Ovr03
	moveq #1,d2
Ovr03:	move.b d2,(a1)+

	moveq #0,d2
	btst #2,d1
	beq.b Ovr02
	moveq #1,d2
Ovr02:	move.b d2,(a1)+

	moveq #0,d2
	btst #1,d1
	beq.b Ovr01
	moveq #1,d2
Ovr01:	move.b d2,(a1)+

	moveq #0,d2
	btst #0,d1
	beq.b Ovr00
	moveq #1,d2
Ovr00:	move.b d2,(a1)+

	dbra d0,Head0


End00:	move.l 16(a7),d0
	andi.l #7,d0
	beq.b End01
	move.b (a0),d1

	moveq #0,d2
	btst #7,d1
	beq.b Ovr0A
	moveq #1,d2
Ovr0A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End01

	moveq #0,d2
	btst #6,d1
	beq.b Ovr0B
	moveq #1,d2
Ovr0B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End01

	moveq #0,d2
	btst #5,d1
	beq.b Ovr0C
	moveq #1,d2
Ovr0C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End01

	moveq #0,d2
	btst #4,d1
	beq.b Ovr0D
	moveq #1,d2
Ovr0D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End01

	moveq #0,d2
	btst #3,d1
	beq.b Ovr0E
	moveq #1,d2
Ovr0E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End01

	moveq #0,d2
	btst #2,d1
	beq.b Ovr0F
	moveq #1,d2
Ovr0F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End01

	moveq #0,d2
	btst #1,d1
	beq.b Ovr0G
	moveq #1,d2
Ovr0G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End01

	moveq #0,d2
	btst #0,d1
	beq.b Ovr0H
	moveq #1,d2
Ovr0H:	move.b d2,(a1)+
End01:
	move.l (a7)+,d2
	rts


	.globl	_Bits1
_Bits1:
	move.l d2,-(a7)
	move.l d3,-(a7)
	moveq #2,d3
	movea.l 12(a7),a0
	movea.l 16(a7),a1
	move.l 20(a7),d0
	lsr.l #3,d0
	beq.b End10
	subq.l #1,d0
Head1:
	move.b (a0)+,d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr17
	or.b d3,d2
Ovr17:	move.b d2,(a1)+

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr16
	or.b d3,d2
Ovr16:	move.b d2,(a1)+

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr15
	or.b d3,d2
Ovr15:	move.b d2,(a1)+

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr14
	or.b d3,d2
Ovr14:	move.b d2,(a1)+

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr13
	or.b d3,d2
Ovr13:	move.b d2,(a1)+

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr12
	or.b d3,d2
Ovr12:	move.b d2,(a1)+

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr11
	or.b d3,d2
Ovr11:	move.b d2,(a1)+

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr10
	or.b d3,d2
Ovr10:	move.b d2,(a1)+

	dbra d0,Head1


End10:	move.l 20(a7),d0
	andi.l #7,d0
	beq.b End11
	move.b (a0),d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr1A
	or.b d3,d2
Ovr1A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End11

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr1B
	or.b d3,d2
Ovr1B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End11

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr1C
	or.b d3,d2
Ovr1C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End11

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr1D
	or.b d3,d2
Ovr1D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End11

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr1E
	or.b d3,d2
Ovr1E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End11

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr1F
	or.b d3,d2
Ovr1F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End11

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr1G
	or.b d3,d2
Ovr1G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End11

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr1H
	or.b d3,d2
Ovr1H:	move.b d2,(a1)+

End11:	move.l (a7)+,d3
	move.l (a7)+,d2
	rts


	.globl	_Bits2
_Bits2:
	move.l d2,-(a7)
	move.l d3,-(a7)
	moveq #4,d3
	movea.l 12(a7),a0
	movea.l 16(a7),a1
	move.l 20(a7),d0
	lsr.l #3,d0
	beq.b End20
	subq.l #1,d0
Head2:
	move.b (a0)+,d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr27
	or.b d3,d2
Ovr27:	move.b d2,(a1)+

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr26
	or.b d3,d2
Ovr26:	move.b d2,(a1)+

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr25
	or.b d3,d2
Ovr25:	move.b d2,(a1)+

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr24
	or.b d3,d2
Ovr24:	move.b d2,(a1)+

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr23
	or.b d3,d2
Ovr23:	move.b d2,(a1)+

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr22
	or.b d3,d2
Ovr22:	move.b d2,(a1)+

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr21
	or.b d3,d2
Ovr21:	move.b d2,(a1)+

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr20
	or.b d3,d2
Ovr20:	move.b d2,(a1)+

	dbra d0,Head2


End20:	move.l 20(a7),d0
	andi.l #7,d0
	beq.b End21
	move.b (a0),d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr2A
	or.b d3,d2
Ovr2A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End21

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr2B
	or.b d3,d2
Ovr2B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End21

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr2C
	or.b d3,d2
Ovr2C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End21

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr2D
	or.b d3,d2
Ovr2D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End21

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr2E
	or.b d3,d2
Ovr2E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End21

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr2F
	or.b d3,d2
Ovr2F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End21

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr2G
	or.b d3,d2
Ovr2G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End21

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr2H
	or.b d3,d2
Ovr2H:	move.b d2,(a1)+

End21:	move.l (a7)+,d3
	move.l (a7)+,d2
	rts


	.globl	_Bits3
_Bits3:
	move.l d2,-(a7)
	move.l d3,-(a7)
	moveq #8,d3
	movea.l 12(a7),a0
	movea.l 16(a7),a1
	move.l 20(a7),d0
	lsr.l #3,d0
	beq.b End30
	subq.l #1,d0
Head3:
	move.b (a0)+,d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr37
	or.b d3,d2
Ovr37:	move.b d2,(a1)+

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr36
	or.b d3,d2
Ovr36:	move.b d2,(a1)+

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr35
	or.b d3,d2
Ovr35:	move.b d2,(a1)+

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr34
	or.b d3,d2
Ovr34:	move.b d2,(a1)+

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr33
	or.b d3,d2
Ovr33:	move.b d2,(a1)+

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr32
	or.b d3,d2
Ovr32:	move.b d2,(a1)+

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr31
	or.b d3,d2
Ovr31:	move.b d2,(a1)+

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr30
	or.b d3,d2
Ovr30:	move.b d2,(a1)+

	dbra d0,Head3


End30:	move.l 20(a7),d0
	andi.l #7,d0
	beq.b End31
	move.b (a0),d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr3A
	or.b d3,d2
Ovr3A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End31

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr3B
	or.b d3,d2
Ovr3B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End31

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr3C
	or.b d3,d2
Ovr3C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End31

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr3D
	or.b d3,d2
Ovr3D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End31

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr3E
	or.b d3,d2
Ovr3E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End31

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr3F
	or.b d3,d2
Ovr3F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End31

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr3G
	or.b d3,d2
Ovr3G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End31

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr3H
	or.b d3,d2
Ovr3H:	move.b d2,(a1)+

End31:	move.l (a7)+,d3
	move.l (a7)+,d2
	rts


	.globl	_Bits4
_Bits4:
	move.l d2,-(a7)
	move.l d3,-(a7)
	moveq #16,d3
	movea.l 12(a7),a0
	movea.l 16(a7),a1
	move.l 20(a7),d0
	lsr.l #3,d0
	beq.b End40
	subq.l #1,d0
Head4:
	move.b (a0)+,d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr47
	or.b d3,d2
Ovr47:	move.b d2,(a1)+

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr46
	or.b d3,d2
Ovr46:	move.b d2,(a1)+

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr45
	or.b d3,d2
Ovr45:	move.b d2,(a1)+

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr44
	or.b d3,d2
Ovr44:	move.b d2,(a1)+

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr43
	or.b d3,d2
Ovr43:	move.b d2,(a1)+

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr42
	or.b d3,d2
Ovr42:	move.b d2,(a1)+

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr41
	or.b d3,d2
Ovr41:	move.b d2,(a1)+

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr40
	or.b d3,d2
Ovr40:	move.b d2,(a1)+

	dbra d0,Head4


End40:	move.l 20(a7),d0
	andi.l #7,d0
	beq.b End41
	move.b (a0),d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr4A
	or.b d3,d2
Ovr4A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End41

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr4B
	or.b d3,d2
Ovr4B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End41

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr4C
	or.b d3,d2
Ovr4C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End41

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr4D
	or.b d3,d2
Ovr4D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End41

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr4E
	or.b d3,d2
Ovr4E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End41

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr4F
	or.b d3,d2
Ovr4F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End41

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr4G
	or.b d3,d2
Ovr4G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End41

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr4H
	or.b d3,d2
Ovr4H:	move.b d2,(a1)+

End41:	move.l (a7)+,d3
	move.l (a7)+,d2
	rts


	.globl	_Bits5
_Bits5:
	move.l d2,-(a7)
	move.l d3,-(a7)
	moveq #32,d3
	movea.l 12(a7),a0
	movea.l 16(a7),a1
	move.l 20(a7),d0
	lsr.l #3,d0
	beq.b End50
	subq.l #1,d0
Head5:
	move.b (a0)+,d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr57
	or.b d3,d2
Ovr57:	move.b d2,(a1)+

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr56
	or.b d3,d2
Ovr56:	move.b d2,(a1)+

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr55
	or.b d3,d2
Ovr55:	move.b d2,(a1)+

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr54
	or.b d3,d2
Ovr54:	move.b d2,(a1)+

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr53
	or.b d3,d2
Ovr53:	move.b d2,(a1)+

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr52
	or.b d3,d2
Ovr52:	move.b d2,(a1)+

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr51
	or.b d3,d2
Ovr51:	move.b d2,(a1)+

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr50
	or.b d3,d2
Ovr50:	move.b d2,(a1)+

	dbra d0,Head5


End50:	move.l 20(a7),d0
	andi.l #7,d0
	beq.b End51
	move.b (a0),d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr5A
	or.b d3,d2
Ovr5A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End51

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr5B
	or.b d3,d2
Ovr5B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End51

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr5C
	or.b d3,d2
Ovr5C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End51

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr5D
	or.b d3,d2
Ovr5D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End51

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr5E
	or.b d3,d2
Ovr5E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End51

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr5F
	or.b d3,d2
Ovr5F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End51

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr5G
	or.b d3,d2
Ovr5G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End51

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr5H
	or.b d3,d2
Ovr5H:	move.b d2,(a1)+

End51:	move.l (a7)+,d3
	move.l (a7)+,d2
	rts


	.globl	_Bits6
_Bits6:
	move.l d2,-(a7)
	move.l d3,-(a7)
	moveq #64,d3
	movea.l 12(a7),a0
	movea.l 16(a7),a1
	move.l 20(a7),d0
	lsr.l #3,d0
	beq.b End60
	subq.l #1,d0
Head6:
	move.b (a0)+,d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr67
	or.b d3,d2
Ovr67:	move.b d2,(a1)+

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr66
	or.b d3,d2
Ovr66:	move.b d2,(a1)+

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr65
	or.b d3,d2
Ovr65:	move.b d2,(a1)+

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr64
	or.b d3,d2
Ovr64:	move.b d2,(a1)+

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr63
	or.b d3,d2
Ovr63:	move.b d2,(a1)+

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr62
	or.b d3,d2
Ovr62:	move.b d2,(a1)+

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr61
	or.b d3,d2
Ovr61:	move.b d2,(a1)+

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr60
	or.b d3,d2
Ovr60:	move.b d2,(a1)+

	dbra d0,Head6


End60:	move.l 20(a7),d0
	andi.l #7,d0
	beq.b End61
	move.b (a0),d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr6A
	or.b d3,d2
Ovr6A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End61

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr6B
	or.b d3,d2
Ovr6B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End61

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr6C
	or.b d3,d2
Ovr6C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End61

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr6D
	or.b d3,d2
Ovr6D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End61

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr6E
	or.b d3,d2
Ovr6E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End61

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr6F
	or.b d3,d2
Ovr6F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End61

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr6G
	or.b d3,d2
Ovr6G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End61

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr6H
	or.b d3,d2
Ovr6H:	move.b d2,(a1)+

End61:	move.l (a7)+,d3
	move.l (a7)+,d2
	rts


	.globl	_Bits7
_Bits7:
	move.l d2,-(a7)
	move.l d3,-(a7)
	move.l #128,d3
	movea.l 12(a7),a0
	movea.l 16(a7),a1
	move.l 20(a7),d0
	lsr.l #3,d0
	beq.b End70
	subq.l #1,d0
Head7:
	move.b (a0)+,d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr77
	or.b d3,d2
Ovr77:	move.b d2,(a1)+

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr76
	or.b d3,d2
Ovr76:	move.b d2,(a1)+

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr75
	or.b d3,d2
Ovr75:	move.b d2,(a1)+

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr74
	or.b d3,d2
Ovr74:	move.b d2,(a1)+

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr73
	or.b d3,d2
Ovr73:	move.b d2,(a1)+

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr72
	or.b d3,d2
Ovr72:	move.b d2,(a1)+

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr71
	or.b d3,d2
Ovr71:	move.b d2,(a1)+

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr70
	or.b d3,d2
Ovr70:	move.b d2,(a1)+

	dbra d0,Head7


End70:	move.l 20(a7),d0
	andi.l #7,d0
	beq.b End71
	move.b (a0),d1

	move.b (a1),d2
	btst #7,d1
	beq.b Ovr7A
	or.b d3,d2
Ovr7A:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End71

	move.b (a1),d2
	btst #6,d1
	beq.b Ovr7B
	or.b d3,d2
Ovr7B:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End71

	move.b (a1),d2
	btst #5,d1
	beq.b Ovr7C
	or.b d3,d2
Ovr7C:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End71

	move.b (a1),d2
	btst #4,d1
	beq.b Ovr7D
	or.b d3,d2
Ovr7D:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End71

	move.b (a1),d2
	btst #3,d1
	beq.b Ovr7E
	or.b d3,d2
Ovr7E:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End71

	move.b (a1),d2
	btst #2,d1
	beq.b Ovr7F
	or.b d3,d2
Ovr7F:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End71

	move.b (a1),d2
	btst #1,d1
	beq.b Ovr7G
	or.b d3,d2
Ovr7G:	move.b d2,(a1)+
	subq.b #1,d0
	beq.b End71

	move.b (a1),d2
	btst #0,d1
	beq.b Ovr7H
	or.b d3,d2
Ovr7H:	move.b d2,(a1)+

End71:	move.l (a7)+,d3
	move.l (a7)+,d2
	rts
