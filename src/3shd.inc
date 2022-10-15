;CATMULL_SHIFT equ 8
;ROUND equ 16


;triangle_shd:
;  procedure draws shadowed triangle - saturated substraction in
;  every pixel ----------------------------------------------------
;  ----------------in - eax - x1 shl 16 + y1 ----------------------
;  -------------------- ebx - x2 shl 16 + y2 ----------------------
;  -------------------- ecx - x3 shl 16 + y3 ----------------------
;  -------------------- edx - shadow substracted color 0x00RRGGBB--
;  -------------------- edi - pointer to screen buffer-------------
; --------------------- esi - shadow buffer -----------------------

if 0

.col_sh equ dword[ebp-4]
.x1	equ word[ebp-6]
.y1	equ word[ebp-8]
.x2	equ word[ebp-10]
.y2	equ word[ebp-12]
.x3	equ word[ebp-14]
.y3	equ word[ebp-16]

.dx12	equ dword[ebp-20]
.dx13	equ dword[ebp-24]
.dx23	equ dword[ebp-28]
	push	ebp
	mov	ebp,esp

	push	edx	       ; store edx in variable .col
      .sort2:
	cmp	ax,bx
	jle	.sort1
	xchg	eax,ebx
      .sort1:
	cmp	bx,cx
	jle	.sort3
	xchg	ebx,ecx
	jmp	.sort2
      .sort3:
	push	eax	       ; store triangle coordinates in user friendly variables
	push	ebx
	push	ecx
	mov	 edx,80008000h	; eax,ebx,ecx are ANDd together into edx which means that
	and	 edx,ebx	; if *all* of them are negative a sign flag is raised
	and	 edx,ecx
	and	 edx,eax
	test	 edx,80008000h	; Check both X&Y at once
	jne	 .ft_loop2_end
    ;	 sub	 esp,64 ;52+12

	mov	bx,.y2	     ; calc delta 12
	sub	bx,.y1
	jnz	.ft_dx12_make
     ;	 mov	 .dx12,0
	push	dword 0
	jmp	.ft_dx12_done
   .ft_dx12_make:

	mov	ax,.x2	     ; version with two div
	sub	ax,.x1
	cwde
	movsx	ebx,bx

	shl	eax,ROUND
	cdq
	idiv	ebx
    ;	 mov	 .dx12,eax
	push	 eax
  .ft_dx12_done:
	mov	bx,.y3	     ; calc delta 13
	sub	bx,.y1
	jnz	.ft_dx13_make
      ;
   ;   mov     .dx13,0
       push    dword 0
	jmp	.ft_dx13_done
   .ft_dx13_make:

	mov	ax,.x3
	sub	ax,.x1
	cwde
	movsx	ebx,bx
	shl	eax,ROUND
	cdq
	idiv	ebx
      ;  mov	 .dx13,eax
	push	eax
    .ft_dx13_done:
	mov	bx,.y3	     ; calc delta 23
	sub	bx,.y2
	jnz	.gt_dx23_make
      ;  mov	 .dx23,0
	push   dword 0
	jmp	.gt_dx23_done
   .gt_dx23_make:
	mov	ax,.x3
	sub	ax,.x2
	cwde
	movsx	ebx,bx
	shl	eax,ROUND
	cdq
	idiv	ebx
      ;  mov	 .dx23,eax
	push	eax
    .gt_dx23_done:
	movsx	eax,.x1
	shl	eax,ROUND    ; eax - x1
	mov	ebx,eax      ; ebx - x2

	mov	cx,.y1
	cmp	cx,.y2
	jge	.ft_loop1_end
     .ft_loop1:


	pushad

	push	.col_sh
	push	cx	    ; y
	sar	ebx,ROUND
	push	bx	    ; x2
	sar	eax,ROUND
	push	ax	    ; x1


	call	shadow_line

	popad

	add	eax,.dx13
	add	ebx,.dx12


	inc	cx
	cmp	cx,.y2
	jl     .ft_loop1



    .ft_loop1_end:
	mov	cx,.y2
	cmp	cx,.y3
	jge	.ft_loop2_end

	movsx	ebx,.x2
	shl	ebx,ROUND


     .ft_loop2:
	pushad

	push	.col_sh
	push	cx
	sar	ebx,ROUND
	push	bx
	sar	eax,ROUND
	push	ax	    ; x1


	call	shadow_line

	popad

	add	eax,.dx13
	add	ebx,.dx23


	inc	cx
	cmp	cx,.y3
	jl	.ft_loop2
     .ft_loop2_end:

	mov esp,ebp
	pop ebp
ret

end if


shadow_line:
;----------------
;-------------in edi - pointer to screen buffer ----------------------------------

.x_res	equ word[ebp-2]
.y_res	equ [ebp-4]
.x1	equ [ebp-8]
.x2	equ [ebp-12]
.z2	equ [ebp-16]
.z1	equ [ebp-20]




     push	ebp
     mov	ebp,esp
     push	edx
     or 	ecx,ecx
     jle	.l_quit

     cmp	cx,dx  ;.y_res
     jge	.l_quit

     cmp	eax,ebx
     je 	.l_quit
     jl 	.l_ok

     xchg	eax,ebx
  ;   shufps	 xmm0,xmm0,11100001b
  .l_ok:
;   @@:
     int3
     xor	edx,edx
     cmp	ax,.x_res
     jge	.l_quit
     cmp	bx,dx
     jle	.l_quit
     cmp	eax,edx
     cmovb	eax,edx
     movzx	edx,.x_res
     cmp	ebx,edx
     cmova	ebx,edx
     push	eax
     push	ebx
     sub	esp,8

;     movzx	 edx,[xres_var]
     mov	eax,ecx
     mul	edx		     ; edi = edi + (SIZE_X * y + x1)*4
     add	eax,.x1
     add	esi,eax
     shl	eax,2
     add	edi,eax

     mov	ecx,ebx ;.x2
     sub	ecx,.x1

     mov	eax,0x00222222
     movd	xmm0,eax  ;.col
     
   ;  pshufd	 xmm0,xmm0,0
   ;  shr	 ecx,1
   ;  jnc	 @f
   ;  movd	 xmm1,[edi]
   ;  psubusb	 xmm1,xmm0
   ;  movd	 [edi],xmm1
   ;  add	  edi,4
   ;  jecxz	 .fl_quit
   .ddraw:
     cmp       byte[esi],0
     jne       @f
     movd      xmm1,[edi]
     psubusb   xmm1,xmm0
     movd      [edi],xmm1
     mov       byte[esi],1
    @@:
     add       edi,4
     inc       esi
     loop     .ddraw

   .l_quit:

     mov   esp,ebp
     pop   ebp
ret
