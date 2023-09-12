
if 0
merge_triangles:
; triangles with similar normal vector.....
     .piv   equ [ebp-4]
     .piv2  equ [ebp-8]



     push       ebp
     mov        ebp,esp


     mov        ebx,[triangles_count_var]
     shl        ebx,3
     add        ebx,200
     malloc     ebx
     push       eax

     malloc     ebx
     push       eax

     mov        edi,.piv2
     mov        esi,[triangles_ptr]
     cld
     mov        ecx,[triangles_count_var]
   @@:
     mov        eax,esi
     movsd
     stosd
     movsd
     stosd
     movsd
     stosd
     loop       @b


     mov        esi,.piv2
     mov        edi,.piv
     mov        ecx,[triangles_count_var]
     call       sort_hybrid1


     mov        esi,.piv2
     mov        ecx,[triangles_count_var]

     lodsd
     mov        ebx,eax
     lodsd







end if
if 0
do_square:
      ; in
      ;    ecx  = sqare size    ecx may be 64/32/16/8/4/2
      ;    edi  = ptr
      ;    every sqare 256X256 bytes  size

         push   ebp
         mov    ebp,esp
      .size equ [ebp-4]
      .col  equ [ebp-8]
         push   ecx
         push   eax

         cld
         xor    ebx,ebx
       .labB:
         push   ebx
         xor    ebx,ebx
         push   edi


       .labA:
         push   edi
;         random:
;  in  - ecx - min
;        edx - max
;  out - eax - random number
         push   ebx  edx
         xor    ecx,ecx
         mov    edx,255
         call   random
         mov    .col,eax
         pop    edx  ebx
         mov    ecx,.size
        @@:
         push   ecx
         mov    ecx,.size
         mov    eax,.col
         rep    stosb
         pop    ecx
         mov    eax,256
         sub    eax,.size
         add    edi,eax
         loop   @b
         pop    edi

         add    edi,.size  ;ecx
         add    ebx,.size  ;ecx
         cmp    ebx,256
         jb    .labA


         pop     edi

         pop     ebx
         mov     eax,.size
         shl     eax,8
         add     edi,eax
         add     ebx,.size
         cmp     ebx,256
         jb     .labB


         mov    esp,ebp
         pop    ebp
ret

do_fog:
     ; do 8 base squares

     push       ebp
     mov        ebp,esp
     sub        esp,12

     .sq_size   equ dword[ebp-4]
     .tex_ptr   equ dword[ebp-8]
     .bor_size  equ dword[ebp-12]

     mov        .tex_ptr,texmap
     mov        .sq_size,256*256
     mov        .bor_size,8

     mov        ecx,8
     mov        edi,.tex_ptr
   @@:
     push       ecx
     mov        ecx,.bor_size
     add        ecx,ecx
     mov        .bor_size,ecx
     push       edi
     call       do_square
     pop        edi
     add        edi,.sq_size
     pop        ecx
     loop       @b

 ;    blur fog   -  not blur   - interpolate ??


  ;   mov       edi,.tex_ptr
  ;   movd      ebx,4
  ;   movd      xmm0,[edi]
  ;   movd      xmm1,[edi+ebx]
  ;   mov       eax,ebx
  ;   shl       eax,8
  ;   movd      xmm3,[edi+eax]



     mov        ecx,9
   .labBB:
     push       ecx
     mov        esi,.tex_ptr
     add        esi,256+1
     mov        ecx,32*255*8*2
   @@:
     movups     xmm0,[esi-256]
     movups     xmm1,[esi-1]
     movups     xmm2,[esi+1]
     movups     xmm3,[esi+256]
     pavgb      xmm0,xmm1
     pavgb      xmm2,xmm3
     pavgb      xmm0,xmm2
     movups     [esi],xmm0
     add        esi,8
     loop       @b
     pop        ecx
     loop       .labBB




     mov        esp,ebp
     pop        ebp

ret

agregate_fog:
     ;  in esi fog buffer 8 fog templates




; do 4 fog textures
; to make animation - Just move textures
; to make final fog/cloud texture - calc overlapped sum



     push       ebp
     mov        ebp,esp
     sub        esp,32


     mov        edi,texmap

     cld
     mov        ebx,16
     mov        edx,16  ; - cube dim
     xor        ecx,ecx
   .llC:
     push       ecx
     push       edi
;     mov        esi,
;     imul       esi,esi
     mov        esi,512
     sub        esi,edx
     shl        esi,2

;     int3
 ; at first 64 X 64 boxes
 ; sec 32 X 32
 ; 3rd 16 X 16

     mov        ecx,ebx
 ;    shr        ecx,1
   .lllB:
     push       ecx
     push       edi
     mov        ecx,ebx
   .lllA:
     push       ecx
     push       edx
     rdtsc

   ;  mov        ah,al
   ;  push       ax
   ;  shl        eax,16
   ;  pop        ax
     pop        edx
     mov        ecx,edx
;     cmp        ecx,16
;     je         @f
;     shr        ecx,2
;   @@:
     push       edi                     ; \
    @@:                                 ; |
     push       ecx                     ; |
     mov        ecx,edx                 ; |
     rep        stosd                   ; |> box (edx shr 2) X (edx shr 2)
     pop        ecx                     ; |
     add        edi,esi                 ; |
     loop       @b                      ; /
 ;    cmp        edx,32
 ;    je         .br
     pop        edi
 ;    add        edi,16*4
     mov        eax,edx
     shl        eax,2
     add        edi,eax
     pop        ecx

     loop       .lllA

   ;  cmp        edx,32
   ;  je         .br

     pop        edi
     pop        ecx
     mov        eax,edx
     shl        eax,2
     shl        eax,9
   ;  dec        eax
     add        edi,eax  ;(16*4*512)-1
     loop       .lllB
     add        edx,edx
     shr        ebx,1
  ;   mov        edx,32
  ;   mov        ebx,8
     pop        edi
  ;   mov        eax,edx
  ;   shl        eax,5
     add        edi,256*4

     pop        ecx
     inc        ecx
     xor        esi,esi
     mov        eax,512*128*4-1024
     cmp        ecx,2
     cmovge     esi,eax      ; probably you will make list with adresses /ptrs
     add        edi,esi
     xor        esi,esi
     mov        eax,256*4
     cmp        ecx,3
     cmove      esi,eax
     add        edi,esi


     cmp        ecx,4
     jnz        .llC

   .br:



     mov        esp,ebp
     pop        ebp
ret
end if







if 0    ; fog disabled..
do_fog_seeds:
     push       ebp

  ;  mov    esi,long_pipe_derv_init
  ;  mov    edi,long_pipe_derv+12
  ;  mov    ecx,32 * 4
  ;  lea    ecx,[ecx*3 + 8]
  ;  or     edx,-1
  ;  call   init_long_pipe_derives



     mov       [rand_seed],50001 ;0xa1f5
     mov       edi,fog_seeds
     mov       ecx,8000     ; no of seeds
;     mov       eax,400
;     cvtsi2ss  xmm6,eax
;     shufps    xmm6,xmm6,0
     mov       eax,256
     cvtsi2ss  xmm5,eax
     shufps    xmm5,xmm5,0
     cld
    .las:
;     random:
;  in  - ecx - min
;        edx - max
;  out - eax - random number

      push      ecx
      mov       ecx,3
      movd      xmm1,edi
    @@:
      movd      xmm0,ecx
      mov       ecx,1
      mov       edx,512
      call      random
      push      eax
      movd      ecx,xmm0
      loop      @b
      movd      edi,xmm1
      movups    xmm7,[esp]
;      movups    xmm7,[esp+12]
      add       esp,12
      mov       eax,255
      cvtsi2ss  xmm1,eax
      shufps    xmm1,xmm1,11000000b
  ;    xorps     xmm1,xmm1
  ;    cvtdq2ps  xmm1,xmm1
                                ; 1.0 - 400.0 values
      cvtdq2ps  xmm7,xmm7
      subps     xmm7,xmm5

      movaps    xmm2,xmm7
      pand      xmm2,[zero_hgst]
      mulps     xmm2,xmm2
      haddps    xmm2,xmm2
      haddps    xmm2,xmm2
      rsqrtps   xmm2,xmm2
      mulps     xmm2,xmm7
      movups    [edi],xmm2         ; normalized vector
      movups    [edi+12],xmm1      ; position
      mov       [edi+24],dword 0x00ffffff  ; col
      add       edi,28
      pop       ecx
      dec       ecx
      jnz       .las
   ;   loop      .las

      pop         ebp
     ; 80000 fog seeds
ret
end if
;==============================================================
if 0
move_fog_seeds:

    mov      esi,fog_seeds
    mov      eax,1
    mov      ebx,511
    cvtsi2ss xmm6,eax
    cvtsi2ss xmm7,ebx
    shufps   xmm6,xmm6,0
    shufps   xmm7,xmm7,0
    xorps    xmm5,xmm5
    mov      ecx,800
  .lbbb:

    movups  xmm1,[esi]         ; vec
    movups  xmm2,[esi+12]      ; pos
    movaps  xmm0,xmm1
    mulps   xmm0,xmm6
    addps   xmm2,xmm0
    movaps  xmm3,xmm2
    movaps  xmm4,xmm2

    cmpltps  xmm3,xmm5
    cmpltps  xmm4,xmm7
    xorps    xmm3,xmm4
    pcmpeqd  xmm4,xmm4
    xorps    xmm3,xmm4
    pslld    xmm3,31         ; if pos exceed - negate vec
 ;   pslld   xmm4,31
 ;   xorps   xmm3,xmm4
    xorps   xmm1,xmm3
  ;  xorps   xmm1,xmm4
    maxps   xmm2,xmm5
    minps   xmm2,xmm7
    movups  [esi],xmm1
    movlps  [esi+12],xmm2
    movhlps xmm2,xmm2
    movss   [esi+20],xmm2
  @@:
    add     esi,28
    loop    .lbbb
ret
end if
;==========================================================
if 0
render_fog:
     push   ebp
     mov    ebp,esp
     sub    esp,28

     .factroX equ  [ebp-4]
     .factorY equ  [ebp-8]
     .ptr     equ  [ebp-12]
     .Zbuff   equ  [ebp-16]
     .yres    equ  [ebp-20]
     .xres    equ  [ebp-24]
     .xres4   equ  [ebp-28]

    mov    esi,long_pipe_derv_init
    mov    edi,long_pipe_derv+12

    mov    ecx,32 * 4
    lea    ecx,[ecx*3 + 8]
    or     edx,-1
    call   init_long_pipe_derives


    mov       eax,1
    mov       ebx,511
    cvtsi2ss  xmm6,eax
    cvtsi2ss  xmm7,ebx
    shufps    xmm6,xmm6,0
    shufps    xmm7,xmm7,0
    xorps     xmm5,xmm5


    mov       ebx,long_pipe_derv + 24
    mov       eax,fog_seeds
    mov       ecx,2
    mov       edx,counter
    xorps     xmm1,xmm1
    inc       dword[edx]
    cvtsi2ss  xmm1,[edx]
    shufps    xmm1,xmm1,11110000b

  @@:
    movups    xmm0,[eax]
 ;   movaps    xmm4,xmm0
    mulps     xmm0,xmm1
    movups    xmm2,[ebx]
    addps     xmm2,xmm0
    movlps    [ebx],xmm2
;    movaps    xmm3,xmm2
;    cmpltps   xmm3,xmm6
;    cmpltps   xmm2,xmm7
;    pxor      xmm2,xmm3
;    pslld     xmm2,31
;    pand      xmm2,[zero_hgst_dd]
;    pxor      xmm4,xmm2
;    movups    [eax],xmm4
    add       ebx,12
    add       eax,28
    loop      @b

;end if




;if 0

       mov      esi,long_pipe_derv
       mov      ecx,24
       inc      [counter]
       cvtsi2ss xmm2,[counter]
       mov      eax,0.001
       movd     xmm0,eax
       mulps    xmm0,xmm2
       shufps   xmm0,xmm0,0


     @@:
       movups   xmm1,[esi]
       movaps   xmm4,xmm1
       subps    xmm1,xmm0
       movaps   xmm3,xmm1
       movaps   xmm2,xmm1
       cmpltps  xmm3,xmm0
       cmpltps  xmm2,[the_one]
       pxor     xmm2,xmm3
       pcmpeqd  xmm7,xmm7
       pxor     xmm7,xmm2
       pxor     xmm7,xmm0
       subps    xmm4,xmm0
       movups   [esi],xmm4
       add      esi,16
       loop     @b
;end if

       mov     edx,[long_pipe_vert_ptr]
       mov     eax,(2 + 4) shl 3             ; one segment
       mov     ebx,32 * 3 * 5 + 8            ; segments count
       mov     ecx,long_pipe_derv

       mov     esi,1  ; bspl [lpcurve_tp]
       call    calc_long_curve
   ;    push    [long_pipe_vert_ptr]
   ;    push    dword 16 * 16 * 8  + 8
   ;    call    normalize_object1

     mov        edi,[Zbuffer_ptr]
     mov        .Zbuff,edi


     cld
     movzx      ecx,[xres_var]
     movzx      ebx,[yres_var]
     mov        .xres,ecx
     mov        .yres,ebx
     cld
     imul        ecx,ebx
     xor         eax,eax
     rep         stosd         ; clear


   ;  cvtpi2ps    xmm1,.xres

     mov         eax,200
     mov         ebx,260
     cvtsi2ss    xmm2,eax
     cvtsi2ss    xmm3,ebx
     shufps      xmm2,xmm2,0
     shufps      xmm3,xmm3,0
   ;  draw l crv
     mov       esi,[long_pipe_vert_ptr]
     mov       ecx,2400
  @@:
     movups    xmm0,[esi]
     mulps     xmm0,xmm2
     addps     xmm0,xmm3
     cvtps2dq  xmm0,xmm0
     sub       esp,8
     movlps    [esp],xmm0
     pop       eax
     pop       ebx
     mov       edx,.xres
     imul      ebx,edx
     add       ebx,eax
     lea       edi,[ebx*4]
     add       edi,.Zbuff
     mov       eax,0xfff
     stosd
     add       esi,12
     loop      @b


  ;   move  fog seeds cloud shape depend



 ; jmp .draw2
     mov         eax,.xres
     sub         eax,6
     shl         eax,2
     mov         .xres4,eax

     mov       esi,fog_seeds
     mov       ecx,800
     pcmpeqd   xmm2,xmm2
     pslld     xmm2,31

     mov       eax,0xfff
     movd      xmm5,eax
     pshufd    xmm5,xmm5,0
   .LLP:
     push      ecx
     movups    xmm0,[esi+12]  ; position
     movups    xmm1,[esi]  ; vec
     addps     xmm0,xmm1

     movlps    [esi+12],xmm0
     movhlps   xmm3,xmm0
     movss     [esi+20],xmm3
 ;    movaps    xmm3,xmm0
     cvtps2dq  xmm0,xmm0
     movd      edx,xmm0
     psrldq    xmm0,4
     movd      edi,xmm0
     imul      edx,.xres
     add       edi,edx
     shl       edi,2
     add       edi,.Zbuff
     mov       eax,.xres
     shl       eax,3
     add       eax,edi
     movups    xmm7,[edi]
     movups    xmm6,[edi+16]
     movups    xmm4,[eax]
     movups    xmm3,[eax+16]
     pcmpeqd   xmm7,xmm5
     pcmpeqd   xmm6,xmm5
     pcmpeqd   xmm4,xmm5
     pcmpeqd   xmm3,xmm5

     por       xmm6,xmm7
     por       xmm3,xmm4
     por       xmm3,xmm6
     pmovmskb  eax,xmm3
     or        ax,ax
     jz        @f

     pxor      xmm1,xmm2
     movlps    [esi],xmm1
     movhlps   xmm1,xmm1
     movss     [esi+8],xmm1
  @@:
     mov       eax,[esi+24]
     mov       ecx,6
   @@:
   ;  stosd
   ;l  stosd
   ;  stosd
   ;  stosd
   ;  stosd
   ;  stosd
     add       edi,.xres4
     loop      @b

     add       esi,28
     pop       ecx
     dec       ecx
     jnz       .LLP
    ; loop      .LLP

   ;  jmp       .draw2
     ; try blur
     mov       ecx,.xres
     mov       ebx,.yres
     sub       ebx,6
     imul      ecx,ebx
  ;   shr       ecx,1
   ;  shl       ecx,1
   ;  mov       ecx,32000
     movd      xmm7,ecx
     mov       ecx,2
   .lbb:
     push      ecx
     movd      ecx,xmm7
     mov       esi,.Zbuff
     mov       ebx,.xres
     shl       ebx,2
     add       esi,ebx  ; x res * 4

     mov       edx,ebx  ;.xres
     neg       edx
    @@:
     movups    xmm1,[esi-4]
     movups    xmm2,[esi+4]
     movups    xmm3,[esi+edx]
     movups    xmm4,[esi+ebx]
     pavgb     xmm1,xmm2
     pavgb     xmm3,xmm4
     pavgb     xmm1,xmm3
     movups    [esi],xmm1
     add       esi,4
     loop      @b
     pop       ecx
     loop      .lbb
   .draw2:
     mov        esi,.Zbuff
     mov        edi,[screen_ptr]
     cld
     mov        ecx,.xres
     dec        ecx
     mov        ebx,.yres
     imul       ecx,ebx

   .bb:
     lodsd
     or         eax,eax
     jz         @f

     movd       xmm0,eax
     movd       xmm1,[edi]
     paddusb    xmm0,xmm1
     movd       eax,xmm0
     mov        [edi],eax
  ;   stosd
   @@:
     add        edi,4
     loop       .bb
  .enb:


     mov        esp,ebp
     pop        ebp
   ret

end if
;==========================================