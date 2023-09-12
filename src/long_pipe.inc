; Calculating Bspline/Bezier curve procedures
; implementation in Fasm by macgub
; web    : http://macgub.co.pl



init_long_pipe_derives:
; procedure make circle using all derives vertices
; in: esi - first derive vertex
;     edi - ptr to destination derives
;     ecx - derives vertices count
;     edx <> 0 - add noise

    or  edx,edx
    jz  @f
    pushad
    call  create_noise  ; special for hrt object
    popad
  @@:

   push  ebp
   mov   ebp,esp
   sub   esp,104

   .cnt   equ dword[ebp-4]
   .one_d equ dword[ebp-8]
   .sinxlp  equ dword[ebp-12]
   .cosxlp  equ [ebp-16]
   .sinylp  equ dword[ebp-20]
   .cosylp  equ [ebp-24]
   .sinzlp  equ dword[ebp-28]
   .coszlp  equ [ebp-32]
   .mx    equ [ebp-68]
   .cnt2  equ dword[ebp-72]
   .eesi  equ dword[ebp-76]
   .eedi  equ dword[ebp-80]
   .fact1 equ [ebp-96]
   .noise equ dword[ebp-100]
  ; .fact2 equ [ebp-116]


   mov   .noise,edx


   mov   .eesi,esi
   mov   .eedi,edi
  @@:
   mov   .cnt,ecx
   or     edx,edx
   jz     @f
   shr    .cnt,3
  @@:
   shr    .cnt,1
   fninit
   fldpi
   fidiv  .cnt
   fstp   .one_d
   fldz
   fsincos
   fstp   .sinylp
   fstp   dword .cosylp
   fldz
   fsincos
   fstp   .sinzlp
   fstp   dword .coszlp

   mov      .cnt2,0
   mov      ebx,noise_buff
   mov      eax,1000
   cvtsi2ss xmm7,eax
   rcpss    xmm7,xmm7
   shufps   xmm7,xmm7,11000000b
   movups   .fact1,xmm7    ; factor1

  .bbb2:
   push     ecx
   push     ebx
   fninit
   fld      .one_d
   fimul    .cnt2
   fsincos
   fstp     .sinxlp
   fstp     dword .cosxlp


   movhps  xmm0,.coszlp
   movlps  xmm1,.cosxlp
   movlps  xmm0,.cosylp
   lea     edi,.mx
   call    make_rotation_matriX

   mov     ecx,1
   mov     esi,.eesi
   mov     edi,.eedi
   lea     ebx,.mx
   call    rotary
   pop     ebx
   cmp     .noise,0
   je      @f
   sub     edi,12
   movq    xmm0,[ebx]
   pxor    xmm1,xmm1
   pcmpgtw   xmm1,xmm0
   punpcklwd xmm0,xmm1
   cvtdq2ps  xmm0,xmm0
   movups    xmm7,.fact1
   mulps     xmm0,xmm7
   movups    xmm1,[edi]
   addps     xmm1,xmm0
   movups    [edi],xmm1
;   add       ebx,30 * 6
   add       ebx,6
 @@:
   add       .eedi,12
   pop       ecx
   inc       .cnt2
   cmp       ecx,.cnt2
   jnz       .bbb2

   mov       esp,ebp
   pop       ebp
ret

;============================================================================

calc_long_curve:
; in:
;  eax - curve one segment steps count, must be divisable by 4
;  ebx - curve segments count
;  ecx - curve derives ptr, Bspline - must end redundand
;        first two derives vertices (closed curve)
;  edx - curve_vertices ptr, must be allocated enough memory
;  esi - curve type, 0 - bezier, 1 - bspline

; out:
;  ecx - curve lenght   ??
 
    push    ebp
    mov     ebp,esp
    sub     esp,90
    and     ebp,-16

    .step4  equ [ebp-16]
    .t1     equ [ebp-32]   ; t1, t2, t3, t4
    .Bspline_one_seg_count equ dword[ebp-36]
    .pr_curve              equ dword[ebp-40]
    .addd                  equ dword[ebp-44]
    .Bspline_derives_ptr   equ dword[ebp-48]
    .init_t_value          equ [ebp-64]
    .curv_type             equ word[ebp-68]
    .cnt                   equ dword[ebp-72]


    mov      .Bspline_one_seg_count,eax
    mov      .Bspline_derives_ptr,ecx

    mov      .curv_type,si

    ; curve -  Bez or Bspline one segement steps count,
    ;     must be divisable by 4  !!

    cvtsi2ss xmm0,eax
    rcpss    xmm0,xmm0
    shufps   xmm0,xmm0,0
    movaps   xmm1,xmm0

    mov      ecx,12
    mov      edi,36
    or       esi,esi
    cmovnz   edi,ecx
    mov      .addd,edi
    push     ebx
    mov      edi,calc_Bspline
    mov      ecx,calc_bezier_curve
    mov      ebx,calc_rom_catm_spline
    or       esi,esi
    cmovnz   ecx,edi
    cmp      si,2
    cmove    ecx,ebx
    mov      .pr_curve,ecx
    pop      ebx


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
    mov      edi,edx  ;.Bspline_vertices_ptr    ; must be alloc enough mem
 .next_seg:
    movaps   xmm0,.init_t_value
    movaps   .t1,xmm0
    mov      eax,.Bspline_one_seg_count
    shr      eax,2
 .nexxt:
    pushad
    call     .pr_curve  ;calc_Bspline
    popad

    add     .cnt,4
    add     edi,48
    movaps  xmm0,.t1
    addps   xmm0,.step4
    movaps  .t1,xmm0
    dec     eax
    jnz     .nexxt
    add     ebx,.addd    ; offset in Bspline/Bezier curv derives list
    loop    .next_seg


    mov     ecx,.cnt
    add     esp,90
    pop     ebp
ret

;===========================================================================
calc_Bspline:

; in  ebx - derives: dword float x1,y1,z1,x2,y2,z2
;                                x3,y3,z3,x4,y4,z4
;     esi - aligned t1,t2,t3,t4
; out edi - points (vertices) as dword float
;           x1,y1,z1 x 16
;
  push  ebp
  mov   ebp,esp
  sub   esp,80
  and   ebp,-16

  .a1    equ [ebp-16]
  .b1    equ [ebp-32]
  .c1    equ [ebp-48]
  .d1    equ [ebp-64]

     ; a = 1/6*(1-3*t+3*t^2-t^3)
     ; b = 1/6*(4-6*t^2+3*t^3)
     ; c = 1/6*(1+3*t+3t^2-3t^3)
     ; d = 1/6*(t^3)


  movaps  xmm7,[const1]
  movaps  xmm6,xmm7         ; (new)  6 * 3 + 7  + (old) 8 * 3
  addps   xmm6,xmm7         ; 49 bytes
  addps   xmm6,xmm7
  movaps  xmm5,xmm6
  addps   xmm5,xmm5
  rcpps   xmm5,xmm5


  movaps  xmm0,xmm7      ; 8 * 7 = 56 bytes
  movaps  xmm1,[esi]
  movaps  xmm2,xmm1
  mulps   xmm2,xmm2
  movaps  xmm3,xmm2
  mulps   xmm3,xmm1
  mulps   xmm2,xmm6
  mulps   xmm1,xmm6
 ; addps   xmm6,xmm7
  subps   xmm0,xmm1
  addps   xmm0,xmm2
  subps   xmm0,xmm3
  mulps   xmm0,xmm5
  movaps  .a1,xmm0
  movaps  xmm0,[const4]  ; unchanged
  subps   xmm0,xmm2
  subps   xmm0,xmm2
  movaps  xmm4,xmm3
  mulps   xmm4,xmm6
  addps   xmm0,xmm4
  mulps   xmm0,xmm5
  movaps  .b1,xmm0
  movaps  xmm0,xmm7
  addps   xmm0,xmm1
  addps   xmm0,xmm2
  subps   xmm0,xmm4
  mulps   xmm0,xmm5
  movaps  .c1,xmm0
  mulps   xmm3,xmm5
  movaps  .d1,xmm3

  call    crv

  add       esp,80
  pop       ebp
ret
;===========================================================================
calc_rom_catm_spline:
;calc_Bspline:
; in  ebx - derives: dword float x1,y1,z1,x2,y2,z2
;                                x3,y3,z3,x4,y4,z4
;     esi - aligned t1,t2,t3,t4
; out edi - points (vertices) as dword float
;           x1,y1,z1 x 16
;  in sec cause:
;     if eax  = 'of' calc only factors
;  out sec cause:
;        xmm0 = a1 b1 c1 d1 as 4 floats
  push  ebp
  mov   ebp,esp
  sub   esp,84
  and   ebp,-16

  .a1    equ [ebp-16]
  .b1    equ [ebp-32]
  .c1    equ [ebp-48]
  .d1    equ [ebp-64]
  .mark  equ [ebp-68]

     ; a = -t^3 + 2t^2 - t
     ; b = 3t^3 - 5t^2 + 2t
     ; c = -3t^3 + 4t^2 + t
     ; d = t^3

  mov      .mark,eax
  movaps   xmm0,[esi]
  movaps   xmm1,xmm0
  movaps   xmm2,xmm0     ; xm2 = t
  mulps    xmm0,xmm0     ; xm0 = t^2
  movaps   xmm5,[const3] ; xm5 = 3
  movaps   xmm4,[f2x4]   ; xm4 = 2
  mulps    xmm1,xmm0     ; xm1 = t^3
  movaps   xmm3,xmm1     ; xm3 = t^3
  rcpps    xmm7,xmm4     ; xm7 = 0.5
  movaps   xmm6,xmm0     ; xm6 = t^2
  subps    xmm3,xmm0
  mulps    xmm3,xmm7
  movaps   .d1,xmm3

  mulps    xmm0,xmm4
  subps    xmm0,xmm1
  subps    xmm0,xmm2
  mulps    xmm0,xmm7
  movaps   .a1,xmm0
  movaps   xmm2,xmm4 ; xm2 = 2
  mulps    xmm1,xmm5 ; xm1 = t^3 * 3
  addps    xmm2,xmm1
  addps    xmm5,xmm4 ; xm5 = 5
  mulps    xmm5,xmm6 ; xm5 = 5 * t^2
  subps    xmm2,xmm5
  mulps    xmm2,xmm7
  movaps   .b1,xmm2
  addps    xmm4,xmm4 ; xm4 = 4
  mulps    xmm4,xmm6 ; xm4 = 4 * t^2
  subps    xmm4,xmm1
  addps    xmm4,[esi]
  mulps    xmm4,xmm7
  movaps   .c1,xmm4
  cmp      dword .mark,'of'  ;    - only factors
  je       .f2

  call     crv
  jmp      .end
 .f2:
  push     dword .d1 dword .c1 dword .b1 dword .a1
  movups    xmm0,[esp]
  add       esp,16
 .end:
  add      esp,84
  pop      ebp
ret
;==================================================================

;==================================================================
calc_bezier_curve:
; in  ebx - derives: dword float x1,y1,z1,x2,y2,z2
;                                x3,y3,z3,x4,y4,z4
;     esi - aligned t1,t2,t3,t4
; out edi - points (vertices) as dword float
;           x1,y1,z1 x 16
;


; if  eax = 'bend'  - only calc bend values:     \
;     ebx - derives, xmm0 - t value -             \ to do
;     out:                                        /
;        edi - only one point float x, y, z      /

  push  ebp
  mov   ebp,esp
  sub   esp,80
  and   ebp,-16

;  .cnt  equ dword[ebp-84]

  .a1   equ [ebp-16]
  .b1   equ [ebp-32]
  .c1   equ [ebp-48]
  .d1   equ [ebp-64]

 movaps   xmm0,[const1]
 movaps   xmm1,[esi]
 subps    xmm0,xmm1                                 ;   a  = (1-t)^3
 movaps   xmm7,xmm0                                 ;   b  = 3*(1-t)^2*t
 movaps   xmm6,xmm0                                 ;   c  = 3*(1-t)*t^2
 mulps    xmm6,xmm6
 movaps   xmm5,[const3]                             ;   d  = t^3
 mulps    xmm7,xmm6
 movaps   .a1,xmm7

 mulps    xmm6,xmm5 ;[const3]
 mulps    xmm6,[esi]
 movaps   .b1,xmm6
 mulps    xmm0,xmm5 ;[const3]
 mulps    xmm1,xmm1
 mulps    xmm0,xmm1
 movaps   .c1,xmm0
 mulps    xmm1,[esi]
 movaps   .d1,xmm1


if 0

   push   esi
   push   edi
   push   ecx

   xor      ecx,ecx
 .BB:
   push     ecx
   shl      ecx,2
   mov      .cnt,ecx
   movss    xmm0,[esi+ecx]
   lea      edi,.d1
   add      edi,ecx
   call     calc_bez_factors

   mov      ecx,.cnt
   movss    xmm0,[esi+ecx]
   lea      edi,.c1
   add      edi,ecx
   call     calc_bez_factors

   mov      ecx,.cnt
   movss    xmm0,[esi+ecx]
   lea      edi,.b1
   add      edi,ecx
   call     calc_bez_factors

   mov      ecx,.cnt
   movss    xmm0,[esi+ecx]
   lea      edi,.a1
   add      edi,ecx
   call     calc_bez_factors
   pop      ecx
   inc      ecx
   cmp      ecx,4
   jnz      .BB
   lea      esi,.a1
   lea      edi,.a1
   std
   mov      ecx,4
  .llp:
   push     esi
   push     ecx
   mov      ecx,4
 @@:
   movsd
   sub      esi,12
   loop     @b
   pop      ecx
   pop      esi
   sub      esi,4
   loop     .llp

   pop      ecx
   pop      edi
   pop      esi
  cld

end if

  call    crv
  add     esp,80
  pop     ebp

ret
;=========================================================
crv:
  .a1    equ [ebp-16]
  .b1    equ [ebp-32]
  .c1    equ [ebp-48]
  .d1    equ [ebp-64]


  movups  xmm0,[ebx]
  movups  xmm2,[ebx+24]
  movaps  xmm1,xmm0
  movaps  xmm3,xmm2
  shufps  xmm0,xmm0,0
  shufps  xmm1,xmm1,11111111b
  shufps  xmm2,xmm2,0
  shufps  xmm3,xmm3,11111111b
  mulps   xmm0,.a1       ;   px = a*x1 + b*x2 + c*x4 + d*x4
  mulps   xmm1,.b1
  mulps   xmm2,.c1
  mulps   xmm3,.d1
  addps   xmm0,xmm1
  addps   xmm2,xmm3
  addps   xmm0,xmm2
  movaps  xmm7,xmm0
  movhlps xmm6,xmm0

  movups  xmm0,[ebx+4]   ;[p1y]
  movups  xmm2,[ebx+28]
  movaps  xmm1,xmm0
  movaps  xmm3,xmm2
  shufps  xmm0,xmm0,0
  shufps  xmm1,xmm1,11111111b
  shufps  xmm2,xmm2,0
  shufps  xmm3,xmm3,11111111b
  mulps   xmm0,.a1       ;   px = a*x1 + b*x2 + c*x4 + d*x4
  mulps   xmm1,.b1
  mulps   xmm2,.c1
  mulps   xmm3,.d1                          ;   py = a*y1 + b*y2 + c*py3 + d*y4
  addps     xmm0,xmm1
  addps     xmm2,xmm3
  addps     xmm0,xmm2
  punpckldq xmm7,xmm0
  movhlps   xmm0,xmm0
  punpckldq xmm6,xmm0


  movups  xmm0,[ebx+8]   ;[p1y]
  movups  xmm2,[ebx+32]
  movaps  xmm1,xmm0
  movaps  xmm3,xmm2
  shufps  xmm0,xmm0,0
  shufps  xmm1,xmm1,11111111b
  shufps  xmm2,xmm2,0
  shufps  xmm3,xmm3,11111111b
  mulps   xmm0,.a1       ;   px = a*x1 + b*x2 + c*x4 + d*x4
  mulps   xmm1,.b1
  mulps   xmm2,.c1
  mulps   xmm3,.d1

                          ;   py = a*y1 + b*y2 + c*py3 + d*y4
  addps     xmm0,xmm1
  addps     xmm2,xmm3
  addps     xmm0,xmm2
  movhlps   xmm5,xmm7
  movhlps   xmm4,xmm6
  movlhps   xmm4,xmm6
  movlhps   xmm7,xmm0
  shufps    xmm5,xmm0,11010100b
  movups    [edi],xmm7
  movups    [edi+12],xmm5
  movaps    xmm6,xmm0
  movhlps   xmm6,xmm4
  movups    [edi+24],xmm6
  movlps    [edi+36],xmm4


  shufps    xmm0,xmm0,11111111b
  movss     [edi+44],xmm0


ret
;=================================================================

draw_long_pipe_derv_lines:
; in esi - derives vertices, each derive 4 vertices,
;          each derive vertex 3xdword float
;    ecx - vertices (!not derives!) count
;    edi - screen buffer ptr
;    eax - screen width
; derives list must be scaled and translated into screen coords

   pushad
   mov       ebp,esp
   sub       esp,28

         .col      equ dword[ebp-4]
         .yres     equ dword[ebp-8]
         .xres     equ [ebp-12]
        .scr       equ [ebp-16]                     ; .scr
        .zbuff     equ [ebp-20]                     ; .zbu
        .tex_ptr   equ [ebp-24]                     ; .linetexptr
        .width     equ [ebp-28]                     ; .width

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
   sub        esp,16
   movups     [esp],xmm0
   pop        eax ebx ecx edx
   pxor       xmm6,xmm6

   movups     xmm5,.width
   movq       xmm7,.xres
   mov        edi,plain_horizontal

   call       line_grd_tex

   pop        esi
   pop        ecx
   add        esi,12
   loop       .aagain
   mov        esp,ebp
   popad

ret
;======================================================================
rotate_long_pipe_derv:
; rotate and translate Bspline/Bezier derives
; procedure uses some global variables

   push   ebp
   mov    ebp,esp

   .mxs   equ  [ebp-4]


   push  dword matrix_scaled



   mov    esi,main_rotary
   mov    eax,[esi+8]
   mov    ebx,[esi]
   mov    edx,[esi+4]
   mov    edi,.mxs

   call   make_matrixx

   mov    esi,.mxs    ;esi - pointer to 3x3 matrix
   mov    ebx,scale   ;ebx - ptr to scale
   call   add_scale_to_matrix


   mov    esi,long_pipe_derv ; bssurface_derives
    ; rotate bezier surf. nodes
   mov    edi,long_pipe_derv_rotated
   mov    ecx,[long_pipe_segs_c]
   lea    ecx,[ecx*3+2]
   mov    ebx,.mxs
   call   rotary


    movdqu   xmm3,[xxadd]
    cvtdq2ps xmm3,xmm3
    andps    xmm3,[zero_hgst]
    mov      ecx,[long_pipe_segs_c]
    lea      ecx,[ecx*3+2]
    mov      ebx,long_pipe_derv_rotated ;bssurface_derives_rotated
  @@:
    movups   xmm1,[ebx]
    addps    xmm1,xmm3
    movups   [ebx],xmm1
    add      ebx,12
    loop     @b

    mov      esp,ebp
    pop      ebp
ret

;======================================================================

do_long_pipe:
; in:  esi  - ptr to curve vertices - middle points of pipe
;      ecx  - curve vertices count
;      eax  - rotary steps count as integer
;      edx  = 'sold' - do object with wall based on rotated curve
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
  sub  esp,199
  and  ebp,-16

  .normalize      equ dword[ebp-4]
  .curve_vert_c   equ [ebp-8]
  .radius         equ [ebp-16]
  .rot_steps_c    equ [ebp-20]
  .one_deg        equ [ebp-24]
  .vert1          equ [ebp-40]
  .vert2          equ [ebp-56]
  .cosinus        equ [ebp-60]
  .sinus          equ [ebp-64]
  .radius_vec     equ [ebp-80]

  .counter_edi    equ dword [ebp-84]
  .xedi           equ dword [ebp-88]
  .xesi           equ dword [ebp-92]
  .tri_list       equ dword [ebp-96]
  .point_to_rot   equ       [ebp-112]
  .vert_cnt       equ dword [ebp-116]
  .counter        equ dword [ebp-120]
  .axx            equ dword [ebp-124]
  .flag           equ byte  [ebp-125]

  .mx             equ       [ebp-161]
  .vert3          equ       [ebp-177]

  mov       .normalize,normalize_vector
;  xor       edx,edx
  movzx      edx,[lpipe_flag]
  mov       .flag,dl   ; object with wall based on rotated spline
 .ff:
  mov      .curve_vert_c,ecx
  mov      .tri_list,ebx
  mov      .rot_steps_c,eax
  movss    .radius,xmm0
  mov      .xesi,esi
  mov      .xedi,edi

  movss    xmm0,[two_pi]
  cvtsi2ss xmm1,.rot_steps_c
  divss    xmm0,xmm1
  movss    .one_deg,xmm0
  xor      ebx,ebx
  mov      .counter,ebx
  mov      .vert_cnt,ebx

  xorps     xmm0,xmm0
  or        eax,-1
  cvtsi2ss  xmm0,eax
  shufps    xmm0,xmm0,11001111b
  movups    .vert3,xmm0

  cmp       dl,3
  jne       .loop2
  shufps    xmm0,xmm0,11111011b
  movups    .vert2,xmm0
;  jmp       .mxL

 .loop2:
  mov       esi,.xesi
  movups    xmm1,[esi]
  cmp       .flag,3
  je        .po_tr
;  xorps     xmm0,xmm0
;  or        eax,-1
;  cvtsi2ss  xmm0,eax
;  shufps    xmm0,xmm0,11001111b
;  movups    .vert2,xmm0
;  movaps    xmm2,xmm1
;  movhlps   xmm3,xmm1
;  shufps    xmm2,xmm2,11100001b
;  maxps     xmm2,xmm1
;  ucomiss   xmm2,xmm3        ; i am not sure if this
;  jnb       .f2              ; pipe is more smooth...
;  shufps    xmm0,xmm0,11111011b
;  movups    .vert2,xmm0
;.f2:
  lea      ebx,.vert1
  mov      esi,.xesi
  lea      edi,[esi+12]
  call     make_vector_r
  lea      edi,.vert1
  call     .normalize  ;_vector

  lea      ebx,.vert2
  mov      esi,.xesi
  lea      edi,[esi+12]
  add      esi,24
  call     make_vector_r
  lea      edi,.vert2
  call     .normalize ;_vector

  lea      esi,.vert1
  lea      edi,.vert3
  lea      ebx,.radius_vec
  call     cross_product

  lea      edi,.radius_vec
  call     .normalize  ;_vector

  lea      esi,.vert2
  lea      edi,.radius_vec
  lea      ebx,.vert1
  call     cross_product

  lea      edi,.vert1
  call     .normalize  ;_vector

  movss    xmm1,.radius
  movups   xmm2,.vert1
  shufps   xmm1,xmm1,0
  mulps    xmm1,xmm2 ;.vert2

 .po_tr:

  movaps   .point_to_rot,xmm1

  xor    ebx,ebx
  mov    .counter_edi,ebx  ; rotary counter
 .loop1:
  fninit
  fld    dword .one_deg
  fimul  .counter_edi
  fsincos
  fstp   dword .sinus
  fstp   dword .cosinus
  lea    esi,.sinus
  lea    edi,.mx
  lea    ebx,.vert2

  call   make_arbitrary_mx

  lea    esi,.point_to_rot   ; esi - point to rotate
  mov    edi,.xedi
  mov    ecx,1
  lea    ebx,.mx
  call   rotary  ;mul_matrix
  mov    esi,.xesi
  mov    edi,.xedi
  movups xmm0,[edi]  ; translate point by vector [esi]
  movups xmm1,[esi]
  addps  xmm0,xmm1
  movlps [edi],xmm0
  movhlps xmm0,xmm0
  movss  [edi+8],xmm0
  inc    .vert_cnt
  add    .xedi,12
  inc    .counter_edi
  mov    ecx,.counter_edi
  cmp    ecx,.rot_steps_c
  jnz    .loop1
  add    .xesi,12
  inc    .counter
  mov    ecx,.counter
  cmp    ecx,.curve_vert_c
  jnz    .loop2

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
  dec  ecx       ;  of turn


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
  loop  .oop

  mov  ecx,.counter
  mov  ebx,.vert_cnt

; Vertices and triangles describing pipe done.
; ecx, ebx ->  triangles count and vertices count of pipe.


  add  esp,199
  pop  ebp


ret

