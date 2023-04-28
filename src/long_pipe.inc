; Calculating Bspline/Bezier curve procedures
; implementation in Fasm by macgub
; web	 : http://macgub.co.pl



init_long_pipe_derives:
; procedure make circle using all derives vertices
; in: esi - first derive vertex
;     edi - ptr to destination derives
;     ecx - derives vertices count
;     edx <> 0 - add noise

    or	edx,edx
    jz	@f

    pushad
    call  create_noise	; special for hrt object
    popad
  @@:

   push  ebp
   mov	 ebp,esp
   sub	 esp,104

   .cnt   equ dword[ebp-4]
   .one_d equ dword[ebp-8]
   .sinx  equ dword[ebp-12]
   .cosx  equ dword[ebp-16]
   .siny  equ dword[ebp-20]
   .cosy  equ dword[ebp-24]
   .sinz  equ dword[ebp-28]
   .cosz  equ dword[ebp-32]
   .mx	  equ [ebp-68]
   .cnt2  equ dword[ebp-72]
   .eesi  equ dword[ebp-76]
   .eedi  equ dword[ebp-80]
   .init_vert  equ [ebp-96]
   .noise equ dword[ebp-100]


   mov	.noise,edx


   mov	 .eesi,esi
   mov	 .eedi,edi
  @@:
   fninit
   mov	 .cnt,ecx
   or	  edx,edx
   jz	  @f
   shr	  .cnt,3
  @@:
   shr	 .cnt,1

   fldpi
   fidiv .cnt
   fstp  .one_d
   fldz
   fsincos
   fstp  .siny
   fstp  .cosy
   fldz
   fsincos
   fstp  .sinz
   fstp  .cosz

   mov	   .cnt2,0
   mov	   ebx,noise_buff
   mov	    eax,1000
   cvtsi2ss xmm7,eax
   rcpss    xmm7,xmm7
   shufps   xmm7,xmm7,11000000b
   mov	    eax,300
   cvtsi2ss xmm6,eax
   rcpss    xmm6,xmm6
   shufps   xmm6,xmm6,11000000b

  .bbb2:
   push  ecx
   push  ebx
   fld	 .one_d
   fimul .cnt2
   fsincos
   fstp  .sinx
   fstp  .cosx

   push  .sinx
   push  .cosx
   push  .siny
   push  .cosy
   push  .sinz
   push  .cosz
   lea	 edi,.mx
   call  make_rotation_matrix

   mov	 ecx,1
   mov	 esi,.eesi
   mov	 edi,.eedi
   lea	 ebx,.mx
   call  rotary
   pop	 ebx
   cmp	 .noise,0
   je	 @f
   sub	 edi,12
   movq  xmm0,[ebx]
   pxor  xmm1,xmm1
   pcmpgtw   xmm1,xmm0
   punpcklwd xmm0,xmm1
   cvtdq2ps  xmm0,xmm0
   subps     xmm0,xmm6
   mulps     xmm0,xmm7
   movups    xmm1,[edi]
   addps     xmm1,xmm0
   movups    [edi],xmm1
;   add       ebx,30 * 6
   add	     ebx,6
 @@:
   add	 .eedi,12
   pop	 ecx
   inc	 .cnt2
   cmp	 ecx,.cnt2
   jnz	 .bbb2

   mov	 esp,ebp
   pop	 ebp
ret



calc_long_curve:
; in:
;  eax - curve one segment steps count, must be divisable by 4
;  ebx - curve segments count
;  ecx - curve derives ptr, Bspline - must end redundand
;	 first two derives vertices (closed curve)
;  edx - curve_vertices ptr, must be allocated enough memory
;  esi - curve type, 0 - bezier, 1 - bspline

; out:
;  ecx - curve lenght	??
 
    push    ebp
    mov     ebp,esp
    sub     esp,128
    and     ebp,-16

    .step4  equ [ebp-16]
    .t1     equ [ebp-32]   ; t1, t2, t3, t4
    .Bspline_one_seg_count equ dword[ebp-36]
    .pr_curve		   equ dword[ebp-40]
    .addd		   equ dword[ebp-44]
    .Bspline_derives_ptr   equ dword[ebp-48]
    .init_t_value	   equ [ebp-64]
    .curv_type		   equ dword[ebp-68]
    .cnt		   equ dword[ebp-72]


    mov  .Bspline_one_seg_count,eax
    mov  .Bspline_derives_ptr,ecx
    mov  .curv_type,esi

    ; curve -  Bez or Bspline one segement steps count,
    ;	  must be divisable by 4  !!

    cvtsi2ss xmm0,eax
    rcpss    xmm0,xmm0
    shufps   xmm0,xmm0,0
    movaps   xmm1,xmm0

    mov      ecx,12
    mov      edi,36
    or	     esi,esi
    cmove    esi,edi
    cmovne   esi,ecx
    mov     .addd,esi

    mov      edi,calc_Bspline
    mov      ecx,calc_bezier_curve
    cmp      .curv_type,0
    cmovne   esi,edi
    cmove    esi,ecx
    mov      .pr_curve,esi

    mulps    xmm0,[const4]
    movaps   .step4,xmm0
    mulps    xmm1,[const1234]
    movaps   .init_t_value,xmm1
    xor       edi,edi
    mov      .cnt,edi
    movaps   .t1,xmm1
    mov      ecx,ebx  ;.Bspline_segs_count
    inc      ecx

     ; Bspline segments count
    mov      ebx,.Bspline_derives_ptr  ; must end redundand
				       ; first two derives vertices
    lea      esi,.t1
    mov      edi,edx  ;.Bspline_vertices_ptr	; must be alloc enough mem
 .next_seg:
    movaps   xmm0,.init_t_value
    movaps   .t1,xmm0
    mov      eax,.Bspline_one_seg_count
    shr      eax,2
 .nexxt:
    pushad
    call     .pr_curve	;calc_Bspline
    popad

    add     .cnt,4
    add     edi,48
    movaps  xmm0,.t1
    addps   xmm0,.step4
    movaps  .t1,xmm0
    dec     eax
    jnz     .nexxt
    add     ebx,.addd	 ; offset in Bspline/Bezier curv derives list
    loop    .next_seg


    mov     ecx,.cnt
    add     esp,128
    pop     ebp
ret

calc_Bspline:

; in  ebx - derives: dword float x1,y1,z1,x2,y2,z2
;				 x3,y3,z3,x4,y4,z4
;     esi - aligned t1,t2,t3,t4
; out edi - points (vertices) as dword float
;	    x1,y1,z1 x 16
;
  push	ebp
  mov	ebp,esp
  sub	esp,120
  and	ebp,-16

  .a1	 equ [ebp-16]
  .b1	 equ [ebp-32]
  .c1	 equ [ebp-48]
  .d1	 equ [ebp-64]

     ; a = 1/6*(1-3*t+3*t^2-t^3)
     ; b = 1/6*(4-6*t^2+3*t^3)
     ; c = 1/6*(1+3*t+3t^2-3t^3)
     ; d = 1/6*(t^3)


  movaps  xmm7,[const1]
  movaps  xmm6,xmm7	    ; (new)  6 * 3 + 7	+ (old) 8 * 3
  addps   xmm6,xmm7	    ; 49 bytes
  addps   xmm6,xmm7
  movaps  xmm5,xmm6
  addps   xmm5,xmm5
  rcpps   xmm5,xmm5


  movaps  xmm0,xmm7 ;[const1]	  ; 8 * 7 = 56 bytes
  movaps  xmm1,[esi]
  movaps  xmm2,xmm1
  mulps   xmm2,xmm2
  movaps  xmm3,xmm2
  mulps   xmm3,xmm1
  mulps   xmm2,xmm6 ;[const3]
  mulps   xmm1,xmm6 ;[const3]
 ; addps   xmm6,xmm7
  subps   xmm0,xmm1
  addps   xmm0,xmm2
  subps   xmm0,xmm3
  mulps   xmm0,xmm5 ;[constrecipr6]
  movaps  .a1,xmm0
  movaps  xmm0,[const4]  ; unchanged
  subps   xmm0,xmm2
  subps   xmm0,xmm2
  movaps  xmm4,xmm3
  mulps   xmm4,xmm6 ;[const3]
  addps   xmm0,xmm4
  mulps   xmm0,xmm5 ;[constrecipr6]
  movaps  .b1,xmm0
  movaps  xmm0,xmm7 ;[const1]
  addps   xmm0,xmm1
  addps   xmm0,xmm2
  subps   xmm0,xmm4
  mulps   xmm0,xmm5 ;[constrecipr6]
  movaps  .c1,xmm0
  mulps   xmm3,xmm5 ;[constrecipr6]
  movaps  .d1,xmm3





  movss   xmm0,[ebx]  ;[p1x]
  shufps  xmm0,xmm0,0
  mulps   xmm0,.a1	 ;   px = a*x1 + b*x2 + c*x4 + d*x4
  movss   xmm1,[ebx+12] ;[p2x]
  shufps  xmm1,xmm1,0
  mulps   xmm1,.b1
  movss   xmm2,[ebx+24] ;[p3x]
  shufps  xmm2,xmm2,0
  mulps   xmm2,.c1
  movss   xmm3,[ebx+36]  ;[p4x]
  shufps  xmm3,xmm3,0
  mulps   xmm3,.d1
  addps   xmm0,xmm1
  addps   xmm2,xmm3
  addps   xmm0,xmm2
  movss   [edi],xmm0	;  4 x coordinates
  shufps  xmm0,xmm0,00111001b
  movss   [edi+12],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+24],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+36],xmm0



  movss   xmm0,[ebx+4]	 ;[p1y]
  shufps  xmm0,xmm0,0
  mulps   xmm0,.a1	 ;   py = a*y1 + b*y2 + c*py3 + d*y4
  movss   xmm1,[ebx+16]  ;[p2y]
  shufps  xmm1,xmm1,0
  mulps   xmm1,.b1
  movss   xmm2,[ebx+28]  ;[p3y]
  shufps  xmm2,xmm2,0
  mulps   xmm2,.c1
  movss   xmm3,[ebx+40] ;;[p4y]
  shufps  xmm3,xmm3,0
  mulps   xmm3,.d1
  addps   xmm0,xmm1
  addps   xmm2,xmm3
  addps   xmm0,xmm2
  movss   [edi+4],xmm0	  ;  4 x coordinates
  shufps  xmm0,xmm0,00111001b
  movss   [edi+16],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+28],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+40],xmm0


  movss   xmm7,[ebx+8]	;[p1z]	; z coords
  shufps  xmm7,xmm7,0
  mulps   xmm7,.a1
  movss   xmm6,[ebx+20] ;[p2z]
  shufps  xmm6,xmm6,0
  mulps   xmm6,.b1
  movss   xmm5,[ebx+32] ;[p3z]
  shufps  xmm5,xmm5,0
  mulps   xmm5,.c1
  movss   xmm4,[ebx+44]   ;[p4z]
  shufps  xmm4,xmm4,0
  mulps   xmm4,.d1
  addps   xmm4,xmm5
  addps   xmm6,xmm7
  addps   xmm4,xmm6
  movss   [edi+8],xmm4	  ;  4 x coordinates
  shufps  xmm4,xmm4,00111001b
  movss   [edi+20],xmm4
  shufps  xmm4,xmm4,00111001b
  movss   [edi+32],xmm4
  shufps  xmm4,xmm4,00111001b
  movss   [edi+44],xmm4

  add	  esp,120
  pop	  ebp
ret

calc_bezier_curve:
; in  ebx - derives: dword float x1,y1,z1,x2,y2,z2
;				 x3,y3,z3,x4,y4,z4
;     esi - aligned t1,t2,t3,t4
; out edi - points (vertices) as dword float
;	    x1,y1,z1 x 16
;


; if  eax = 'bend'  - only calc bend values:	 \
;     ebx - derives, xmm0 - t value -		  \ to do
;     out:					  /
;	 edi - only one point float x, y, z	 /

  push	ebp
  mov	ebp,esp
  sub	esp,120
  and	ebp,-16

  .a1	equ [ebp-16]
  .b1	equ [ebp-32]
  .c1	equ [ebp-48]
  .d1	equ [ebp-64]


 movaps   xmm0,[const1]
 movaps   xmm1,[esi]
 subps	  xmm0,xmm1				    ;	a  = (1-t)^3
 movaps   xmm7,xmm0				    ;	b  = 3*(1-t)^2*t
 movaps   xmm6,xmm0				    ;	c  = 3*(1-t)*t^2
 mulps	  xmm6,xmm6				    ;	d  = t^3
 mulps	  xmm7,xmm6
 movaps   .a1,xmm7
 mulps	  xmm6,[const3]
 mulps	  xmm6,[esi]
 movaps   .b1,xmm6
 mulps	  xmm0,[const3]
 mulps	  xmm1,xmm1
 mulps	  xmm0,xmm1
 movaps   .c1,xmm0
 mulps	  xmm1,[esi]
 movaps   .d1,xmm1


if 0

   push   esi
   push   edi
   push   ecx


   movss    xmm0,[esi]
   lea	    edi,.d1
   call     calc_bez_factors

   movss    xmm0,[esi+4]
   lea	    edi,.c1
   call     calc_bez_factors

   movss    xmm0,[esi+8]
   lea	    edi,.b1
   call     calc_bez_factors

   movss    xmm0,[esi+12]
   lea	    edi,.a1
   call     calc_bez_factors

   lea	    esi,.a1
   lea	    edi,.a1
   std
   mov	    ecx,4
  .llp:
   push     esi
   push     ecx
   mov	    ecx,4
 @@:
   movsd
   sub	    esi,12
   loop     @b
   pop	    ecx
   pop	    esi
   sub	    esi,4
   loop     .llp

   pop	    ecx
   pop	    edi
   pop	    esi
  cld

end if



  movss   xmm0,[ebx]  ;[Bp1x]
  shufps  xmm0,xmm0,0
  mulps   xmm0,.a1	 ;   px = a*p1x + b*p2x + c*p3x + d*p4x
  movss   xmm1,[ebx+12]  ;[Bp2x]
  shufps  xmm1,xmm1,0
  mulps   xmm1,.b1
  movss   xmm2,[ebx+24]  ;[Bp3x]
  shufps  xmm2,xmm2,0
  mulps   xmm2,.c1
  movss   xmm3,[ebx+36]  ;[Bp4x]
  shufps  xmm3,xmm3,0
  mulps   xmm3,.d1
  addps   xmm0,xmm1
  addps   xmm2,xmm3
  addps   xmm0,xmm2
  movss   [edi],xmm0	;  4 x coordinates
  shufps  xmm0,xmm0,00111001b
  movss   [edi+12],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+24],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+36],xmm0



  movss   xmm0,[ebx+4]	 ;[Bp1y]
  shufps  xmm0,xmm0,0
  mulps   xmm0,.a1	 ;   px = a*p1x + b*p2x + c*p3x + d*p4x
  movss   xmm1,[ebx+16]  ;[Bp2y]
  shufps  xmm1,xmm1,0
  mulps   xmm1,.b1
  movss   xmm2,[ebx+28]  ;[Bp3y]
  shufps  xmm2,xmm2,0
  mulps   xmm2,.c1
  movss   xmm3,[ebx+40]  ;[Bp4y]
  shufps  xmm3,xmm3,0
  mulps   xmm3,.d1
  addps   xmm0,xmm1
  addps   xmm2,xmm3
  addps   xmm0,xmm2
  movss   [edi+4],xmm0	 ;4 x coordinates
  shufps  xmm0,xmm0,00111001b
  movss   [edi+16],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+28],xmm0
  shufps  xmm0,xmm0,00111001b
  movss   [edi+40],xmm0



  movss   xmm7,[ebx+8]	 ;[Bp1z]
  shufps  xmm7,xmm7,0
  mulps   xmm7,.a1
  movss   xmm6,[ebx+20]  ;[Bp2z]
  shufps  xmm6,xmm6,0
  mulps   xmm6,.b1
  movss   xmm5,[ebx+32]  ;[Bp3z]
  shufps  xmm5,xmm5,0
  mulps   xmm5,.c1
  movss   xmm4,[ebx+44]
  shufps  xmm4,xmm4,0
  mulps   xmm4,.d1
  addps   xmm4,xmm5
  addps   xmm6,xmm7
  addps   xmm4,xmm6
  movss   [edi+8],xmm4	 ;4 x coordinates
  shufps  xmm4,xmm4,00111001b
  movss   [edi+20],xmm4
  shufps  xmm4,xmm4,00111001b
  movss   [edi+32],xmm4
  shufps  xmm4,xmm4,00111001b
  movss   [edi+44],xmm4

  add	  esp,120
  pop	  ebp

ret

draw_long_pipe_derv_lines:
; in esi - derives vertices, each derive 4 vertices,
;	   each derive vertex 3xdword float
;    ecx - vertices (!not derives!) count
;    edi - screen buffer ptr
;    eax - screen width
; derives list must be scaled and translated into screen coords

   pushad
   mov	     ebp,esp
   sub	     esp,28

	 .col	   equ dword[ebp-4]
	 .yres	   equ dword[ebp-8]
	 .xres	   equ [ebp-12]
	.scr	   equ [ebp-16] 		    ; .scr
	.zbuff	   equ [ebp-20] 		    ; .zbu
	.tex_ptr   equ [ebp-24] 		    ; .linetexptr
	.width	   equ [ebp-28] 		    ; .width

    mov       .col,0x0000ff00
    mov       .width,eax
    mov       .scr,edi
    pxor      xmm6,xmm6
    movd      xmm7,[xres_vard]
    punpcklwd xmm7,xmm6
    movq      .xres,xmm7
    mov       .tex_ptr,dword 0x0000ff00
 .aagain:
   push       ecx
   push       esi
   movlps     xmm0,[esi]
   movhps     xmm0,[esi+12]
   cvtps2dq   xmm0,xmm0
   sub	      esp,16
   movups     [esp],xmm0
   pop	      eax ebx ecx edx
   pxor       xmm6,xmm6

   movups     xmm5,.width
   movq       xmm7,.xres
   mov	      edi,plain_horizontal

   call       line_grd_tex

   pop	      esi
   pop	      ecx
   add	      esi,12
   loop       .aagain
   mov	      esp,ebp
   popad

ret

rotate_long_pipe_derv:
; rotate and translate Bspline/Bezier derives
; procedure uses some global variables

   push   ebp
   mov	  ebp,esp

   .mxs   equ  [ebp-4]

   push  dword matrix_scaled


   mov	  esi,main_rotary
   mov	  eax,[esi+8]
   mov	  ebx,[esi]
   mov	  edx,[esi+4]
   mov	  edi,.mxs

   call   make_matrixX

   mov	  esi,.mxs    ;esi - pointer to 3x3 matrix
   mov	  ebx,scale   ;ebx - ptr to scale
   call   add_scale_to_matrix


   mov	  esi,long_pipe_derv ; bssurface_derives
    ; rotate bezier surf. nodes
   mov	  edi,long_pipe_derv_rotated
   mov	  ecx,[long_pipe_segs_c]
   lea	  ecx,[ecx*3+2]
   mov	  ebx,.mxs
   call   rotary


    movdqu   xmm3,[xxadd]
    cvtdq2ps xmm3,xmm3
    mov      ecx,[long_pipe_segs_c]
    lea      ecx,[ecx*3+2]
    mov      ebx,long_pipe_derv_rotated ;bssurface_derives_rotated
  @@:
    movups   xmm1,[ebx]
    addps    xmm1,xmm3
    movlps   [ebx],xmm1
    movhlps  xmm1,xmm1
    movss    [ebx+8],xmm1
    add      ebx,12
    loop     @b

    mov      esp,ebp
    pop      ebp
ret



do_long_pipe:
; in:  esi  - ptr to curve vertices - middle points of pipe
;      ecx  - curve vertices count
;      eax  - rotary steps count as integer
;      xmm0 - radius, lowest dword float
;      ebx  - ptr to triangles list
;      edi  - ptr to pipe vertices
; out: ecx  - triangles count
;      ebx  - vertices count
; I am pretty sure that this pipe routines can be done
; more simply using cylinder equations. This can be
; shorter, faster and more nice. Feel free to make your
; own code instead mine - poor and humble.

  push ebp
  mov  ebp,esp
  sub  esp,180
  and  ebp,-16

  .curve_vert_ptr equ [ebp-4]
  .curve_vert_c   equ [ebp-8]
  .radius	  equ [ebp-16]
  .rot_steps_c	  equ [ebp-20]
  .one_deg	  equ [ebp-24]
  .vert1	  equ [ebp-40]
  .vert2	  equ [ebp-56]
  .cosinus	  equ [ebp-60]
  .sinus	  equ [ebp-64]
  .radius_vec	  equ [ebp-80]

  .counter_edi	  equ dword [ebp-84]
  .xedi 	  equ dword [ebp-88]
  .xesi 	  equ dword [ebp-92]
  .tri_list	  equ dword [ebp-96]
  .point_to_rot   equ	    [ebp-112]
  .vert_cnt	  equ dword [ebp-116]
  .counter	  equ dword [ebp-120]
  .axx		  equ dword [ebp-124]
  .mx		  equ	    [ebp-160]


  mov	.curve_vert_ptr,esi
  mov	.curve_vert_c,ecx
  mov	.tri_list,ebx
  mov	.rot_steps_c,eax
  movss .radius,xmm0
  mov	.xesi,esi
  mov	.xedi,edi


  movss    xmm0,[two_pi]
  cvtsi2ss xmm1,.rot_steps_c
  divss    xmm0,xmm1
  movss    .one_deg,xmm0
  xor	ebx,ebx
  mov	.counter,ebx
  mov	.vert_cnt,ebx
 .loop2:

  lea	ebx,.vert1
  mov	esi,.xesi
  lea	edi,[esi+12]
  call	make_vector_r
  lea	edi,.vert1
  call	normalize_vector
  lea	ebx,.vert2
  mov	esi,.xesi
  lea	edi,[esi+12]
  add	esi,24
  call	make_vector_r
  lea	edi,.vert2
  call	normalize_vector
  lea	esi,.vert1
  lea	edi,.vert2
  lea	ebx,.radius_vec
  call	cross_product
  lea	edi,.radius_vec
  call	normalize_vector
  movss  xmm1,.radius
  shufps xmm1,xmm1,0
  mulps  xmm1,.radius_vec




  movaps    .point_to_rot,xmm1


 @@:
  xor	 ebx,ebx
  mov	 .counter_edi,ebx  ; rotary counter
 .loop1:
  fninit
  fld	 dword .one_deg
  fimul  .counter_edi
  fsincos
  fstp	 dword .sinus
  fstp	 dword .cosinus
  lea	 esi,.sinus
  lea	 edi,.mx
  lea	 ebx,.vert2

  call	 make_arbitrary_mx

  lea	 esi,.point_to_rot   ; esi - point to rotate
  mov	 edi,.xedi
  mov	 ecx,1
  lea	 ebx,.mx
  call	 rotary  ;mul_matrix
  mov	 esi,.xesi
  mov	 edi,.xedi
  movups xmm0,[edi]  ; translate point by vector [esi]
  movups xmm1,[esi]
  addps  xmm0,xmm1
  movlps [edi],xmm0
  movhlps xmm0,xmm0
  movss  [edi+8],xmm0
  inc	 .vert_cnt
  add	 .xedi,12
  inc	 .counter_edi
  mov	 ecx,.counter_edi
  cmp	 ecx,.rot_steps_c
  jnz	 .loop1
  add	 .xesi,12
  inc	 .counter
  mov	 ecx,.counter
  cmp	 ecx,.curve_vert_c
  jnz	 .loop2

; do triangles list
  xor  ebx,ebx
  mov  .counter,ebx  ;18
  mov  esi,.tri_list
  mov  ebx,.rot_steps_c
  xor  eax,eax
  mov  ecx,.curve_vert_c
  sub  ecx,2
 .oop:
  push ecx
  mov  ecx,.rot_steps_c
  mov  .axx,eax  ; .axx - variable nedeed to last triangle
  dec  ecx	 ;  of turn


 @@:
  mov  dword[esi],eax
  mov  edx,eax
  add  edx,ebx
  inc  eax
  mov  dword[esi+4],eax
  mov  dword[esi+8],edx
  mov  dword[esi+16],edx
  inc  edx
  mov  dword[esi+12],edx
  mov  dword[esi+20],eax
  add  .counter,2
  add  esi,24
  loop @b

  mov  dword[esi],eax
  mov  edx,eax
  add  edx,ebx
  inc  eax
  mov  dword[esi+4],eax
  mov  dword[esi+8],edx
  mov  ecx,.axx      ; last  triangle - special cause
  mov  [esi+12],ecx
  add  ecx,ebx
  mov  [esi+16],ecx
  dec  ecx
  mov  [esi+20],ecx
  add  .counter,2
  add  esi,24
  pop  ecx
  loop	.oop

  mov  ecx,.counter
  mov  ebx,.vert_cnt

; Vertices and triangles describing pipe done.
; ecx, ebx ->  triangles count and vertices count of pipe.


  add  esp,180
  pop  ebp


ret

