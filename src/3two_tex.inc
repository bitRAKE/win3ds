
;------- Big thanks to Majuma (www.majuma.xt.pl) for absolutely great---
;------- DOS 13h mode demos --------------------------------------------
;------- Procedure draws triangle with two overlapped textures, I use --
;--------Catmull Z-buffer algorithm- (Z coordinate interpolation)-------
;--------I calc texture pixel by this way: col1*col2/256 ---------------
two_tex_triangle_z:
;------------------in - eax - x1 shl 16 + y1 -----------
;---------------------- ebx - x2 shl 16 + y2 -----------
;---------------------- ecx - x3 shl 16 + y3 -----------
;---------------------- edx - pointer to b. texture-----
;---------------------- esi - pointer to e. texture-----
;---------------------- edi - pointer to screen buffer--
;---------------------- stack : b. tex coordinates------
;----------------------         e. tex coordinates------
;----------------------         Z position coordinates--
;----------------------         pointer io Z buffer-----
;-- Z-buffer - filled with coordinates as dword --------
;-- (Z coor. as word) shl CATMULL_SHIFT ----------------
.b_x1   equ ebp+4   ; procedure don't save registers !!!
.b_y1   equ ebp+6   ; each coordinate as word
.b_x2   equ ebp+8
.b_y2   equ ebp+10       ; b - first texture
.b_x3   equ ebp+12
.b_y3   equ ebp+14       ; e - second texture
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
.y_min equ [ebp+38]
.y_max equ [ebp+40]


.t_bmap equ dword[ebp-4]        ; pointer to b. texture
.t_emap equ dword[ebp-8]        ; pointer to e. texture
.x1     equ word[ebp-10]
.y1     equ word[ebp-12]
.x2     equ word[ebp-14]
.y2     equ word[ebp-16]
.x3     equ word[ebp-18]
.y3     equ [ebp-20]

.dx12  equ dword[ebp-24]
.dbx12 equ dword[ebp-28]
.dby12 equ dword[ebp-32]
.dby12q equ     [ebp-32]
.dex12 equ dword[ebp-36]
.dey12 equ dword[ebp-40]
.dey12q equ     [ebp-40]
.dz12  equ dword[ebp-44]

.dx13  equ dword[ebp-48]
.dbx13 equ dword[ebp-52]
.dby13 equ dword[ebp-56]
.dby13q equ     [ebp-56]
.dex13 equ dword[ebp-60]
.dey13 equ dword[ebp-64]
.dey13q equ     [ebp-64]
.dz13  equ dword[ebp-68]

.dx23  equ dword[ebp-72]
.dbx23 equ dword[ebp-76]
.dby23 equ dword[ebp-80]
.dby23q equ     [ebp-80]
.dex23 equ dword[ebp-84]
.dey23 equ dword[ebp-88]
.dey23q equ     [ebp-88]
.dz23  equ dword[ebp-92]

.cx1   equ dword[ebp-96]   ; current variables
.cx2   equ dword[ebp-100]
.cbx1  equ dword[ebp-104]
.cby1  equ [ebp-108]
.cex1  equ dword[ebp-112]
.cey1  equ [ebp-116]
.cbx2  equ dword[ebp-120]
.cby2  equ [ebp-124]
.cex2  equ dword[ebp-128]
.cey2  equ [ebp-132]

.cz1   equ dword[ebp-136]
.cz2   equ dword[ebp-140]

  ;  if Ext >= MMX
  ;     emms
  ;  else
       cld
  ;  end if
       mov     ebp,esp
       push    edx        ; store bump map
       push    esi        ; store e. map

 .sort3:                  ; sort triangle coordinates...
       cmp     ax,bx
       jle     .sort1
       xchg    eax,ebx
       movq    xmm0,[.b_x1]
       movq    xmm1,[.e_x1]
       mov     edx,.z1
       pshufd  xmm0,xmm0,11100001b
       pshufd  xmm1,xmm1,11100001b
       ror     edx,16
       movq    [.b_x1],xmm0
       movq    [.e_x1],xmm1
       mov     .z1,edx

 .sort1:
       cmp      bx,cx
       jle      .sort2
       xchg     ebx,ecx
       movq    xmm0,[.b_x2]
       movq    xmm1,[.e_x2]
       mov     edx,.z2
       pshufd  xmm0,xmm0,11100001b
       pshufd  xmm1,xmm1,11100001b
       ror     edx,16
       movq    [.b_x2],xmm0
       movq    [.e_x2],xmm1
       mov     .z2,edx


       jmp      .sort3
 .sort2:
       push     eax ebx ecx    ; store triangle coords in variables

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
       movups    .dey12q,xmm6


        mov     ax,.z2
        sub     ax,.z1
        cwde
        shl     eax,CATMULL_SHIFT
        cdq
        idiv    ebx
        push    eax
;end if
   .bt_dx12_done:

       mov      bx,.y3       ; calc delta13
       sub      bx,.y1
       jnz      .bt_dx13_make
       mov      ecx,6
       xor      edx,edx
     @@:
       push     edx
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
    ;   movlhps   xmm7,xmm6
       movd      xmm6,[.b_x3]
       movd      xmm5,[.e_x3]
       punpcklwd xmm6,xmm4
       punpcklwd xmm5,xmm4
       punpcklqdq xmm6,xmm5
     ;  movlhps   xmm6,xmm5
       psubd     xmm6,xmm7
       cvtdq2ps  xmm6,xmm6
       mulps     xmm6,xmm3
       shufps    xmm6,xmm6,00011011b
       cvtps2dq  xmm6,xmm6
       movups    .dey13q,xmm6



       mov     ax,.z3
       sub     ax,.z1
       cwde
       shl     eax,CATMULL_SHIFT
       cdq
       idiv    ebx
       push    eax

   .bt_dx13_done:

       mov      bx,.y3       ; calc delta23
       sub      bx,.y2
       jnz      .bt_dx23_make
       mov      ecx,6
       xor      edx,edx
     @@:
       push     edx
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
       push      eax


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
    ;   movlhps   xmm7,xmm6
       movd      xmm6,[.b_x3]
       movd      xmm5,[.e_x3]
       punpcklwd xmm6,xmm4
       punpcklwd xmm5,xmm4
       punpcklqdq xmm6,xmm5
     ;  movlhps   xmm6,xmm5
       psubd     xmm6,xmm7
       cvtdq2ps  xmm6,xmm6
       mulps     xmm6,xmm3
       shufps    xmm6,xmm6,00011011b
       cvtps2dq  xmm6,xmm6
       movups    .dey23q,xmm6


       mov     ax,.z3
       sub     ax,.z2
       cwde
       shl     eax,CATMULL_SHIFT
       cdq
       idiv    ebx
      ; mov     .dz23,eax
       push    eax
      ;  sub     esp,40
   .bt_dx23_done:
       movsx    eax,.x1
       shl      eax,ROUND
     ;  mov      .cx1,eax
     ;  mov      .cx2,eax
       push     eax
       push     eax
       sub      esp,32

       movsx    eax,word[.b_x1]
       shl      eax,ROUND
       mov      .cbx1,eax
       mov      .cbx2,eax
     ;  push     eax
     ;  push     eax

       movsx    eax,word[.b_y1]
       shl      eax,ROUND
       mov      .cby1,eax
       mov      .cby2,eax
     ;  push     eax
     ;  push     eax

       movsx    eax,word[.e_x1]
       shl      eax,ROUND
       mov      .cex1,eax
       mov      .cex2,eax
      ; push     eax
      ; push     eax

       movsx    eax,word[.e_y1]
       shl      eax,ROUND
       mov      .cey1,eax
       mov      .cey2,eax
      ; push     eax
      ; push     eax

       movsx    eax,word .z1
       shl      eax,CATMULL_SHIFT
      ; mov      .cz1,eax
      ; mov      .cz2,eax
       push     eax
       push     eax

       movsx    ecx,.y1
       cmp      cx,.y2
       jge      .loop12_done
  .loop12:
       call     .call_line

       mov      eax,.dx13
       add      .cx1,eax
       mov      ebx,.dx12
       add      .cx2,ebx

       movups   xmm0,.cey1
       movups   xmm1,.cey2
       movups   xmm2,.dey12q
       movups   xmm3,.dey13q
       paddd    xmm0,xmm3
       paddd    xmm1,xmm2
       movups   .cey1,xmm0
       movups   .cey2,xmm1
       mov      ebx,.dz13
       add      .cz1,ebx
       mov      edx,.dz12
       add      .cz2,edx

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
       call     .call_line

       mov      eax,.dx13
       add      .cx1,eax
       mov      ebx,.dx23
       add      .cx2,ebx

       movups   xmm0,.cey1
       movups   xmm1,.cey2
       movups   xmm2,.dey23q
       movups   xmm3,.dey13q
       paddd    xmm0,xmm3
       paddd    xmm1,xmm2
       movups   .cey1,xmm0
       movups   .cey2,xmm1

       mov      ebx,.dz13
       add      .cz1,ebx
       mov      edx,.dz23
       add      .cz2,edx

       inc      ecx
       cmp      cx,.y3
       jl       .loop23
    .loop23_done:

       mov      esp,ebp
ret   38

.call_line:

       pushad
       push     word .y_max
       push     word .y_min
       push     .cz1
       push     .cz2
       push     .z_buff
       push     .t_bmap
       push     .t_emap
       push     dword .cey2
       push     .cex2
       push     dword .cey1
       push     .cex1
       push     dword .cby2
       push     .cbx2
       push     dword .cby1
       push     .cbx1
       push     ecx

       mov      eax,.cx1
       sar      eax,ROUND
       mov      ebx,.cx2
       sar      ebx,ROUND

       call     two_tex_line_z

       popad
ret

two_tex_line_z:
;--------------in: eax - x1
;--------------    ebx - x2
;--------------    edi - pointer to screen buffer
;stack - another parameters :
.y      equ dword [ebp+4]
.bx1    equ  [ebp+8]   ;   ---
.by1    equ  [ebp+12]  ;       |
.bx2    equ  [ebp+16]  ;       |
.by2    equ  [ebp+20]  ;       |>   b. texture and e. texture coords
.ex1    equ  [ebp+24]  ;       |>   shifted shl ROUND
.ey1    equ  [ebp+28]  ;       |
.ex2    equ  [ebp+32]  ;       |
.ey2    equ  [ebp+36]  ;   ---
.emap   equ  [ebp+40]  ; b texture offset
.bmap   equ  [ebp+44]  ; e texture offset
.z_buff equ dword [ebp+48]
.z2     equ       [ebp+52]  ;   -- |>   z coords shifted
.z1     equ dword [ebp+56]  ;   --
.y_min  equ [ebp+60]
.y_max  equ [ebp+62]

.x1     equ dword [ebp-4]
.x2     equ dword [ebp-8]
.dbx    equ [ebp-12]
.dex    equ [ebp-16]
.dby    equ [ebp-20]
.dey    equ [ebp-24]
.dz     equ dword [ebp-28]
.cbx    equ [ebp-32]
.cex    equ [ebp-36]
.cby    equ [ebp-40]
.cey    equ [ebp-44]
.cz     equ dword [ebp-48]
.czbuff equ dword [ebp-52]

        mov     ebp,esp

        mov     ecx,.y
        cmp     cx,.y_min
        jl      .bl_end
        cmp     cx,.y_max  ;SIZE_Y
        jge     .bl_end

        cmp     eax,ebx
        jl      @f
        je      .bl_end

        xchg    eax,ebx
        movdqu  xmm0,.bx1
        movdqu  xmm1,.ex1
        movq    xmm2,.z2
        pshufd  xmm0,xmm0,01001110b
        pshufd  xmm1,xmm1,01001110b
        pshufd  xmm2,xmm2,11100001b
        movdqu  .bx1,xmm0
        movdqu  .ex1,xmm1
        movq     .z2,xmm2

    @@:
        push    eax
        push    ebx           ;store x1, x2
        movsx   ebx,[xres_var]
        cmp     .x1,ebx
        jge     .bl_end
        cmp     .x2,0
        jle     .bl_end

        mov     ebx,.x2
        sub     ebx,.x1

     ; sse  to avoid many divisions

       sub       esp,16
       cvtsi2ss  xmm3,ebx
       rcpss     xmm3,xmm3
       shufps    xmm3,xmm3,0

       cvtpi2ps  xmm0,.bx1      ; bx1; by1
       movlhps   xmm0,xmm0
       cvtpi2ps  xmm0,.ex1      ; ex1; ey1
       cvtpi2ps  xmm1,.bx2      ; bx2; by2
       movlhps   xmm1,xmm1
       cvtpi2ps  xmm1,.ex2      ; ex2; ey2
       subps     xmm1,xmm0

       mulps     xmm1,xmm3 ; xmm1 -> dby; dbx; dey; dex

       shufps    xmm1,xmm1,10001101b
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
        movsx   eax,[xres_var]
        cmp     .x2,eax  ;SIZE_X
        jl      @f
        mov     .x2,eax  ;SIZE_X
      @@:
    ;    mov     eax,SIZE_X       ;calc memory begin in buffers
        mov     ebx,.y
        mul     ebx
        mov     ebx,.x1
        add     eax,ebx
        shl     eax,2
        add     edi,eax           ; edi - screen
        mov     esi,.z_buff       ; z-buffer filled with dd variables
        add     esi,eax           ; esi - Z buffer

        mov     ecx,.x2
        sub     ecx,.x1
        ; init current variables
        push    dword .bx1 ;.by1 .ex1 .ey1 .z1 esi
        push    dword .ex1
        push    dword .by1
        push    dword .ey1

        push    .z1              ; current z shl CATMULL_SHIFT
        push    esi

                             ; hi - lo -> cbx; cex
        movups   xmm4,.cey   ; hi - lo -> cby; cey
        movups   xmm6,.dey
        mov      edx,.czbuff
        pxor     xmm0,xmm0

     .draw:

        mov     ebx,.cz
        cmp     ebx,dword[edx]
        jge     .skip

        movaps  xmm1,xmm4
        psrad   xmm1,ROUND
        movhlps xmm2,xmm1
        pslld   xmm1,TEX_SHIFT
        paddd   xmm2,xmm1
        movd    ebx,xmm2
        and     ebx,TEXTURE_SIZE
        psrlq   xmm2,32
        movd    esi,xmm2
        and     esi,TEXTURE_SIZE
        lea     ebx,[ebx*4]
        add     ebx,.emap
        lea     esi,[esi*4]         ;-  ; esi - current b. texture addres
        add     esi,.bmap


        movd      xmm1,[esi]
        movd      xmm2,[ebx]
        punpcklbw xmm1,xmm0
        punpcklbw xmm2,xmm0
        pmullw    xmm1,xmm2
        psrlw     xmm1,8
        packuswb  xmm1,xmm0
        movd      [edi],xmm1
     ;   mov       [edi+3],byte 0xff
        mov       ebx,.cz
        mov       dword[edx],ebx
     .skip:
        add     edi,4
        add     edx,4
        paddd   xmm4,xmm6 ;.dey

        mov     eax,.dz
        add     .cz,eax
        loop    .draw

  .bl_end:
        mov     esp,ebp
ret 60





