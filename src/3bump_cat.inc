ROUND equ 8
CATMULL_SHIFT equ 8
;------- Big thanks to Majuma (www.majuma.xt.pl) for absolutely great---
;------- DOS 13h mode demos --------------------------------------------
;------- Procedure draws bump triangle using Catmull Z-buffer algorithm-
;------- (Z coordinate interpolation)-----------------------------------
bump_triangle_z:
;------------------in - eax - x1 shl 16 + y1 -----------
;---------------------- ebx - x2 shl 16 + y2 -----------
;---------------------- ecx - x3 shl 16 + y3 -----------
;---------------------- edx - pointer to bump map ------
;---------------------- esi - pointer to environment map
;---------------------- edi - pointer to screen buffer--
;---------------------- stack : bump coordinates--------
;----------------------         environment coordinates-
;----------------------         Z position coordinates--
;----------------------         pointer io Z buffer-----
;-- Z-buffer - filled with coordinates as dword --------
;-- (Z coor. as word) shl CATMULL_SHIFT ----------------
.b_x1   equ ebp+4   ; procedure don't save registers !!!
.b_y1   equ ebp+6   ; each coordinate as word
.b_x2   equ ebp+8
.b_y2   equ ebp+10
.b_x3   equ ebp+12
.b_y3   equ ebp+14
.e_x1   equ ebp+16
.e_y1   equ ebp+18
.e_x2   equ ebp+20
.e_y2   equ ebp+22
.e_x3   equ ebp+24
.e_y3   equ ebp+26
.z1     equ [ebp+28]
.z2     equ [ebp+30]
.z3     equ word[ebp+32]
.z_buff equ dword[ebp+34]       ; pointer to Z-buffer
.y_min  equ [ebp+38]
.y_max  equ word[ebp+40]


.t_bmap equ dword[ebp-4]        ; pointer to bump map
.t_emap equ dword[ebp-8]        ; pointer to e. map
.x1     equ word[ebp-10]
.y1     equ word[ebp-12]
.x2     equ word[ebp-14]
.y2     equ word[ebp-16]
.x3     equ word[ebp-18]
.y3     equ [ebp-20]

.dx12  equ dword[ebp-24]
.dz12  equ      [ebp-28]
.dbx12 equ dword[ebp-32]
.dby12 equ      [ebp-36]
.dex12 equ dword[ebp-40]
.dey12 equ      [ebp-44]

.dx13  equ dword[ebp-48]
.dz13  equ      [ebp-52]
.dbx13 equ dword[ebp-56]
.dby13 equ      [ebp-60]
.dex13 equ dword[ebp-64]
.dey13 equ      [ebp-68]

.dx23  equ dword[ebp-72]
.dz23  equ      [ebp-76]
.dbx23 equ dword[ebp-80]
.dby23 equ      [ebp-84]
.dex23 equ dword[ebp-88]
.dey23 equ      [ebp-92]

.cx1   equ dword[ebp-96]   ; current variables
.cz1   equ      [ebp-100]
.cx2   equ dword[ebp-104]
.cz2   equ      [ebp-108]
.cbx1  equ dword[ebp-112]
.cby1  equ      [ebp-116]
.cex1  equ dword[ebp-120]
.cey1  equ      [ebp-124]
.cbx2  equ dword[ebp-128]
.cby2  equ      [ebp-132]
.cex2  equ dword[ebp-136]
.cey2  equ      [ebp-140]
       emms
       mov     ebp,esp
       push    edx        ; store bump map
       push    esi        ; store e. map
     ; sub     esp,120
 .sort3:                  ; sort triangle coordinates...
       cmp     ax,bx
       jle     .sort1
       xchg    eax,ebx
       movq    xmm0,[.b_x1]
       movq    xmm1,[.e_x1]
       movd    xmm2,dword .z1
       pshufd  xmm0,xmm0,11100001b
       pshufd  xmm1,xmm1,11100001b
       pshuflw xmm2,xmm2,11100001b
       movq    [.b_x1],xmm0
       movq    [.e_x1],xmm1
       movd    dword .z1,xmm2

 .sort1:


       cmp      bx,cx
       jle      .sort2
       xchg     ebx,ecx
       movq    xmm0,[.b_x2]
       movq    xmm1,[.e_x2]
       movd    xmm2,dword .z2
       pshufd  xmm0,xmm0,11100001b
       pshufd  xmm1,xmm1,11100001b
       pshuflw xmm2,xmm2,11100001b
       movq    [.b_x2],xmm0
       movq    [.e_x2],xmm1
       movd    dword .z2,xmm2

       jmp      .sort3
 .sort2:
       push     eax     ; store triangle coords in variables
       push     ebx
       push     ecx


      ; check was prev - draw_thrd.inc
if 0
        movups  xmm0,.y3                ; check if at last only fragment
        pand    xmm0,[draw_thread_mask] ; of triangle is in visable area
        movd    xmm1,.y_min
        packssdw xmm0,xmm0
        pshuflw xmm2,xmm1,01010101b
        pshuflw xmm1,xmm1,0
        movdqa  xmm3,xmm0
        pcmpgtw xmm3,xmm2
        pcmpgtw xmm0,xmm1
        pxor    xmm0,xmm3
        pmovmskb eax,xmm0
        and     al,00111111b
        or      al,al
        jz      .loop23_done

end if



       mov      bx,.y2       ; calc delta 12
       sub      bx,.y1
       jnz      .bt_dx12_make
       mov      ecx,6
       xor      edx,edx
     @@:
       push     edx   ;dword 0
       loop     @b
       jmp      .bt_dx12_done
 .bt_dx12_make:
       mov      ax,.x2
       sub      ax,.x1
       cwde
       movsx    ebx,bx
       shl      eax,ROUND
       cdq
       idiv     ebx
 ;      mov      .dx12,eax
       push      eax

       mov     ax,.z2
       sub     ax,.z1
       cwde
       shl     eax,CATMULL_SHIFT
       cdq
       idiv    ebx
       push    eax



       sub       esp,16
       cvtsi2ss  xmm3,ebx
       cvtsi2ss  xmm4,[i255d]
       rcpss     xmm3,xmm3
       mulss     xmm3,xmm4
       shufps    xmm3,xmm3,0

       movd      xmm7,[.b_x1]
       pxor      xmm4,xmm4
       movd      xmm6,[.e_x1]
       punpcklwd xmm7,xmm4
       punpcklwd xmm6,xmm4
       punpcklqdq xmm7,xmm6

       movd      xmm6,[.b_x2]
       movd      xmm5,[.e_x2]
       punpcklwd xmm6,xmm4
       punpcklwd xmm5,xmm4
       punpcklqdq xmm6,xmm5

       psubd     xmm6,xmm7
       cvtdq2ps  xmm6,xmm6
       mulps     xmm6,xmm3
       shufps    xmm6,xmm6,00011011b
       cvtps2dq  xmm6,xmm6
       movups    .dey12,xmm6





   .bt_dx12_done:

       mov      bx,.y3       ; calc delta13
       sub      bx,.y1
       jnz      .bt_dx13_make
       mov      ecx,6
       xor      edx,edx
     @@:
       push     edx   ;dword 0
       loop     @b
       jmp      .bt_dx13_done
 .bt_dx13_make:
       mov      ax,.x3
       sub      ax,.x1
       cwde
       movsx    ebx,bx
       shl      eax,ROUND
       cdq
       idiv     ebx
 ;      mov      .dx13,eax
       push      eax

       mov     ax,.z3
       sub     ax,.z1
       cwde
       shl     eax,CATMULL_SHIFT
       cdq
       idiv    ebx
  ;    mov    .dz13,eax
       push    eax

       sub       esp,16
       cvtsi2ss  xmm3,ebx
       cvtsi2ss  xmm4,[i255d]
       rcpss     xmm3,xmm3
       mulss     xmm3,xmm4
       shufps    xmm3,xmm3,0

       movd      xmm7,[.b_x1]
       pxor      xmm4,xmm4
       movd      xmm6,[.e_x1]
       punpcklwd xmm7,xmm4
       punpcklwd xmm6,xmm4
       punpcklqdq xmm7,xmm6

       movd      xmm6,[.b_x3]
       movd      xmm5,[.e_x3]
       punpcklwd xmm6,xmm4
       punpcklwd xmm5,xmm4
       punpcklqdq xmm6,xmm5

       psubd     xmm6,xmm7
       cvtdq2ps  xmm6,xmm6
       mulps     xmm6,xmm3
       shufps    xmm6,xmm6,00011011b
       cvtps2dq  xmm6,xmm6
       movups    .dey13,xmm6


   .bt_dx13_done:

       mov      bx,.y3       ; calc delta23
       sub      bx,.y2
       jnz      .bt_dx23_make
       mov      ecx,6
       xor      edx,edx
     @@:
       push     edx   ;dword 0
       loop     @b
       jmp      .bt_dx23_done
 .bt_dx23_make:
       mov      ax,.x3
       sub      ax,.x2
       cwde
       movsx    ebx,bx
       shl      eax,ROUND
       cdq
       idiv     ebx
 ;      mov      .dx23,eax
       push      eax

       mov     ax,.z3
       sub     ax,.z2
       cwde
       shl     eax,CATMULL_SHIFT
       cdq
       idiv    ebx
      ; mov     .dz23,eax
       push    eax
      ;  sub     esp,40

       sub       esp,16
       cvtsi2ss  xmm3,ebx
       cvtsi2ss  xmm4,[i255d]
       rcpss     xmm3,xmm3
       mulss     xmm3,xmm4
       shufps    xmm3,xmm3,0

       movd      xmm7,[.b_x2]
       pxor      xmm4,xmm4
       movd      xmm6,[.e_x2]
       punpcklwd xmm7,xmm4
       punpcklwd xmm6,xmm4
       punpcklqdq xmm7,xmm6

       movd      xmm6,[.b_x3]
       movd      xmm5,[.e_x3]
       punpcklwd xmm6,xmm4
       punpcklwd xmm5,xmm4
       punpcklqdq xmm6,xmm5

       psubd     xmm6,xmm7
       cvtdq2ps  xmm6,xmm6
       mulps     xmm6,xmm3
       shufps    xmm6,xmm6,00011011b
       cvtps2dq  xmm6,xmm6
       movups    .dey23,xmm6


   .bt_dx23_done:
       sub      esp,48

       movsx    eax,.x1
       shl      eax,ROUND
       mov      .cx1,eax
       mov      .cx2,eax
     ;  push     eax
     ;  push     eax

       movsx    eax,word[.b_x1]
       shl      eax,ROUND
       mov      .cbx1,eax
       mov      .cbx2,eax
    ;   push     eax
    ;   push     eax

       movsx    eax,word[.b_y1]
       shl      eax,ROUND
       mov      .cby1,eax
       mov      .cby2,eax
    ;   push     eax
    ;   push     eax

       movsx    eax,word[.e_x1]
       shl      eax,ROUND
       mov      .cex1,eax
       mov      .cex2,eax
    ;   push     eax
    ;   push     eax

       movsx    eax,word[.e_y1]
       shl      eax,ROUND
       mov      .cey1,eax
       mov      .cey2,eax
    ;   push     eax
    ;   push     eax

       movsx    eax,word .z1
       shl      eax,CATMULL_SHIFT
       mov      .cz1,eax
       mov      .cz2,eax
     ;  push     eax
     ;  push     eax

       movsx    ecx,.y1
       cmp      cx,.y2
       jge      .loop12_done
  .loop12:
       call     .call_bump_line

       movups   xmm0,.cey2
       movups   xmm1,.cey1
       movups   xmm2,.dey12
       movups   xmm3,.dey13
       movlps   xmm4,.cz1
       movhps   xmm4,.cz2
       movlps   xmm5,.dz13
       movhps   xmm5,.dz12
       paddd    xmm0,xmm2
       paddd    xmm1,xmm3
       paddd    xmm4,xmm5

       movups   .cey2,xmm0
       movups   .cey1,xmm1
       movlps   .cz1,xmm4
       movhps   .cz2,xmm4


       inc      ecx
       cmp      cx,.y2
       jl       .loop12
    .loop12_done:

       movsx    ecx,.y2
       cmp      cx,.y3
       jge      .loop23_done

       movsx    eax,word .z2
       shl      eax,CATMULL_SHIFT
       mov      .cz2,eax

       movsx    eax,.x2
       shl      eax,ROUND
       mov      .cx2,eax

       movzx    eax,word[.b_x2]
       shl      eax,ROUND
       mov      .cbx2,eax

       movzx    eax,word[.b_y2]
       shl      eax,ROUND
       mov      .cby2,eax

       movzx    eax,word[.e_x2]
       shl      eax,ROUND
       mov      .cex2,eax

       movzx    eax,word[.e_y2]
       shl      eax,ROUND
       mov      .cey2,eax

     .loop23:
       call     .call_bump_line

       movups   xmm0,.cey2
       movups   xmm1,.cey1
       movups   xmm2,.dey23
       movups   xmm3,.dey13
       movlps   xmm4,.cz1
       movhps   xmm4,.cz2
       movlps   xmm5,.dz13
       movhps   xmm5,.dz23

       paddd    xmm0,xmm2
       paddd    xmm1,xmm3
       paddd    xmm4,xmm5

       movups   .cey2,xmm0
       movups   .cey1,xmm1
       movlps   .cz1,xmm4
       movhps   .cz2,xmm4


       inc      ecx
       cmp      cx,.y3
       jl       .loop23
    .loop23_done:

       mov      esp,ebp
ret   38

.call_bump_line:

      ; push     ebp
      ; push     ecx
       pushad
       push     .y_max
       push     word .y_min
       push     dword .cz1
       push     dword .cz2
       push     .z_buff
       push     .t_emap
       push     .t_bmap
       push     dword .cey2
       push     .cex2
       push     dword .cby2
       push     .cbx2
       push     dword .cey1
       push     .cex1
       push     dword .cby1
       push     .cbx1
       push     ecx

       mov      eax,.cx1
       sar      eax,ROUND
       mov      ebx,.cx2
       sar      ebx,ROUND

       call     bump_line_z

       popad
ret
bump_line_z:
;--------------in: eax - x1
;--------------    ebx - x2
;--------------    edi - pointer to screen buffer
;stack - another parameters :
.y      equ dword [ebp+4]
.bx1    equ       [ebp+8]   ;   ---
.by1    equ dword [ebp+12]  ;       |
.ex1    equ       [ebp+16]  ;       |
.ey1    equ dword [ebp+20]  ;       |>   bump and env coords
.bx2    equ       [ebp+24]  ;       |>   shifted shl ROUND
.by2    equ dword [ebp+28]  ;       |
.ex2    equ       [ebp+32]  ;       |
.ey2    equ dword [ebp+36]  ;   ---
.bmap   equ dword [ebp+40]
.emap   equ dword [ebp+44]
.z_buff equ dword [ebp+48]
.z2     equ  [ebp+52]  ;   -- |>   z coords shifted
.z1     equ  [ebp+56]  ;   --       shl  CATMULL_SHIFT
.y_min  equ  [ebp+60]
.y_max  equ  [ebp+62]

.x1     equ dword [ebp-4]
.x2     equ dword [ebp-8]
.dbx    equ dword [ebp-12]
.dby    equ       [ebp-16]
.dex    equ dword [ebp-20]
.dey    equ       [ebp-24]
.dz     equ dword [ebp-28]
.cbx    equ dword [ebp-32]
.cby    equ       [ebp-36]
.cex    equ dword [ebp-40]
.cey    equ       [ebp-44]
.cz     equ dword [ebp-48]
.czbuff equ dword [ebp-52]
.temp1  equ        ebp-60
.temp2  equ        ebp-68
.temp3  equ        ebp-76
.temp4  equ        ebp-84
.temp5  equ        ebp-92

        mov     ebp,esp

        mov     ecx,.y
        movzx   edx,word .y_min
        cmp     ecx,edx
        jl      .bl_end
        cmp     cx,word .y_max  ;[yres_var]  ;SIZE_Y
        jge     .bl_end

        cmp     eax,ebx
        jl      .bl_ok
        je      .bl_end

        xchg    eax,ebx

        movups  xmm0,.bx1
        movups  xmm1,.bx2
        movups  .bx2,xmm0
        movups  .bx1,xmm1

        movq    xmm2,.z2
        pshufd  xmm2,xmm2,11100001b
        movq    .z2,xmm2


  .bl_ok:

        push    eax
        push    ebx           ;store x1, x2

        movzx   eax,[xres_var]
        cmp     .x1,eax  ;SIZE_X
        jge     .bl_end
        cmp     .x2,0
        jle     .bl_end

        mov     ebx,.x2
        sub     ebx,.x1



       sub       esp,16
       cvtsi2ss  xmm3,ebx            ;rcps
       shufps    xmm3,xmm3,0

       movups    xmm0,.bx1
       movups    xmm1,.bx2
       psubd     xmm1,xmm0
       cvtdq2ps  xmm1,xmm1

       divps     xmm1,xmm3

       shufps    xmm1,xmm1,00011011b ;10110001b
       cvtps2dq  xmm1,xmm1
       movups    .dey,xmm1


        mov     eax,.z2        ; calc .dz
        sub     eax,.z1
        cdq
        idiv    ebx
        push    eax

        cmp     .x1,0         ; set correctly begin variable
        jge     @f            ; CLIPPING ON FUNCTION
                              ; cutting triangle exceedes screen
        mov     ebx,.x1
        neg     ebx
        imul    ebx           ; eax = .dz * abs(.x1)
        add     .z1,eax
        mov     .x1,0

        mov     eax,.dbx
        imul    ebx
        add    .bx1,eax

        mov     eax,.dby
        imul    ebx
        add     .by1,eax

        mov     eax,.dex
        imul    ebx
        add     .ex1,eax

        mov     eax,.dey
        imul    ebx
        add     .ey1,eax
      @@:
        movzx   eax,[xres_var]
        cmp     .x2,eax ;SIZE_X
        jl      @f
        mov     .x2,eax  ;SIZE_X
      @@:
        movzx   eax,[xres_var] ;SIZE_X       ;calc memory begin in buffers
        mov     ebx,.y
        mul     ebx
        mov     ebx,.x1
        add     eax,ebx
        mov     ebx,eax
        mov     esi,.z_buff       ; z-buffer filled with dd variables
        shl     ebx,2
        add     esi,ebx
        add     edi,ebx

        mov     ecx,.x2
        sub     ecx,.x1
        ; init current variables
        push    dword .bx1
        push    .by1
        push    dword .ex1
        push    .ey1

        push    dword .z1              ; current z shl CATMULL_SHIFT
        push    esi

        movups   xmm6,.dey
        movups   xmm5,.cey


        mov    eax,TEXTURE_SIZE
        movd   xmm1,eax
        shufps xmm1,xmm1,0
        push   dword  TEX_X
        push   dword  -TEX_X
        push   dword  1
        push   dword  -1
        movups xmm2,[esp]
        movd   xmm3,.bmap
        shufps xmm3,xmm3,0


     .draw:
    ; if TEX = SHIFTING   ;bump drawing only in shifting mode
        mov     esi,.czbuff      ; .czbuff current address in buffer
        mov     ebx,.cz          ; .cz - cur z position
        cmp     ebx,dword[esi]
        jge     .skip

        movhlps xmm0,xmm5
        psrld   xmm0,ROUND
        movd    eax,xmm0
        psrlq   xmm0,32
        movd    esi,xmm0

        shl     eax,TEX_SHIFT   ;-
        add     esi,eax         ;-  ; esi - current bump map index

        movd    xmm0,esi
        shufps  xmm0,xmm0,0
        paddd   xmm0,xmm2
        pand    xmm0,xmm1
        paddd   xmm0,xmm3

        movd    ebx,xmm0
        movzx   eax,byte[ebx]

        psrldq  xmm0,4
        movd    ebx,xmm0
        movzx   ebx,byte[ebx]
        sub     eax,ebx

        psrldq  xmm0,4
        movd    ebx,xmm0
        movzx   edx, byte [ebx]

        psrldq  xmm0,4
        movd    ebx,xmm0
        movzx   ebx, byte [ebx]
        sub     edx,ebx
;

     ;  eax - horizontal sub
     ;  edx - vertical   sub


        movq    xmm0,xmm5        ; mm5 - copy of cur env coords
        psrld   xmm0,ROUND
        movd    ebx,xmm0
        psrlq   xmm0,32
        add     eax,ebx
        movd    ebx,xmm0
        add     edx,ebx

        or      eax,eax
        jl      .black
        cmp     eax,TEX_X
        jg      .black
        or      edx,edx
        jl      .black
        cmp     edx,TEX_Y
        jg      .black

        shl     edx,TEX_SHIFT
        add     edx,eax
        lea     esi,[edx*4]
        add     esi,.emap
        movsd
        jmp     .zzz
     .black:
        xor     eax,eax
        stosd
     .zzz:
        mov     ebx,.cz
        mov     esi,.czbuff
        mov     dword[esi],ebx

        jmp     .sk
     .skip:
        add     edi,4
      .sk:

        add     .czbuff,4
        paddd   xmm5,xmm6
        mov     eax,.dz
        add     .cz,eax

        dec      ecx
        jnz     .draw

  .bl_end:
        mov     esp,ebp
ret 60
