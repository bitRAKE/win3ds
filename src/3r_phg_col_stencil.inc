; Real Phongs shading implemented if flat assembler
; by Maciej Guba.
; http://macgub.co.pl

ROUND2 equ 10
real_phong_tri_col_stencil:
;----Procedure render Phongs shaded triangle with -------
;----arbitrary color given. Only front pixels of tri have
;----specular coponent of light.  -----------------------
;----I normalize normal vector in every pixel -----------
;------------------in - eax - x1 shl 16 + y1 ------------
;---------------------- ebx - x2 shl 16 + y2 ------------
;---------------------- ecx - x3 shl 16 + y3 ------------
;---------------------- esi - pointer to Z-buffer filled-
;----------------------   with dd float variables--------
;---------------------- edi - pointer to screen buffer---
;---------------------- xmm0 - 1st normal vector --------
;---------------------- xmm1 - 2cond normal vector ------
;---------------------- xmm2 - 3rd normal vector --------
;---------------------- xmm3 - normalized light vector --
;---------------------- xmm4 - lo -> hi z1, z2, z3 coords
;----------------------  as dwords floats ---------------
;---------------------- xmm5 - lo -> hi y_min, y_max, ---
;----------------------  x_min, x_max as dword integers -
;---------------------- mm0 - color dword 0x00rrggbb-----
;---------------------- mm1 - stencil buff ptr-----------
;---------------------- stack - no parameters -----------
;--------------------------------------------------------
;----------------- procedure don't save registers !! ----




  push  ebp
  mov   ebp,esp
  sub   esp,512
  and   ebp,-16

  .1_nv equ [ebp-16]
  .2_nv equ [ebp-32]
  .3_nv equ [ebp-48]
  .l_v  equ [ebp-64]
  .z3   equ [ebp-72]
  .z2   equ [ebp-76]
  .z1   equ [ebp-80]
  .x1   equ [ebp-82]
  .y1   equ [ebp-84]
  .x2   equ [ebp-86]
  .y2   equ [ebp-88]
  .x3   equ [ebp-90]
  .y3   equ [ebp-92]
  .hlp1 equ [ebp-94]
  .Zbuf equ [ebp-96]
  .x_max equ  [ebp-100]
  .x_min equ  [ebp-104]
  .y_max equ  [ebp-108]
  .y_min equ  [ebp-112]
  .screen equ [ebp-116]
  .dx12   equ [ebp-120]
  .dx13   equ [ebp-124]
  .dx23   equ [ebp-128]

  .dn12   equ [ebp-144]
  .dn13   equ [ebp-160]
  .dn23   equ [ebp-176]
  .dz12   equ [ebp-180]
  .dz13   equ [ebp-184]
  .dz23   equ [ebp-188]

  .cnv1   equ [ebp-208]  ; cur normal vectors
  .cnv2   equ [ebp-224]
  .cz2    equ [ebp-228]
  .cz1    equ [ebp-232]





 .sort3:                  ; sort triangle coordinates...
       cmp     ax,bx
       jle     .sort1
       xchg    eax,ebx
       shufps  xmm4,xmm4,11100001b
       movaps  xmm6,xmm0
       movaps  xmm0,xmm1
       movaps  xmm1,xmm6


 .sort1:
       cmp      bx,cx
       jle      .sort2
       xchg     ebx,ecx
       shufps   xmm4,xmm4,11011000b
       movaps   xmm6,xmm1
       movaps   xmm1,xmm2
       movaps   xmm2,xmm6

       jmp .sort3

 .sort2:

   movaps .z1,xmm4
   mov    .y1,eax
   mov    .y2,ebx
   mov    .y3,ecx




   movdqa   .y_min,xmm5


   movaps   .1_nv,xmm0
   movaps   .2_nv,xmm1
   movaps   .3_nv,xmm2
   movaps   .l_v,xmm3

        xorps     xmm2,xmm2
        xorps     xmm4,xmm4
        movups    xmm0,.y3
        movups    xmm3,.hlp1
        psrld     xmm0,16   ; cut
        psrld     xmm3,16

        pcmpgtw   xmm4,xmm0
        pcmpgtw   xmm2,xmm3

        pslldq    xmm4,2
        pslldq    xmm2,2

        por       xmm0,xmm4   ;x
        por       xmm3,xmm3   ;y

        movaps    xmm2,xmm0
        movaps    xmm4,xmm3

        shufps    xmm0,xmm0,11101001b
        shufps    xmm2,xmm2,11010000b
        shufps    xmm3,xmm3,11101001b
        shufps    xmm4,xmm4,11010000b

        psubd     xmm2,xmm0
        psubd     xmm4,xmm3


        cvtdq2ps  xmm2,xmm2
        cvtdq2ps  xmm4,xmm4



        mov       eax,1 shl ROUND2
        cvtsi2ss  xmm5,eax
        shufps    xmm5,xmm5,0

        mulps     xmm2,xmm5
        rcpps     xmm4,xmm4
        mulps     xmm2,xmm4
        cvtps2dq  xmm2,xmm2
        movdqa    .dx23,xmm2

        movaps   xmm0,.2_nv
        subps    xmm0,.1_nv
        movaps   xmm6,xmm4
        shufps   xmm6,xmm6,10101010b
        mulps    xmm0,xmm6
        movaps   .dn12,xmm0

        movaps   xmm5,.z1
        movaps   xmm1,.z1
        shufps   xmm5,xmm5,11011010b
        shufps   xmm1,xmm1,11000001b
        subps    xmm5,xmm1
        mulps    xmm5,xmm4
        movups   .dz23,xmm5


        movaps   xmm0,.3_nv
        subps    xmm0,.1_nv
        movaps   xmm6,xmm4
        shufps   xmm6,xmm6,01010101b
        mulps    xmm0,xmm6
        movaps   .dn13,xmm0

        movaps   xmm0,.3_nv
        subps    xmm0,.2_nv
        movaps   xmm6,xmm4
        shufps   xmm6,xmm6,0
        mulps    xmm0,xmm6
        movaps   .dn23,xmm0



       movsx   eax,word .x1
       shl     eax,ROUND2
       mov     ebx,eax
       mov     edx,.z1
       mov     .cz1,edx
       mov     .cz2,edx
       movaps  xmm0,.1_nv
       movaps  .cnv1,xmm0
       movaps  .cnv2,xmm0


       movsx    ecx,word .y1
       cmp      cx,.y2

       jge      .rpt_loop1_end

    .rpt_loop1:
       pushad

       movaps   xmm2,.y_min
       movaps   xmm0,.cnv1
       movaps   xmm1,.cnv2
       movlps   xmm3,.cz1
       movaps   xmm4,.l_v
       sar      ebx,ROUND2
       sar      eax,ROUND2

       call     real_phg_line_col

       popad
       movaps   xmm0,.cnv1
       movaps   xmm1,.cnv2
       movss    xmm2,.cz1
       movss    xmm3,.cz2
       addps    xmm0,.dn13
       addps    xmm1,.dn12
       addss    xmm2,.dz13
       addss    xmm3,.dz12
       add      eax,.dx13
       add      ebx,.dx12

       movaps   .cnv1,xmm0
       movaps   .cnv2,xmm1
       movss    .cz1,xmm2
       movss    .cz2,xmm3

       inc      ecx
       cmp      cx,.y2
       jl       .rpt_loop1





   .rpt_loop1_end:
       movsx    ecx,word .y2
       cmp      cx,.y3
       jge      .rpt_loop2_end

       movsx    ebx,word .x2                    ; eax - cur x1
       shl      ebx,ROUND2                 ; ebx - cur x2
       push     dword .z2
       pop      dword .cz2
       movaps   xmm0,.2_nv
       movaps   .cnv2,xmm0


     .rpt_loop2:
       pushad

       movaps   xmm2,.y_min
       movaps   xmm0,.cnv1
       movaps   xmm1,.cnv2
       movlps   xmm3,.cz1
       movaps   xmm4,.l_v
       sar      ebx,ROUND2
       sar      eax,ROUND2

       call     real_phg_line_col

       popad
       movaps   xmm0,.cnv1
       movaps   xmm1,.cnv2
       movss    xmm2,.cz1
       movss    xmm3,.cz2
       addps    xmm0,.dn13
       addps    xmm1,.dn23
       addss    xmm2,.dz13
       addss    xmm3,.dz23
       add      eax,.dx13
       add      ebx,.dx23

       movaps   .cnv1,xmm0
       movaps   .cnv2,xmm1
       movss    .cz1,xmm2
       movss    .cz2,xmm3

       inc      ecx
       cmp      cx,.y3
       jl       .rpt_loop2

    .rpt_loop2_end:

      add   esp,512
      pop   ebp

ret

real_phg_line_col:
; in:
;    xmm0 - normal vector 1
;    xmm1 - normal vect 2
;    xmm3 - lo -> hi z1, z2 coords as dwords floats
;    xmm2 - lo -> hi y_min, y_max, x_min, x_max
;           as dword integers
;    xmm4 - normalized light vector
;    mm0 - col 0x00rrggbb
;    mm1 - stencil of front pixels ptr
;    eax - x1
;    ebx - x2
;    ecx - y
;    edi - screen buffer
;    esi - z buffer filled with dd floats

   push  ebp
   mov   ebp,esp
   sub   esp,256
   sub   ebp,16
   and   ebp,0xfffffff0

 .n1 equ [ebp-16]
 .n2 equ [ebp-32]
 .lv equ [ebp-48]
 .lx1 equ [ebp-52]
 .lx2 equ [ebp-56]
 .z2 equ [ebp-60]
 .z1 equ [ebp-64]
 .screen equ [ebp-68]
 .zbuff  equ [ebp-72]
 .x_max  equ [ebp-74]
 .x_min  equ [ebp-76]
 .y_max  equ [ebp-78]
 .y_min  equ [ebp-80]
 .dn     equ [ebp-96]
 .dz     equ [ebp-100]
 .y      equ [ebp-104]
 .cnv    equ [ebp-128]
 .col    equ [ebp-144]
 .stencil equ [ebp-148]
 .dot_pr equ [ebp-176]

        mov    .y,ecx
        packssdw xmm2,xmm2
        movq   .y_min,xmm2
        cmp    cx,.y_min
        jl     .end_rp_line
        cmp    cx,.y_max
        jge    .end_rp_line          ;

        cmp     eax,ebx
        je      .end_rp_line
        jl      @f
        xchg    eax,ebx
        movaps  xmm7,xmm0
        movaps  xmm0,xmm1
        movaps  xmm1,xmm7
        shufps  xmm3,xmm3,11100001b
   @@:

        cmp     ax,.x_max
        jge     .end_rp_line
        cmp     bx,.x_min
        jle     .end_rp_line
        movaps  .lv,xmm4
        movaps  .n1,xmm0
        movaps  .n2,xmm1
        mov     .lx1,eax
        mov     .lx2,ebx
        movlps  .z1,xmm3

        sub     ebx,eax
        cvtsi2ss xmm7,ebx
        rcpss   xmm7,xmm7
        shufps  xmm7,xmm7,0
        subps   xmm1,xmm0
        mulps   xmm1,xmm7
        movaps  .dn,xmm1
        psrldq  xmm3,4
        subss   xmm3,.z1
        mulss   xmm3,xmm7
        movss   .dz,xmm3



        mov      ebx,.lx1
        cmp      bx,.x_min     ; clipping on function4
        jge      @f
        movzx    eax,word .x_min
        sub      eax,ebx
        cvtsi2ss xmm7,eax
        shufps   xmm7,xmm7,0
        mulss    xmm3,xmm7
        mulps    xmm1,xmm7
        addss    xmm3,.z1
        addps    xmm1,.n1
        movsx    eax,word .x_min
        movss    .z1,xmm3
        movaps   .n1,xmm1
        mov      dword .lx1,eax

      @@:
        movzx   eax,word .x_max
        cmp     .lx2,eax
        jl      @f
        mov     .lx2,eax
      @@:
        movzx   eax,word[xres_var]
        mul     dword .y
      ;  mov     edx,.x1
        add     eax,.lx1
        shl     eax,2
        movd    .stencil,mm1
        add     edi,eax
        add     esi,eax
        add     .stencil,eax

        mov     ecx,.lx2
        sub     ecx,.lx1
  ;      cmp     ecx,2000
  ;      jl      @f
  ;      int3
  ;   @@:

        movq2dq   xmm3,mm0
        punpcklbw xmm3,[the_zero]
        punpcklwd xmm3,[the_zero]
        cvtdq2ps  xmm3,xmm3
        movaps    .col,xmm3

        movaps  xmm0,.n1
        movss   xmm2,.z1

   .ddraw:
        movss    xmm7,xmm2
        cmpnltss xmm7,dword[esi]
        movd     eax,xmm7
        or       eax,eax
        jnz      .skip
        movss    [esi],xmm2
        movaps   xmm7,xmm0
        mulps    xmm7,xmm7 ; normalize
        haddps   xmm7,xmm7
        haddps   xmm7,xmm7
        rsqrtps  xmm7,xmm7
        mulps    xmm7,xmm0
        movaps   .cnv,xmm7

        mov      edx,lights_aligned    ; lights - global variable
        xorps    xmm1,xmm1     ; instead global can be used .lv - light vect.
      .again_col:
        movaps    xmm7,[edx]
        andps     xmm7,[zero_hgst_dd]  ; global

        mulps    xmm7,.cnv  ;.lv  ; last dword should be zeroed
        haddps   xmm7,xmm7
        haddps   xmm7,xmm7
        movups   .dot_pr,xmm7 ; broadcasted dot product

        mov    ebx,.stencil
        movss  xmm3,xmm2
        movss  xmm5,xmm2
        addss  xmm3,[aprox]
        subss  xmm5,[aprox]
        cmpnltss  xmm3,dword[ebx]
        cmpnltss  xmm5,dword[ebx]
        xorps     xmm3,xmm5
        xorps     xmm5,xmm5
        movd      eax,xmm3
        cmp       eax,-1
        je        .no_reflective

        mulps    xmm7,xmm7
        mulps    xmm7,xmm7
        mulps    xmm7,xmm7
        mulps    xmm7,[edx+48]  ;xmm6
     .no_reflective:
        movups   xmm5,.dot_pr
     ;   mulps    xmm5,xmm5
        mulps    xmm5,[edx+16]   ;xmm3
        addps    xmm5,[edx+32]
        addps    xmm5,xmm7
        mulps    xmm5,.col

        minps    xmm5,[mask_65535f]
       ; minps    xmm5,[mask_255f]; global
        maxps    xmm1,xmm5
        add      edx,64
        cmp      edx,lights_aligned_end    ; global
        jnz      .again_col
        cvtps2dq xmm1,xmm1
        packssdw xmm1,xmm1
        psrlw    xmm1,8
        packuswb xmm1,xmm1
        movd     [edi],xmm1
     .skip:
        add      edi,4
        add      esi,4
        add      dword .stencil,4
        addps    xmm0,.dn
        addss    xmm2,.dz
        sub      ecx,1
        jnz      .ddraw

  .end_rp_line:
        add      esp,256
        pop      ebp

ret
