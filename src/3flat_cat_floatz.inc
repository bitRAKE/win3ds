CATMULL_SHIFT equ 8


flat_triangle_z_float:
;  Procedure draw triangle with Z cordinate interpolation ---------
;  (Catmull  alghoritm). This version uses float z coordinate -----
;  interpolation and inner loop optimized using SSE2 instruction---
;  MaskMovDQU. ----------------------------------------------------
;  ----------------in - eax - x1 shl 16 + y1 ----------------------
;  -------------------- ebx - x2 shl 16 + y2 ----------------------
;  -------------------- ecx - x3 shl 16 + y3 ----------------------
;  -------------------- edx - color 0x00RRGGBB --------------------
;  -------------------- esi - pointer to Z-buffer -----------------
;  -------------------- edi - pointer to screen buffer-------------
;  -------------------- stack : z coordinates
;  -------------------- Z-buffer : each delta z variable as dword
;  -------------------- float , coords as dword float

.z1     equ [ebp+4]
.z2     equ [ebp+8]    ; each z coordinate as dword float
.z3     equ dword[ebp+12]
.x_res  equ dword[ebp+16]
.y_res  equ dword[ebp+20]

.col    equ dword[ebp-4]
.x1     equ word[ebp-6]
.y1     equ word[ebp-8]
.x2     equ word[ebp-10]
.y2     equ word[ebp-12]
.x3     equ word[ebp-14]
.y3     equ word[ebp-16]

.dx12   equ dword[ebp-20]
;.dz12   equ dword[ebp-24]
.dx13   equ dword[ebp-24]
.dz13   equ dword[ebp-28]
.dz12   equ dword[ebp-32]
;.dz13   equ dword[ebp-32]
.dx23   equ dword[ebp-36]
;.dz13M  equ      [ebp-40]
.dz23   equ dword[ebp-44]
.zz1    equ dword[ebp-48]
.zz2    equ dword[ebp-52]
.temp   equ [ebp-56]
;.zz2M   equ qword[ebp-52]
;.dz12M  equ qword[ebp-32]
;.dz23M  equ qword[ebp-44]
;if Ext>=MMX
;        emms
;end if
        mov     ebp,esp
        fninit

        push    edx            ; store edx in variable .col
      .sort2:
        cmp     ax,bx
        jle     .sort1
        xchg    eax,ebx
        movlps  xmm0,.z1
        shufps  xmm0,xmm0,11100001b
        movlps  .z1,xmm0
      .sort1:
        cmp     bx,cx
        jle     .sort3
        xchg    ebx,ecx
        movlps  xmm0,.z2
        shufps  xmm0,xmm0,11100001b
        movlps  .z2,xmm0
        jmp     .sort2
      .sort3:
        push    eax            ; store triangle coordinates in user friendly variables
        push    ebx
        push    ecx
         mov      edx,80008000h  ; eax,ebx,ecx are ANDd together into edx which means that
         and      edx,ebx        ; if *all* of them are negative a sign flag is raised
         and      edx,ecx
         and      edx,eax
         test     edx,80008000h  ; Check both X&Y at once
         jne      .ft_loop2_end
       ;  cmp      ax,SIZE_Y
       ;  jle      @f
       ;  cmp      bx,SIZE_Y
       ;  jle      @f
       ;  cmp      cx,SIZE_Y
       ;  jge      @f
       ;  ror      eax,16
       ;  ror      ebx,16
       ;  ror      ecx,16
       ;  cmp      ax,SIZE_X
       ;  jle      @f
       ;  cmp      bx,SIZE_X
       ;  jle      @f
       ;  cmp      cx,SIZE_X
       ;  jle      @f
       ;  jmp      .ft_loop2_end
       ;@@:
        sub     esp,48 ;52-12-4

        mov     bx,.y2       ; calc delta 12
        sub     bx,.y1
        jnz     .ft_dx12_make
        mov     .dx12,0
        mov     .dz12,0.0
        jmp     .ft_dx12_done
   .ft_dx12_make:
        mov     ax,.x2
        sub     ax,.x1
        cwde
        movsx   ebx,bx
        shl     eax,ROUND
        cdq
        idiv    ebx
        mov     .dx12,eax

;        mov     ax,.z2
;        sub     ax,.z1
;        cwde
;        shl     eax,CATMULL_SHIFT
;        cdq
;        idiv    ebx
;        mov     .dz12,eax
         fninit
         fld     dword .z2
         fsub    dword .z1
         mov     .temp,ebx
         fidiv   dword .temp
         fstp    .dz12
  .ft_dx12_done:
        mov     bx,.y3       ; calc delta 13
        sub     bx,.y1
        jnz     .ft_dx13_make
        mov     .dx13,0
        mov     .dz13,0.0
   ;     mov     dword .dz13M,0
        jmp     .ft_dx13_done
   .ft_dx13_make:
        mov     ax,.x3
        sub     ax,.x1
        cwde
        movsx   ebx,bx
        shl     eax,ROUND
        cdq
        idiv    ebx
        mov     .dx13,eax

;        mov     ax,.z3
;        sub     ax,.z1
;        cwde
;        shl     eax,CATMULL_SHIFT
;        cdq
;        idiv    ebx
;        mov     .dz13,eax
;        mov     dword .dz13M,eax
         fld     .z3
         fsub    dword .z1
         mov     .temp,ebx
         fidiv   dword .temp
         fstp    .dz13

    .ft_dx13_done:
        mov     bx,.y3       ; calc delta 23
        sub     bx,.y2
        jnz     .gt_dx23_make
        mov     .dx23,0
        mov     .dz23,0.0
        jmp     .gt_dx23_done
   .gt_dx23_make:
        mov     ax,.x3
        sub     ax,.x2
        cwde
        movsx   ebx,bx
        shl     eax,ROUND
        cdq
        idiv    ebx
        mov     .dx23,eax

;        mov     ax,.z3
;        sub     ax,.z2
;        cwde
;        shl     eax,CATMULL_SHIFT
;        cdq
;        idiv    ebx
;        mov     .dz23,eax
         fld     .z3
         fsub    dword .z2
         mov     .temp,ebx
         fidiv   dword .temp
         fstp    .dz23

    .gt_dx23_done:

        mov     edx,.z1
;        shl     edx,CATMULL_SHIFT
        mov     .zz1,edx
        mov     .zz2,edx
        movsx   eax,.x1
        shl     eax,ROUND    ; eax - x1
        mov     ebx,eax      ; ebx - x2
;if Ext>=MMX
;        movq    mm0,.zz2M
;end if
        mov     cx,.y1
        cmp     cx,.y2
        jge     .ft_loop1_end
     .ft_loop1:

        pushad
        push    .y_res
        push    .x_res
        push    .col
        push    cx          ; y
        sar     ebx,ROUND
        push    bx          ; x2
        sar     eax,ROUND
        push    ax          ; x1
;if Ext>=MMX
;        sub     esp,8
;        movq    [esp],mm0       ;
;else
        push    .zz2        ; z2 shl CATMULL_SHIFT
        push    .zz1        ; z1 shl CATMULL_SHIFT
;end if
        call    flat_line_z_float

        popad

        add     eax,.dx13
        add     ebx,.dx12
;if  Ext>=MMX
;        paddd   mm0,.dz12M
;else

;        mov     edx,.dz13
;        add     .zz1,edx
;        mov     edx,.dz12
;        add     .zz2,edx
        fninit
        fld     .zz1
        fadd    .dz13
        fstp    .zz1
        fld     .zz2
        fadd    .dz12
        fstp    .zz2
;end if
        inc     cx
        cmp     cx,.y2
        jl      .ft_loop1
    .ft_loop1_end:

;        movsx   edx,.z2
;        shl     edx,CATMULL_SHIFT
        mov     edx,.z2
        mov     .zz2,edx
        movsx   ebx,.x2
        shl     ebx,ROUND
;if Ext>=MMX
;        movq    mm0,.zz2M
;;        push    .dz13    ; exchange
;;        pop     .dz12
;;        push    .dz23    ; exchange
;;        pop     .dz13
;end if
        mov     cx,.y2
        cmp     cx,.y3
        jge     .ft_loop2_end
     .ft_loop2:
        pushad
        push    .y_res
        push    .x_res
        push    .col
        push    cx
        sar     ebx,ROUND
        push    bx
        sar     eax,ROUND
        push    ax          ; x1
;if Ext>=MMX
;        sub     esp,8
;        movq    [esp],mm0
;else
        push    .zz2        ; z2 shl CATMULL_SHIFT
        push    .zz1        ; z1 shl CATMULL_SHIFT
;end if
        call    flat_line_z_float

        popad

        add     eax,.dx13
        add     ebx,.dx23
;if  Ext>=MMX
;        paddd   mm0,.dz23M
;else
;        mov     edx,.dz13
;        add     .zz1,edx
;        mov     edx,.dz23
;        add     .zz2,edx
        fninit
        fld     .zz1
        fadd    .dz13
        fstp    .zz1
        fld     .zz2
        fadd    .dz23
        fstp    .zz2

;        mov     edx,.dz13
;        add     .zz1,edx
;        mov     edx,.dz12
;        add     .zz2,edx
;end if
        inc     cx
        cmp     cx,.y3
        jl      .ft_loop2
     .ft_loop2_end:

        mov esp,ebp
ret 20

flat_line_z_float:
;----------------
;-------------in edi - pointer to screen buffer ----------------------------------
;--------------- esi - pointer to z-buffer (each Z varible dword)-----------------
;----------stack Z coords - (each z coordinate 32 bit float)------------------
.z1    equ  [ebp+4]
.z2    equ dword [ebp+8]
.x1    equ [ebp+12]
.x2    equ word  [ebp+14]
.y     equ word  [ebp+16]
.col   equ dword [ebp+18]
.x_res equ       [ebp+22]
.y_res equ       [ebp+26]

.dz equ dword [ebp-4]
.dzIV  equ ebp-8
.dzIII equ ebp-12
.dzII  equ ebp-16
.dzI   equ ebp-20
.czIV  equ ebp-24
.czIII equ ebp-28
.czII  equ ebp-32
.czI   equ ebp-36
.temp  equ ebp-40
.rest  equ ebp-44
     fninit
     mov        ebp,esp
     sub        esp,68

     mov        ax,.y
     or         ax,ax
     jl         .fl_quit

     inc        ax
     cmp        ax,.y_res ;SIZE_Y-1
     jg         .fl_quit


     mov        eax,.x1
     cmp        ax,.x2
     je         .fl_quit
     jl         .fl_ok

;     xchg       ax,.x2
;     mov        dx,x2.x1,ax
     ror        eax,16
     mov        .x1,eax
     movlps     xmm0,.z1
     shufps     xmm0,xmm0,11100001b
     movlps     .z1,xmm0
   .fl_ok:
     mov         ax,.x_res
     cmp        .x1,ax
;l     cmp        .x1,SIZE_X-1
     jg         .fl_quit
     cmp        .x2,0
     jle        .fl_quit

;     mov        eax,.z2
;     sub        eax,.z1
;     cdq
;     mov        bx,.x2
;     sub        bx,.x1
;     movsx      ebx,bx
;     idiv       ebx

     fld       .z2
     fsub      dword .z1
     mov       bx,.x2
     sub       bx,.x1
     movsx     ebx,bx
     mov       [.temp],ebx
     fidiv     dword [.temp]
     fstp      .dz
;;     mov        .dz,eax                ; calculated delta - shifted .dz
;     push       eax



     cmp        word .x1,0
     jge        @f
     movsx      ebx,word .x1
     neg        ebx
     mov        [.temp],ebx
     fld        .dz
     fimul      dword [.temp]
     fadd       dword .z1
     fstp       dword .z1
;     imul       ebx
;     add        .z1,eax
     mov        word .x1,0
    @@:
     mov        eax,.x_res
     cmp        .x2,ax
  ;   cmp        .x2,SIZE_X
     jl         @f
     mov        .x2,ax   ;SIZE_X
    @@:
     mov        edx,.x_res
     movsx      eax,.y
     mul        edx                  ; edi = edi + (SIZE_X * y + x1)*4
     movsx      edx,word .x1
     add        eax,edx
        ; esi = esi + (SIZE_X * y + x1)*4
     shl        eax,2
     add        esi,eax
     add        edi,eax

     mov        cx,.x2
     sub        cx,.x1
     movzx      ecx,cx

     mov        eax,.col
    ; mov        ebx,.z1  ; ebx : curr. z
   ;  mov        edx,.dz
   ;  dec        ecx
     movss      xmm2,.z1
     shufps     xmm2,xmm2,0
     movss      xmm3,.dz
     shufps     xmm3,xmm3,0
     movaps     xmm1,xmm3
     mulps      xmm3,[muler0123]
     addps      xmm2,xmm3       ; xmm2 -> cz
     addps      xmm1,xmm1
     addps      xmm1,xmm1       ; xmm1 -> dz

     mov        eax,.col
  ;   or         eax,0xff000000

     movd       xmm7,eax
     shufps     xmm7,xmm7,0

     mov        word [.rest],0
     shr        ecx,1
     jnc        @f
     inc        word [.rest]
  @@:
     shr        ecx,1
     jnc        @f
     add        word  [.rest],2
  @@:
     jecxz      .draw_last

   .ddraw:
     movups     xmm0,[esi]  ; esi -> pointer to z buffer

     cmpnleps   xmm0,xmm2;xmm5   ; packed compare Z buffer
     pmovmskb   eax,xmm0          ; check cause if all bits are zeroed
     or         eax,eax           ; xmm0 -> mask
     jz         @f
if (Ext=SSE2)|(Ext=SSE3)

     maskmovdqu xmm7,xmm0         ; draw color
     xchg       esi,edi
     maskmovdqu xmm2,xmm0         ; actualize z buffer
     xchg       esi,edi
else    if Ext>=SSE4.1
     movups     xmm6,[edi]
     pblendvb   xmm6,xmm7         ; draw color
     movups     [edi],xmm6
     movups     xmm5,[esi]
     pblendvb   xmm5,xmm2         ; actulaize z buffer
     movups     [esi],xmm5
end if

   @@:
     add        edi,16
     add        esi,16
     addps      xmm2,xmm1
     loop       .ddraw

   .draw_last:
     movzx      ecx,word[.rest]
     jecxz      .fl_quit
;     psrldq     xmm2,12
;     addss      xmm2,.dz
     mov        eax,.col
     or         eax,0xff000000

  ;   xor        ebx,ebx
   .ddraw_last:
     movaps     xmm0,xmm2
;     movups     xmm1,[esi]
     cmpnless   xmm0,[esi]        ; compare Z buffer
     pmovmskb   ebx,xmm0          ; check cause if all bits are zeroed
     test       ebx,0x00000001
     jnz        @f
     mov        dword[edi],eax
     movss      dword[esi],xmm2
   @@:

  ;   addss      xmm2,.dz
     psrldq     xmm2,4
     add        esi,4
     add        edi,4
     loop       .ddraw_last
   .fl_quit:

     mov   esp,ebp
ret 26
