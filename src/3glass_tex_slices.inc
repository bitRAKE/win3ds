; Texturing with bilinear filtering, real Phongs shading
; and glass like effect (slices buffer for object)
; parallel. Thanks to authors of 3dica tutorial.
; Moreover, I read many tutorials and articles realeased
; in internet.
; Implemented in FASM by Maciej Guba.
; http://macgub.co.pl

ROUND2 equ 10

; weighted, sorted transparency

; first stage - look at glass_tex_tri proc

glass_tex_line_sl:
; in:
;    xmm0 - normal vector 1
;    xmm1 - normal vect 2
;    xmm3 - lo -> hi tx1, ty1, z1 coords as dwords float
;    xmm5 - lo -> hi tx2, ty2, z2 coords as dwords float
;    xmm2 - lo -> hi y_min, y_max, x_min, x_max
;           as dword integers

;    eax - x1
;    ebx - x2
;    ecx - y
;    edi - screen buffer
;    esi - slices buffer filled with dd floats
;    edx - texture pointer (handle)
;    xmm6 - lowest dword x_res as integer

   push  ebp
   mov   ebp,esp
   sub   esp,204
   and   ebp,0xfffffff0

 .n1 equ [ebp-16]
 .n2 equ [ebp-32]
 .yd     equ [ebp-36]
 .xd     equ [ebp-40]
 .yf     equ [ebp-44]
 .xf     equ [ebp-48]

 .dz     equ [ebp-56]
 .dty    equ [ebp-60]
 .dtx    equ [ebp-64]


 .screen equ [ebp-188]
 .zbuff  equ [ebp-70]

 .x_max  equ [ebp-74]
 .x_min  equ [ebp-76]
 .y_max  equ [ebp-78]
 .y_min  equ [ebp-80]

 .dn     equ [ebp-96]

 .x_res  equ [ebp-100]
 .y      equ [ebp-104]
 .lx1    equ [ebp-108]
 .lx2    equ [ebp-112]

 .cnv    equ [ebp-128]

 .z1     equ [ebp-136]
 .ty1    equ [ebp-140]
 .tx1    equ [ebp-144]

 .z2     equ [ebp-152]
 .ty2    equ [ebp-156]
 .tx2    equ [ebp-160]

 .cz     equ [ebp-168]
 .cty    equ [ebp-172]
 .ctx    equ [ebp-176]

 .tx_ptr     equ [ebp-180]
 .mask_trp   equ dword[ebp-184]


        cmp    ecx,0
        jle    .end_line
        cmp    cx,[xres_var]
        jge    .end_line
        mov    .y,ecx
        packssdw xmm2,xmm2
        movdqa .y_min,xmm2
        cmp    cx,.y_min
        jl     .end_line
        cmp    cx,.y_max
        jge    .end_line          ;

        cmp     eax,ebx
        je      .end_line
        jl      @f
        xchg    eax,ebx
        movaps  xmm7,xmm0
        movaps  xmm0,xmm1
        movaps  xmm1,xmm7
        movaps  xmm7,xmm3
        movaps  xmm3,xmm5
        movaps  xmm5,xmm7
   @@:

        cmp     ax,.x_max
        jge     .end_line
        cmp     bx,.x_min
        jle     .end_line
   ;     movaps  .lv,xmm4
        movaps  .n1,xmm0
        movaps  .n2,xmm1
        mov     .lx1,eax
        mov     .lx2,ebx
        movaps  .tx1,xmm3
        movaps  .tx2,xmm5
        movd    .x_res,xmm6
        mov     .tx_ptr,edx
      ;  mov     .i16,16
        sub     ebx,eax
        cvtsi2ss xmm7,ebx
        rcpss   xmm7,xmm7
        shufps  xmm7,xmm7,0
        subps   xmm1,xmm0
        mulps   xmm1,xmm7
        movaps  .dn,xmm1
        subps   xmm5,xmm3
        mulps   xmm5,xmm7
        movaps  .dtx,xmm5



        mov      ebx,.lx1
        cmp      bx,.x_min     ; clipping on function4
        jge      @f
        movzx    eax,word .x_min
        sub      eax,ebx
        cvtsi2ss xmm7,eax
        shufps   xmm7,xmm7,0
        mulps    xmm5,xmm7
        mulps    xmm1,xmm7
        addps    xmm5,.tx1
        addps    xmm1,.n1
        movsx    eax,word .x_min
        movaps   .tx1,xmm5
        movaps   .n1,xmm1
        mov      dword .lx1,eax

      @@:
        movzx   eax,word .x_max
        cmp     .lx2,eax
        jl      @f
        mov     .lx2,eax
      @@:
        mov     eax,.x_res
        mul     dword .y
        add     eax,.lx1
        shl     eax,2
        add     edi,eax
        shl     eax,2
        add     esi,eax   ; every pixel 4 32bit float values
   ;      int3
        mov     ecx,.lx2
        sub     ecx,.lx1
        movaps  xmm2,.tx1

   .ddraw:
        xorps    xmm5,xmm5
        movaps   xmm7,.n1  ;xmm0
        dpps     xmm7,xmm7,0xff
        rsqrtps  xmm7,xmm7
        mulps    xmm7,.n1   ;xmm0
 ;       andps    xmm7,[abs_z_coof]
        movaps   .cnv,xmm7

        movaps   xmm6,xmm2
        minps    xmm6,[tex_m2]  ;    float  TEX_X-2,TEX_Y-2
        cvttps2dq xmm7,xmm6
        cvtdq2ps xmm4,xmm7
        subps    xmm6,xmm4
        movlps   .xf,xmm6
     ;    movaps   xmm5,.lv
     ; slices
        movaps    xmm3,xmm2
        shufps    xmm3,xmm3,10101010b
        movaps    xmm0,xmm3

        addps     xmm3,[aprox]
        subps     xmm0,[aprox]
        cmpnltps  xmm0,[esi]
        cmpnltps  xmm3,[esi]
        xorps     xmm0,xmm3
        movmskps  ebx,xmm0
     ;   pmovmskb  ebx,xmm0

        mov       .mask_trp,ebx

        mov      eax,lights_aligned   ; global
   ;     xorps    xmm3,xmm3
      .again_col:

        movaps   xmm0,[eax] ; calc multple lights
        dpps     xmm0,.cnv,01110111b
        xorps     xmm4,xmm4
        bt        ebx,0
        jnc       .no_reflective

        movaps    xmm4,xmm0 ; reflective particle of light equation
        mulps     xmm4,xmm4 ; only for first front slice.
        mulps     xmm4,xmm4
        mulps     xmm4,xmm4
     ;   mulps     xmm4,xmm4
        mulps     xmm4,[eax+48]
        jmp       .skp
     .no_reflective:
  ;      maxps    xmm0,xmm3  ;[the_zero]
 ;       movaps   xmm1,xmm0
        mulps    xmm0,[eax+16]
        addps    xmm4,xmm0
      .skp:
        addps    xmm4,[eax+32]
        maxps    xmm5,xmm4
        add      eax,64
        cmp      eax,lights_aligned_end
        jnz      .again_col
        minps    xmm5,[mask_255f]

          ; texture coords work
        movd     eax,xmm7
        psrldq   xmm7,4
        movd     ebx,xmm7
        shl      ebx,TEX_SHIFT
        add      eax,ebx
        shl      eax,2
        add      eax,.tx_ptr
        mov      ebx,eax
        add      ebx,TEX_X*4
        movd     xmm7,[eax]
        movd     xmm6,[eax+4]
        movd     xmm4,[ebx]
        movd     xmm3,[ebx+4]
        punpcklbw xmm7,xmm6 ;xmm7 r1 r2 g1 g2 b1 b2
        punpcklbw xmm4,xmm3 ;xmm4 r3 r4 g3 g4 b3 b4
        punpcklwd xmm7,xmm4 ;xmm7 r1 r2 r3 r4 g1 g2 g3 g4 ...
        movdqa    xmm6,xmm7
        movdqa    xmm4,xmm7
        psrldq    xmm6,4
        psrldq    xmm4,8


        pmovzxbd  xmm7,xmm7
        pmovzxbd  xmm6,xmm6
        pmovzxbd  xmm4,xmm4


     ; calc w .........
        movlps   xmm3,[the_one]  ;  broadcasted dword 1.0
        cvtdq2ps  xmm7,xmm7
        subps    xmm3,.xf
        cvtdq2ps  xmm6,xmm6
        movhps   xmm3,.xf
        cvtdq2ps  xmm4,xmm4
        movaps   xmm1,xmm3  ; 1-xf, 1-yf, xf, yf
        shufps   xmm3,xmm3,10001000b
        shufps   xmm1,xmm1,11110101b
        mulps    xmm3,xmm1


        dpps     xmm7,xmm3,0xff
        dpps     xmm6,xmm3,0xff
        dpps     xmm4,xmm3,0xff


        movlhps  xmm7,xmm6
        shufps   xmm7,xmm7,11101000b
        movlhps  xmm7,xmm4

        mulps     xmm5,xmm7
      @@:
        lea       ebx,[slices_factor1]
        mov       eax,.mask_trp
        bt        eax,0
        jc        @f
        add       ebx,16
        bt        eax,1
        jc        @f
        add       ebx,16
        bt        eax,2
        jc        @f
        add       ebx,16
        bt        eax,3
        jc        @f
        add       ebx,16
       @@:
        mulps     xmm5,[ebx]


        minps     xmm5,[word_max_f]
        cvtps2dq  xmm5,xmm5
        psrld     xmm5,8
        movd      xmm6,[edi]
        packssdw  xmm5,xmm5
        packuswb  xmm5,xmm5
        paddusb   xmm5,xmm6
        movd      [edi],xmm5
     .skip:
        add      edi,4
        add      esi,4*4
        movaps   xmm0,.n1     ; cur normal
        addps    xmm0,.dn
        addps    xmm2,.dtx
        movaps   .n1,xmm0
        dec      ecx
        jnz      .ddraw

  .end_line:
        add      esp,204
        pop      ebp

ret
