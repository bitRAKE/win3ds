; Bilinear filtering, real Phongs shading and glass like parallel.
; Implemented in FASM by Maciej Guba.
; http://macgub.co.pl

ROUND2 equ 10

glass_tex_tri:
;----Procedure render Phongs shaded triangle with z coord
;----interpolation ( Catmull alghoritm ), each pixel is -
;----covered by texture using bilinear filtering.--------
;----This proc -> (sorting cooeficients, two calling ----
;----loops) is used as calling frame intial code for ----
;----other renedring models.. ---------------------------
;----I normalize normal vector in every pixel -----------
;-------in - eax - x1 shl 16 + y1 -----------------------
;----------- ebx - x2 shl 16 + y2 -----------------------
;----------- ecx - x3 shl 16 + y3 -----------------------
;----------- esi - pointer to stencil buffer-------------
;-----------   filled with dd float variables------------
;----------- edi  - pointer to screen buffer-------------
;----------- edx  - pointer to texture-------------------
;----------- xmm0 - 1st normal vector -------------------
;----------- xmm1 - 2cond normal vector -----------------
;----------- xmm2 - 3rd normal vector -------------------
;----------- xmm3 - tex coords tx3, ty3 as --------------
;------------------ float dwords ------------------------
;----------- xmm4 - lo -> hi z1, z2, z3 coords ----------
;-----------  as dwords floats --------------------------
;----------- xmm5 - lo -> hi y_min, y_max, --------------
;-----------  x_min, x_max as dword integers  -----------
;----------- xmm6 - tex 4 dwords lo -> hi ---------------
;-----------  tx1, ty1, tx2, ty2 as floats---------------
;----------- xmm7 - horizontal line proc address --------
;----------- (depends upon chosen rendering model) ------
;----------- stack - no parameters ----------------------
;--------------------------------------------------------
;------ procedure don't save registers !! ---------------




  push  ebp
  mov   ebp,esp
  sub   esp,380
  and   ebp,0xfffffff0
  sub   ebp,(128 +16)

  .dn12 equ [ebp+112]
  .1_nv equ [ebp+96]
  .2_nv equ [ebp+80]
  .3_nv equ [ebp+64]

  .z3   equ [ebp+56]
  .z2   equ [ebp+52]
  .z1   equ [ebp+48]

  .x1   equ [ebp+46]
  .y1   equ [ebp+44]
  .x2   equ [ebp+42]
  .y2   equ [ebp+40]
  .x3   equ [ebp+38]
  .y3   equ [ebp+36]
  .hlp  equ [ebp+34]
  .Zbuf equ [ebp+32]

  .x_max equ  [ebp+28]
  .x_min equ  [ebp+24]
  .y_max equ  [ebp+20]
  .y_min equ  [ebp+16]
  .l_ptr  equ dword [ebp+128]
  .dx12   equ [ebp+8]
  .dx13   equ [ebp+4]
  .dx23   equ [ebp]


  .dn13   equ [ebp-16]
  .dn23   equ [ebp-32]
  .cnv1   equ [ebp-48]  ; cur normal vectors
  .cnv2   equ [ebp-64]

  .dz13   equ [ebp-72]
  .dty13  equ [ebp-76]
  .dtx13  equ [ebp-80]

  .dz12   equ [ebp-88]
  .dty12  equ [ebp-92]
  .dtx12  equ [ebp-96]

  .dz23   equ [ebp-104]
  .dty23  equ [ebp-108]
  .dtx23  equ [ebp-112]

  .cz1    equ [ebp-120]
  .cty1   equ [ebp-124]
  .ctx1   equ [ebp-128]

  .cz2    equ [ebp-136]
  .cty2   equ [ebp-140]
  .ctx2   equ [ebp-144]

  .x_res  equ [ebp-148]
  .ty3    equ [ebp-152]
  .tx3    equ [ebp-156]
  .ty2    equ [ebp-160]
  .tx2    equ [ebp-164]
  .ty1    equ [ebp-168]
  .tx1    equ [ebp-172]

  .tx_ptr equ [ebp-176]

  .cz1d    equ [edx+56]
  .cty1d   equ [edx+52]
  .ctx1d   equ [edx+48]

  .cz2d    equ [edx+40]
  .cty2d   equ [edx+36]
  .ctx2d   equ [edx+32]

  .x_resd  equ [edx+28]
  .ty3d    equ [ebp+24]
  .tx3d    equ [ebp+20]
  .ty2d    equ [ebp+16]
  .tx2d    equ [ebp+12]
  .ty1d    equ [ebp+8]
  .tx1d    equ [edx+4]

  .tx_ptrd equ [edx]


       movd    .l_ptr,xmm7
 .sort3:                  ; sort triangle coordinates...
       cmp     ax,bx
       jle     .sort1
       xchg    eax,ebx
       shufps  xmm4,xmm4,11100001b
       shufps  xmm6,xmm6,01001110b
       movaps  xmm7,xmm0
       movaps  xmm0,xmm1
       movaps  xmm1,xmm7


 .sort1:
       cmp      bx,cx
       jle      .sort2
       xchg     ebx,ecx
       shufps   xmm4,xmm4,11011000b
       movaps   xmm7,xmm6
       movlhps  xmm6,xmm3
       movhlps  xmm3,xmm7

       movaps   xmm7,xmm1
       movaps   xmm1,xmm2
       movaps   xmm2,xmm7

       jmp .sort3

 .sort2:
   movups  .tx1,xmm6
   movlps  .tx3,xmm3
   movaps  .z1,xmm4
   mov     .y1,eax
   mov     .y2,ebx
   mov     .y3,ecx
   movzx    ebx,[xres_var]
   mov     .x_res,ebx
   movaps  .y_min,xmm5
if 0                            ; check if at last only fragment
   packssdw xmm5,xmm5       ; of triangle is in visable area
   pshuflw  xmm5,xmm5,11011000b
   movups   xmm7,.y3
   movaps   xmm6,xmm5
   pshufd   xmm5,xmm5,0  ; xmm5 lo-hi -> broadcasted y_min, x_min
   pshufd   xmm6,xmm6,01010101b ;xmm6 -> brd y_max x_max
   movaps   xmm4,xmm7
   pcmpgtw  xmm7,xmm5
   pcmpgtw  xmm4,xmm6
   xorps     xmm7,xmm4
   pmovmskb eax,xmm7
   and      eax,0x00aaaaaa
   or       eax,eax
   jz       .rpt_loop2_end
end if

   movaps   .1_nv,xmm0
   movaps   .2_nv,xmm1
   movaps   .3_nv,xmm2

   mov      .tx_ptr,edx

   movups   xmm1,.hlp
   movups   xmm3,.y3

   xorps     xmm0,xmm0
   xorps     xmm2,xmm2

   psrld    xmm1,16
   psrld    xmm3,16
   pcmpgtw  xmm0,xmm1
   pcmpgtw  xmm2,xmm3
   pslld    xmm0,16
   pslld    xmm2,16
   orps     xmm1,xmm0
   orps     xmm3,xmm2

   cvtdq2ps xmm1,xmm1
   cvtdq2ps xmm3,xmm3
   mov      eax,1 shl ROUND2
   movaps   xmm4,xmm3
   cvtsi2ss xmm5,eax

   movaps   xmm4,xmm3
   movaps   xmm2,xmm1
   shufps   xmm5,xmm5,0
   shufps   xmm2,xmm2,11000001b
   shufps   xmm3,xmm3,11000001b
   shufps   xmm1,xmm1,11011010b
   shufps   xmm4,xmm4,11011010b
   subps    xmm2,xmm1
   subps    xmm3,xmm4
   mulps    xmm3,xmm5

   rcpps    xmm2,xmm2
   mulps    xmm3,xmm2

   cvtps2dq xmm3,xmm3

   movaps   xmm6,xmm2
   pshufd   xmm3,xmm3,11000110b
   movaps   xmm7,.2_nv

   shufps   xmm6,xmm6,0

   movups   .dx23,xmm3

   subps    xmm7,.1_nv
   mulps    xmm7,xmm6
   movaps   .dn12,xmm7

   movlps   xmm7,.tx2
   movlps   xmm5,.tx1
   movhps   xmm7,.z2
   movhps   xmm5,.z1
   subps    xmm7,xmm5
   mulps    xmm7,xmm6
   movaps   .dtx12,xmm7


   movaps   xmm6,xmm2
   movaps   xmm7,.3_nv
   shufps   xmm6,xmm6,01010101b
   subps    xmm7,.1_nv
   mulps    xmm7,xmm6
   movaps   .dn13,xmm7

   movlps   xmm7,.tx3
   movhps   xmm7,.z3
   subps    xmm7,xmm5
   mulps    xmm7,xmm6
   movaps   .dtx13,xmm7



   movaps   xmm6,xmm2
   movaps   xmm7,.3_nv
   shufps   xmm6,xmm6,10101010b
   subps    xmm7,.2_nv
   mulps    xmm7,xmm6
   movaps   .dn23,xmm7


   movlps   xmm7,.tx3
   movlps   xmm5,.tx2
   movhps   xmm7,.z3
   movhps   xmm5,.z2
   subps    xmm7,xmm5
   mulps    xmm7,xmm6
   movaps   .dtx23,xmm7

       lea     edx,.tx_ptr
       movsx   eax,word .x1
       shl     eax,ROUND2
       mov     ebx,eax
       movd    xmm0,.z1
       movlps  xmm3,.tx1d

       movd    .cz1d,xmm0
       movd    .cz2d,xmm0
       movaps  xmm0,.1_nv
       movlps  .ctx1d,xmm3
       movlps  .ctx2d,xmm3
       movaps  .cnv1,xmm0
       movaps  .cnv2,xmm0
       movaps   xmm1,xmm0
       movaps   xmm5,xmm3

     ;  mov     edx,.dx13
     ;  cmp     edx,.dx12
     ;  jg      .second_cause
     ;  lea      edx,.tx_ptr
       movsx    ecx,word .y1
       cmp      cx,.y2

       jge      .rpt_loop1_end

    .rpt_loop1:
       pushad

       movaps   xmm2,.y_min
       movups   xmm6,.x_resd
       mov      edx,.tx_ptrd
       sar      ebx,ROUND2
       sar      eax,ROUND2
       call     .l_ptr

       popad

       movaps   xmm0,.cnv1
       movaps   xmm1,.cnv2
       movaps   xmm3,.ctx1d
       movaps   xmm5,.ctx2d
       addps    xmm0,.dn13
       addps    xmm1,.dn12
       addps    xmm3,.dtx13
       addps    xmm5,.dtx12
       add      eax,.dx13
       add      ebx,.dx12

       movaps   .cnv1,xmm0
       movaps   .cnv2,xmm1
       movaps   .ctx1d,xmm3
       movaps   .ctx2d,xmm5
       inc      ecx
       cmp      cx,.y2
       jl       .rpt_loop1
   ;    jmp  .rpt_loop2_end

   .rpt_loop1_end:
       movsx    ecx,word .y2
       cmp      cx,.y3
       jge      .rpt_loop2_end

       movsx    ebx,word .x2               ; eax - cur x1
       shl      ebx,ROUND2                 ; ebx - cur x2
       push     dword .z2
       pop      dword .cz2
       movlps   xmm1,.tx2
       movlps   .ctx2,xmm1
       movaps   xmm1,.2_nv
       movaps   .cnv2,xmm1
       movaps   xmm0,.cnv1
       movaps   xmm3,.ctx1
       movaps   xmm5,.ctx2
     .rpt_loop2:
       pushad

       movaps   xmm2,.y_min
       sar      ebx,ROUND2
       sar      eax,ROUND2
       movups   xmm6,.x_resd
       mov      edx,.tx_ptrd
       call     .l_ptr
       popad
       movaps   xmm0,.cnv1
       movaps   xmm1,.cnv2
       movaps   xmm3,.ctx1d
       movaps   xmm5,.ctx2d
       addps    xmm0,.dn13
       addps    xmm1,.dn23
       addps    xmm3,.dtx13
       addps    xmm5,.dtx23

       add      eax,.dx13
       add      ebx,.dx23

       movaps   .cnv1,xmm0
       movaps   .cnv2,xmm1
       movaps   .ctx1d,xmm3
       movaps   .ctx2d,xmm5

       inc     ecx
       cmp      cx,.y3
       jl       .rpt_loop2

    .second_cause:  ;dx13 > dx12

    .rpt_loop2_end:

      add   esp,380
      pop   ebp

ret

glass_tex_line:
; in:
;    xmm0 - normal vector 1
;    xmm1 - normal vect 2
;    xmm3 - lo -> hi tx1, ty1, z1 coords as dwords float
;    xmm5 - lo -> hi tx2, ty2, z2 coords as dwords float
;    xmm2 - lo -> hi y_min, y_max, x_min, x_max
;           as dword integers
;    xmm4 - normalized light vector ; not now
;    eax - x1
;    ebx - x2
;    ecx - y
;    edi - screen buffer
;    esi - stencil buffer filled with dd floats
;    edx - texture pointer (handle)
;    xmm6 - lowest dword x_res as integer

   push  ebp
   mov   ebp,esp
   sub   esp,(256+80)
   and   ebp,0xfffffff0
   sub   ebp,128             ; this way adress are shorter  -
                             ; - inbetween   ebp +/- 128

 .n1          equ [ebp+16]   ; 16 bytes

 .xf     equ [ebp+48]
 .yf     equ [ebp+52]
 .xd     equ [ebp+56]
 .yd     equ [ebp+60]
 .dn     equ [ebp+64]        ; 16 bytes

 .y_min  equ [ebp+80]
 .y_max  equ [ebp+82]
 .x_min  equ [ebp+84]
 .x_max  equ [ebp+86]
 .zbuff  equ [ebp+88]
 .screen equ [ebp+92]
 .aprox  equ [ebp+96]
 .x_res  equ [ebp+100]
 .lx1    equ [ebp+104]
 .y      equ [ebp+108]
 .lx2    equ [ebp+112]

 .lights_al      equ [ebp+116]
 .texx4          equ [ebp+120]
 .aproxG         equ [ebp+124]


 .cnv    equ [ebp]           ; 16 bytes

 .z1     equ [ebp-8]
 .ty1    equ [ebp-12]
 .tx1    equ [ebp-16]

 .dz     equ [ebp-24]
 .dty    equ [ebp-28]
 .dtx    equ [ebp-32]

 .cz     equ [ebp-40]
 .cty    equ [ebp-44]
 .ctx    equ [ebp-48]

; .the_one    equ [ebp-64]
; .nine       equ [ebp-80]
 .mask_255f     equ [ebp-96]
 .tex_m2        equ [ebp-112]

 .xy_res        equ [ebp-64]      ; init after .tex_m2 init/copy
 .shd_mark      equ word [ebp+36] ;
 .stencil_ptr   equ dword[ebp+32] ;
 .tx_ptr        equ [ebp-116]





        mov      .y,ecx
        packssdw xmm2,xmm2
        movq     .y_min,xmm2
        movd     .x_res,xmm6
        cmp      cx,.y_min
        jl       .end_line
        cmp      cx,.y_max
        jge      .end_line          ;

        cmp      eax,ebx
        je       .end_line
        jl       @f
        xchg     eax,ebx
        movaps   xmm7,xmm0
        movaps   xmm6,xmm3
        movaps   xmm0,xmm1
        movaps   xmm1,xmm7
        movaps   xmm3,xmm5
        movaps   xmm5,xmm6
   @@:

        cmp     ax,.x_max
        jge     .end_line
        cmp     bx,.x_min
        jle     .end_line
        movaps  .n1,xmm0
        mov     .stencil_ptr,esi
        mov     .lx1,eax
        mov     .lx2,ebx
        movaps  .tx1,xmm3
        mov     .tx_ptr,edx
        ; shrink adresses

        push     ecx edi esi
        lea      edi,.tex_m2         ; better than moups  X 2 ??
        lea      esi,[tex_m2]
        mov      ecx,8
        cld
        rep      movsd
        pop      esi edi ecx

        mov      dword .aproxG,1.5
        mov      dword .lights_al,lights_aligned

;        mov      dword .lights_ale,lights_aligned_end
        mov      dword .texx4,TEX_X*4

        sub      ebx,eax
        cvtsi2ss xmm7,ebx
        rcpps    xmm7,xmm7
        shufps   xmm7,xmm7,0
        subps    xmm1,xmm0
        mulps    xmm1,xmm7
        movaps   .dn,xmm1
        subps    xmm5,xmm3
        mulps    xmm5,xmm7
        movaps   .dtx,xmm5

        mov      ebx,.lx1
        cmp      bx,.x_min     ; clipping on function4
        jge      .no_clip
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
      .no_clip:
        movzx    eax,word .x_max
        cmp      .lx2,eax
        jl        @f
        mov      .lx2,eax
      @@:
        mov      eax,.x_res
        mul      dword .y
        add      eax,.lx1
        shl      eax,2
        add      edi,eax
        add      esi,eax

        xorps     xmm7,xmm7
        movd      xmm0,[xres_vard]
        punpcklwd xmm0,xmm7
        cvtdq2ps  xmm0,xmm0
        mov       ecx,.lx2
        movlps    .xy_res,xmm0
        sub       ecx,.lx1
        movaps    xmm2,.tx1
        cld
   .ddraw:

    ; every pix not in shd as default
        movhlps   xmm6,xmm2
        movhlps   xmm4,xmm2
        addss     xmm6,.aproxG
        subss     xmm4,.aproxG
        cmpnltss  xmm6,dword[esi]
        cmpnltss  xmm4,dword[esi]
        xorps     xmm6,xmm4
        movd      ebx,xmm6
        and       bx,10000b
        mov       .shd_mark,bx   ; mark if front  - 4th bit
;        or        ebx,ebx
;        jz        .no_shd_m      ; not front

if 0
        cmp       [march_sh_flag],1
        jne       .no_shd_m

        ; uses - changes xm6 xm5 xm4 xm3  xm1
        ; march shadow ======================

        push      eax ebx ecx
        cvtpi2ps  xmm5,.lx1
        movhlps   xmm6,xmm2
        movlhps   xmm5,xmm6     ; xm5 = start
        movaps    xmm6,xmm5
        mov       eax,.lights_al
        xor       ecx,ecx
      .shd_loop:
        movaps    xmm5,xmm6
        push      eax
        movaps    xmm3,[eax]    ; xm3 = unit vector x, y, z
        movaps    xmm4,xmm3
        mov       eax,1000
        cvtsi2ss  xmm1,eax
        shufps    xmm1,xmm1,0

        mulps     xmm4,[const4]
        mulps     xmm1,xmm3     ;  xm1 = end x, y, z
        addps     xmm5,xmm4     ;  [the_one]  ; xm4   ; prevent self shadowing
      .iterate:
        addps     xmm5,xmm3     ;  xm5 = curr
        movaps    xmm4,xmm5
        cmpltps   xmm4,xmm1     ; ray reach end ? (check z coef)
        movmskps  eax,xmm4
        bt        eax,2
        jc        .not_in_shd   ; yes = not in shd
      ;   and       eax,111b
      ;   cmp       eax,111b
      ;   je        .not_in_shd   ; iterate until reach end
        cvtps2dq  xmm4,xmm5
        movlps    xmm7,.xy_res
        xorps     xmm0,xmm0
        pcmpgtd   xmm7,xmm4
        pcmpgtd   xmm0,xmm4
        xorps     xmm7,xmm0
        movmskps  eax,xmm7
        and       eax,11b        ; in screen area ?
        cmp       eax,11b
        jne       .not_in_shd    ; no? = not in shd

        sub       esp,8
        movq      [esp],xmm4
        pop       eax
        pop       ebx
        imul      ebx,.x_res
        add       ebx,eax
        shl       ebx,2
        add       ebx,.stencil_ptr
        movhlps   xmm4,xmm5
        cmpltss   xmm4,[ebx]     ; compare only z coef
        movmskps  eax,xmm4
        bt        eax,0
        jnc       .iterate

      .in_shadow:
        bts      .shd_mark,cx
        jmp      .nx_shd
      .not_in_shd:
        btr      .shd_mark,cx
      .nx_shd:
        pop      eax
        add      eax,64
        inc      ecx
        cmp      cl,3
        jnz      .shd_loop
        pop      ecx ebx eax
       ; march shadow  ================================
end if
      .no_shd_m:

        xorps     xmm4,xmm4
        cmp       [rph_bump_flag],0
        je        @f
        call      calc_r_phg_bumps
      @@:
        xorps     xmm5,xmm5
        movaps    xmm7,.n1  ;xmm0
        addps     xmm7,xmm4


        mulps     xmm7,xmm7 ; normalize
        haddps    xmm7,xmm7
        haddps    xmm7,xmm7
        rsqrtps   xmm7,xmm7
        mulps     xmm7,.n1   ;xmm0
        movaps    .cnv,xmm7

        movaps    xmm6,xmm2
        minps     xmm6,.tex_m2  ;    float  TEX_X-2,TEX_Y-2
        cvttps2dq xmm7,xmm6
        cvtdq2ps  xmm4,xmm7
        subps     xmm6,xmm4
        movlps    .xf,xmm6
        mov       eax,.lights_al   ; global
        push      ecx
        xor       ecx,ecx
        xorps     xmm4,xmm4
      .again_col:
   ;     bt        .shd_mark,cx      ; }   shdow march related
   ;     jc        .skp              ; }
        movaps    xmm0,[eax] ; calc multple lights
 ;       andps     xmm0,[z_abs_mask]  ;calc absolute value
        mulps     xmm0,.cnv  ; last dword should be zeroed
        haddps    xmm0,xmm0
        haddps    xmm0,xmm0
;        andps     xmm0,[abs_mask]  ;calc absolute value

        ; stencil
        bt        .shd_mark,4     ; if set - front
        jc        .no_reflective

        movaps    xmm4,xmm0
        mulps     xmm4,xmm4
        mulps     xmm4,xmm4
        mulps     xmm4,xmm4
        mulps     xmm4,xmm4
        mulps     xmm4,[eax+48]
        jmp       .skp
     .no_reflective:

        xorps     xmm3,xmm3
        maxps     xmm0,xmm3  ;[the_zero]
        mulps     xmm0,[eax+16]
        addps     xmm4,xmm0

      .skp:
        addps     xmm4,[eax+32]
        maxps     xmm5,xmm4
    ;  .skip_ligh t:
        add       eax,64
        inc       ecx
        cmp       ecx,3
        jnz       .again_col
 ;       cmp       eax,.lights_ale
 ;       jnz      .again_col
        pop       ecx
        minps     xmm5,.mask_255f
          ; texture coords work
        sub       esp,8
        movlps    [esp],xmm7
        pop       eax ebx
        shl       ebx,TEX_SHIFT
        add       eax,ebx
        and       eax,TEXTURE_SIZE
        shl       eax,2
        add       eax,.tx_ptr
        mov       ebx,eax
        add       ebx,.texx4   ; TEX_X*4
        movlps    xmm7,[eax]
        movlps    xmm6,[ebx]
        movlps    xmm1,.xf
        call      bi_filter    ; proc in '2bi_fil.inc' file

        mulps     xmm5,xmm7
        cvtps2dq  xmm5,xmm5
        psrld     xmm5,8
        movd      xmm6,[edi]
        packssdw  xmm5,xmm5
        packuswb  xmm5,xmm5
        paddusb   xmm5,xmm6
        movd      [edi],xmm5
     .skip:
        add       edi,4
        add       esi,4
        inc       dword .lx1         ; cur x
        movaps    xmm0,.n1           ; cur normal
        addps     xmm0,.dn
        addps     xmm2,.dtx
        movaps    .n1,xmm0
        dec       ecx
        jnz       .ddraw

  .end_line:
        add       esp,(256+80)
        pop       ebp

ret
;===========================================
;procedure need ssse3 + extension
calc_r_phg_bumps:

        push      esi

        movaps    xmm6,xmm2
        minps     xmm6,[tex_m2]  ;    float  TEX_X-2,TEX_Y-2
        maxps     xmm6,[f2x4]
        cvttps2dq xmm7,xmm6

        cvtdq2ps xmm4,xmm7
        subps    xmm6,xmm4
        movlps   .xf,xmm6       ; CAREFULL WITH xf DEFINITION !!!!!
        sub       esp,8
        movlps    [esp],xmm7
        pop       eax ebx
        shl       ebx,TEX_SHIFT
        add       eax,ebx

    ;   float xf = frac x ; fractional part
    ;   float yf = frac y

        movlps   xmm3,[the_one]  ;  broadcasted dword 1.0
        subps    xmm3,.xf
        movhps   xmm3,.xf   ; xmm3 - lo-> 1.0-xf, 1.0-yf
                            ; xmm3 - hi-> xf, yf

 ;   w1 = (1.0 - xf) * (1.0 - yf) ; weight
 ;   w2 = (xf) * (1.0 - yf)
 ;   w3 = (1.0 - xf) * (yf)
 ;   w4 = (xf) * (yf)

        movaps   xmm7,xmm3
        shufps   xmm3,xmm3,10001000b
        shufps   xmm7,xmm7,11110101b
        mulps    xmm3,xmm7

     ; xmm3 -
     ;    p1 = (xd, yd)
     ;    p2 = (xd + 1, yd)
     ;    p3 = (xd,yd + 1)
     ;    p4 = (xd + 1,yd + 1)


        mov      ebx,bump_map
        movd     xmm7,ebx  ;.bump_ptr
        movd     xmm1,eax
        pshufd   xmm7,xmm7,0
        pshufd   xmm1,xmm1,0
        paddd    xmm1,[bump_consts2]
        andps    xmm1,[bump_trunc]
        paddd    xmm7,xmm1

        sub      esp,16
        movups   [esp],xmm7
        pop      esi
        lodsw
        movzx    ebx,ax
        pop      esi
        lodsd                ; bump_consts2:    dd -TEX_Y,-1,TEX_Y-1,TEX_Y*2
        movd     xmm1,eax
   ;     mov      edx,eax
        pop      esi
        lodsd
        pop      esi
        movd     xmm6,eax    ; bh,al       ;      a1
;        push     eax                      ;     b@c3
        ror      ebx,16                    ;     4d56
        lodsw                              ;      78
        mov      bx,ax
        ror      ebx,16                    ; @ - actual pix/bump
        movd     xmm4,ebx
 ;       pop      eax

 ;       push     ebx edx eax
 ;       movups   xmm4,[esi-12]
 ;       add      esp,12



                          ;  xmm1 =  b@c3
                          ;  xmm6 =  4d56
                          ;  xmm4 =  a178
                          ;  p1@=  b-c, a-d      ; x, y dev
                          ;  p2c=  @-3, 1-5
                          ;  p3d=  4-5, @-7
                          ;  p45=  d-6, c-8

        pslldq  xmm1,4
        pslldq  xmm6,8
        orps    xmm4,xmm1
        orps    xmm4,xmm6
        movaps  xmm1,xmm4
 ;       movaps  xmm6,xmm4                     ; a178b@c34d56   lo->hi
                               ; 0123456789
        pshufb  xmm4,[b_shf1]  ; 4 5 8 9 0 1 5 6
        movhlps xmm1,xmm4
        psubb   xmm4,xmm1
        pshufd  xmm6,xmm4,11101101b

        pmovsxbd xmm6,xmm6
        pmovsxbd xmm4,xmm4

        cvtdq2ps xmm4,xmm4
        cvtdq2ps xmm6,xmm6
        dpps     xmm4,xmm3,11110001b
        dpps     xmm6,xmm3,11110010b

        ;sub x,y =  p1*w1 + p2*w2 + p3*w3 + p4*w4

        orps     xmm4,xmm6
        mulps    xmm4,[norm_dev]      ; calc deviation
        pop      esi

ret