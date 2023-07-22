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
;===========================================================
make_series:
;  clone/copy current  object
    push        ebp
    mov         ebp,esp
    sub         esp,28

    .p_ptr               equ [ebp-28]
    .tris_ptr            equ [ebp-24]
    .points_count_var    equ dword[ebp-20]
    .triangles_count_var equ dword[ebp-16]
    .points_r_ptr        equ dword[ebp-12]
    .triangles_ptr       equ dword[ebp-8]
    .points_rotated_ptr  equ dword[ebp-4]

     lea   edi,.points_count_var
     lea   esi,[points_count_var]
     cld
     movsd
     movsd
     movsd
     movsd
     movsd

    mov         ebx,.points_count_var
    lea         ebx,[ebx*3]
    shl         ebx,3
    add         ebx,1000
    malloc      ebx
    mov         .p_ptr,eax


    mov         ebx,.triangles_count_var
    lea         ebx,[ebx*3]
    shl         ebx,3
    add         ebx,1000
    malloc      ebx
    mov         .tris_ptr,eax

    mov         edi,eax
    mov         esi,.triangles_ptr
    mov         ecx,.triangles_count_var
    lea         ecx,[ecx*3]

    push        ecx
    push        esi
    cld
    rep         movsd

    pop         esi
    pop         ecx

    mov         edx,.points_count_var    ; make tris copy
   @@:
    lodsd
    add         eax,edx
    stosd
    loop        @b


    movzx       ebx,[tolerancy_flag]
    cvtsi2ss    xmm6,ebx
    mulss       xmm6,[scale]
    mov         eax,0.3
    movd        xmm7,eax
    mulss       xmm7,xmm6
    mov         ecx,.points_count_var
    push        ecx

    lea         ecx,[ecx*3]
    mov         esi,.points_rotated_ptr
    push        esi


    mov         edi,.p_ptr
    rep         movsd
    pop         esi
    pop         ecx
  .b1:
    lodsd
    movd        xmm0,eax
    addps       xmm0,xmm7
    movd        eax,xmm0
    stosd
    movsd
    movsd
    loop        .b1

    mfree       [points_r_ptr]
    mfree       [triangles_ptr]

    mov         eax,[points_count_var]
    add         eax,eax
    mov         [points_count_var],eax
    mov         eax,[triangles_count_var]
    add         eax,eax
    mov         [triangles_count_var],eax

    mov         ebx,.p_ptr
    mov         edx,.tris_ptr
    mov         [points_r_ptr],ebx
    mov         [triangles_ptr],edx

    mov         esp,ebp
    pop         ebp
ret

;============================================================


calc_combo:

    push    ebp
    mov     ebp,esp
    ; Calc all parameters - only triangles list and points list are provided as input.
    ; In future I will use it instead preapare_object proc.  ???
    ; I want do some pre calculation (chunks, dead tri rem, normals bumps/texture
    ; calcs, 33 vert rem) quick and simply after all editing routines.
    ; Main goal is unify calculations and prevent bugs, wich causes variety of sub
    ; calculation options.
    .mem_sign equ dword [ebp-4]
    .tri_ch   equ [ebp-8]
    .t_ptr    equ [ebp-12]

     push     eax
;     cmp      .mem_sign,'bez'
;     je       .bezier
     call     remove_dead_tri
     mov      eax,[triangles_ptr]
     mov      ebx,[points_r_ptr]
     mov      ecx,[triangles_count_var]
     mov      edx,[points_count_var]
     call     remove_unused_verticesB
     mov      [points_count_var],ecx
     cmp      .mem_sign,'firs'
     je       .no_mem_work
;     cmp      .mem_sign,'nmem'
     mov      eax,33       ; not free tri and vert
     call     free_mem_for_tp
     xor      eax,eax ; not alloc for tri and vert
     call     alloc_mem_for_tp1
 .no_mem_work:
    push       dword [points_r_ptr]
    push       [points_count_var]
    call       normalize_object1
; .bezier:
    call     init_triangles_normals
    call     init_point_normals
    mov      eax,[tex_scale]
    call     calc_bumpmap_coords
    xor      eax,eax
    call     detect_chunks
    mov      [chunks_ptr],ebx
    mov      [chunks_count],ecx

    call     sort_chunks
    call     do_edges_list_ch
  ;  mov      [edges_count],ecx
;    call     write_info
;    call     draw_menu

    mov      esp,ebp
    pop      ebp

ret

;========================================================================
if 0
aabb_inter:  ; axis aligned bounding box intersection
; in:
;       xmm0 - ray direction
;       xmm1 - ray origin
;       xmm2 - box min x,y,z
;       xmm3 - box max x,y,z
; out:
;       eax = 0 -> ray intersects box
;       eax = 0xffffff -> no intersection
      push    ebp
      mov     ebp,esp
      and     ebp,-16
      sub     esp,120

       .dir     equ [ebp-16]
       .dirz    equ [ebp-8]
       .origin  equ [ebp-32]
       .box_min equ [ebp-48]
       .box_max equ [ebp-64]

       .tmin    equ [ebp-80]
       .tymin   equ [ebp-76]
       .tzmin   equ [ebp-72]

       .tmax    equ [ebp-96]
       .tymax   equ [ebp-92]
       .tzmax   equ [ebp-88]


       rcpps   xmm7,xmm0
       movaps  .box_min,xmm2
       movaps  .box_max,xmm3
       movaps  .dir,xmm0
       movaps  .origin,xmm1
       movaps  xmm6,xmm2
       movaps  xmm5,xmm3
       subps   xmm6,xmm0
       subps   xmm5,xmm0
       mulps   xmm6,xmm7    ; xmm6 -  min
       mulps   xmm5,xmm7    ; xmm5  - max
       movaps  xmm0,xmm6
       minps   xmm6,xmm5
       maxps   xmm5,xmm0
       movaps  .tmin,xmm6
       movaps  .tmax,xmm5    ;  cmpnltss
       cmpnltss xmm6,.tymax  ;tmin > tymax ; 11 if grt
       cmpless  xmm5,.tymin  ;tmax <= tymin ; 11 if grt
       orps    xmm6,xmm5
;       movd    eax,xmm6
;       or      eax,eax
;       jnz     @f            ; false

       movss   xmm0,.tmin
       movss   xmm1,.tmax
       maxss   xmm0,.tymin
       minss   xmm1,.tymax

       cmpnltss xmm0,.tzmax  ; tmin >  tzmax
       cmpless  xmm1,.tzmin  ; tmax <= tzmin
       orps    xmm0,xmm1
       orps    xmm0,xmm6
       movd    eax,xmm0

       add     esp,120
       pop     ebp
ret
end if



;==========================================================================

intersect_tri: ; Moeller-Trumbore method
; in:
;     xmm0 - ray direction  ; should be normalized
;     xmm1 - ray orgin
;     xmm2 - tri vert1
;     xmm3 - tri vert2
;     xmm4 - tri vert3
;     if  eax = 1 - intersction with edge
;        xmm6 - edge lenght
;     if  eax = 0 - intersect with ray (classic)
; out:
;     eax  = 1 - intersection occured
;     xmm0 - float lo -> hi = t, v, u, ...
      push    ebp
      mov     ebp,esp
      and     ebp,-16
      sub     esp,280
      sub     ebp,128      ; make shorter locals adreses

       .dir    equ [ebp-16]
       .origin equ [ebp-32]
       .ta     equ [ebp-48]
       .tb     equ [ebp-64]
       .tc     equ [ebp-80]
       .tvec   equ [ebp-96]
       .pvec   equ [ebp-112]
       .qvec   equ [ebp-128]

       .e1     equ [ebp]
       .ift    equ dword[ebp+16]

       .invdet equ [ebp+20]
       .det    equ [ebp+24]
       .ed_l   equ [ebp+28]

       .u      equ [ebp+40]
       .v      equ [ebp+36]
       .t      equ [ebp+32]

       .e2        equ [ebp+48]
       .zero_hgst equ [ebp+64]
       .eps       equ [ebp+80] ;  \
       .epsminus  equ [ebp+84] ;  |    dont change order
       .epsone    equ [ebp+88] ;  /
       .cross_a   equ dword[ebp+96]



      movups    xmm7,[eps_inter]
      mov       .cross_a,cross_aligned
      movaps    .eps,xmm7

      movaps    xmm7,[zero_hgst]
      movaps   .dir,xmm0
      movaps   .origin,xmm1
      movaps   .ta,xmm2
      movaps   .tb,xmm3
      movaps   .tc,xmm4
      movaps    .zero_hgst,xmm7
      mov      .ift,eax
      movss    .ed_l,xmm6
      subps    xmm3,xmm2
      subps    xmm4,xmm2
      andps    xmm3,xmm7
      andps    xmm4,xmm7
      movaps   .e1,xmm3
      movaps   .e2,xmm4

      lea      esi,.dir
      lea      edi,.e2
      lea      ebx,.pvec

      call     .cross_a

      movaps   xmm0,.e1
      mulps    xmm0,.pvec
 ;     andps    xmm0,[zero_hgst_dd]
      haddps   xmm0,xmm0
      haddps   xmm0,xmm0
      movss    .det,xmm0
      comiss   xmm0,.eps
      jl       @f

      rcpss    xmm0,.det
      movss    .invdet,xmm0

      movaps   xmm0,.origin
      subps    xmm0,.ta
      andps    xmm0,.zero_hgst
      movaps   .tvec,xmm0

      mulps    xmm0,.pvec
      haddps   xmm0,xmm0
      haddps   xmm0,xmm0
      mulss    xmm0,.invdet
      movss    xmm1,xmm0
      movss    .u,xmm0
      cmpnless xmm1,.epsone
      cmpnless xmm0,[epsminus]
      pxor     xmm1,xmm0
      movd     eax,xmm1
      or       eax,eax
      jz       @f

      lea      esi,.tvec
      lea      edi,.e1
      lea      ebx,.qvec
      call     .cross_a

      movaps   xmm0,.dir
      mulps    xmm0,.qvec
      haddps   xmm0,xmm0
      haddps   xmm0,xmm0
      mulss    xmm0,.invdet
      movss    .v,xmm0
      movss    xmm1,xmm0
      addss    xmm1,.u
      cmpnless xmm1,.epsone
      cmpnless xmm0,.epsminus
      pxor     xmm1,xmm0
      movd     eax,xmm1
      or       eax,eax
      jz       @f

      movaps   xmm1,.e2
      mulps    xmm1,.qvec
      haddps   xmm1,xmm1
      haddps   xmm1,xmm1
      mulss    xmm1,.invdet
      movss    .t,xmm1
      comiss   xmm1,.eps
      jl       @f
      xor      ebx,ebx
      mov      eax,1
      cmp      .ift,ebx
      je       .end       ; ok intersect occured, no edge cause

      movss    xmm0,.t      ; else check with edge lenght
      cmpnless xmm0,.eps
      cmpnless xmm1,.ed_l
      xorps    xmm0,xmm1
      movd     ebx,xmm0
      or       ebx,ebx
      jz       @f
      jmp      .end
   @@:
      xor      eax,eax
    .end:
      movaps   xmm0,.t
      add      esp,280
      pop      ebp
ret
;====================================================================
mark_colided_edges:
; Proc has function of smothing inside edges also.
;   if eax = 1,2 smooth inside edges chose method

   push    eax

   or     eax,eax
   jne     @f
   prompt  prompt_det_coll_ed  ; macro
   jmp     .f
  @@:
   prompt  prompt_smooth_in_ed
  .f:
   mov     [thread_params+4],eax
   mov     ebx,[points_count_var]
   add     ebx,80
   imul    ebx,12
   malloc  ebx

   mov     [thread_params],eax
   mov     edi,eax
   mov     ecx,[points_count_var]
   lea     ecx,[ecx*3]
   mov     eax,-1
   cld
   rep     stosd


   mov      eax,mark_colided_edges_th
   xor      edx,edx
   mov      ecx,-1
   call     call_thread1


     mov     esi,[thread_params]
     mov     edi,[points_r_ptr]
     cld
     mov     ecx,[points_count_var]
   .update:
     cmp     [esi],dword -1
     je      @f
     movsd
     movsd
     movsd
     loop   .update
     jmp    .en_u
   @@:
     add     esi,12
     add     edi,12
     loop    .update

   .en_u:

     pop    eax
     cmp    eax,1
     je     .skip_cnt  ; smooth ins edges cause

    mov    ecx,[edges_count]
    shr    ecx,3
    inc    ecx
    mov    esi,[edges_intersect_ptr]
    xor    ebx,ebx
   .pop_count:
    push   ecx
    xor    ecx,ecx
   @@:
    mov    eax,[esi]
    shr    eax,cl
    and    eax,1b
    add    ebx,eax
    inc    ecx
    cmp    ecx,8
    jne    @b
    inc    esi
    pop    ecx
    loop   .pop_count
    mov    [edges_coll_count],ebx

   .skip_cnt:
     mfree  dword[thread_params]

    cls   ; macro

ret

;==================================================================
mark_colided_edges_th:
;in: - some globals
;      dword[thread_params]   - ptr to modified vertices list
;      dword[thread_params+4] = 1 -> smooth ins ed, = 2 -> smooth ed
;                             inside vertices algo, otherwise mark
;                             collided edges
;      eax - thread No
;      [edges_intersect_ptr] - colided tri list, each tri as bit,
;      each colided edge marked as 1, otherwise -> 0
;      [inner_vert_ptr]- inside vertices mask list, each as bit, if set - outside

   push    ebp
   mov     ebp,esp
   sub     esp,300
   and     ebp,-16
   sub     ebp,144

   .th_No        equ dword[ebp-4]
   .tri_cnt      equ dword[ebp-8]
   .smooth_ed    equ dword[ebp-12]
   .EdLen        equ dword[ebp-16]
   .edStart      equ [ebp-20]
   .edEnd        equ [ebp-24]
   .vy           equ [ebp-28]
   .vx           equ [ebp-32]

   ; triangles coords (vertices)

   .p2t          equ [ebp-48]
   .p3t          equ [ebp-64]
   .vertEd1      equ [ebp-80]
   .vertEd2      equ [ebp-96]
   .indexEd1     equ [ebp-112]
   .indexEd2     equ [ebp-128]

   .p1t          equ [ebp]
   .tri_norm     equ [ebp+16]
   .value        equ [ebp+32]
   .normEd       equ [ebp+64]
    .t                  equ [ebp+80]
   .inner_vert_ptr      equ dword[ebp+96]
   .intersect_tri       equ dword[ebp+100]

    .points_count_var    equ dword[ebp+104]
    .triangles_count_var equ dword[ebp+108]
    .points_r_ptr        equ dword[ebp+112]
    .triangles_ptr       equ dword[ebp+116]
    .points_rotated_ptr           equ dword[ebp+120]
    .points_normals_rotated_ptr   equ dword[ebp+124]
    .edges_ptr                    equ dword[ebp+128]
    .edges_count                  equ dword[ebp+132]






   cld
   lea   esi,[points_count_var]
   lea   edi,.points_count_var

   mov   ecx,8
   rep   movsd

   mov     .intersect_tri,intersect_tri
   push    [inner_vert_ptr]
   pop     .inner_vert_ptr
   mov     eax,ebx
   mov     edx,0.008889

   movd    xmm0,edx
   shufps  xmm0,xmm0,0
   movaps  .value,xmm0    ; margin value

if 0
      ; calc reversed teslate area

   mov      esi,matrix_scaled            ; check if in tes area
   lea      edi,[.mxx]                   ; only using indexes
   call     reverse_mx_3x3               ; not reverse tes area
   cvtdq2ps xmm3,[xxadd]
   movlhps  xmm3,xmm3
   movaps   xmm0,[tri_area_x1]
   subps    xmm0,xmm3
   movlps   [.ar_rev1],xmm0
   movhps   [.ar_rev1+12],xmm0
   xor      eax,eax
   mov      [.ar_rev1+8],eax    ; zero 'z'
   mov      [.ar_rev2+8],eax
   lea      esi,[.ar_rev1]
   lea      edi,[.ar_rev2]
   mov      ecx,2
   call     rotary
   movlps   xmm0,[.ar_rev2]
   movhps   xmm0,[.ar_rev2+12]
    ;.ar_rev2  - reversed tes area

end if


   mov     .smooth_ed,ebx
   mov     .th_No,eax
   mov     ebx,.edges_count
   mov     ecx,ebx
   shr     ebx,2
   and     ecx,11b
   imul    eax,ebx
   mov     .edStart,eax
   add     eax,ebx
   cmp     .th_No,3
   jnz     @f
   add     eax,ecx
 @@:
   mov     .edEnd,eax

   mov     esi,.edges_ptr
   mov     ebx,.edStart
   shl     ebx,3
   add     esi,ebx
   mov     ecx,.edStart
 .nx_ed:   ; next edge
   push    esi
   push    ecx
   mov     eax,[esi]
   mov     ebx,[esi+4]
   movd    xmm0,[esi]
   movd    xmm1,[esi+4]
   pshufd  xmm0,xmm0,0
   pshufd  xmm1,xmm1,0
   movdqa  .indexEd1,xmm0
   movdqa  .indexEd2,xmm1
   imul    eax,12
   imul    ebx,12
   add     eax,.points_r_ptr
   add     ebx,.points_r_ptr
   movups  xmm1,[ebx]
   movups  xmm2,[eax]
   movaps  xmm7,[zero_hgst]
   andps   xmm2,xmm7 ;.zer_hgst
   andps   xmm1,xmm7 ;.zer_hgst
   movaps  .vertEd1,xmm2
   movaps  .vertEd2,xmm1
   subps   xmm2,xmm1
   movaps  xmm3,xmm2
   mulps   xmm2,xmm2
   haddps  xmm2,xmm2
   haddps  xmm2,xmm2
   sqrtps  xmm2,xmm2
   movss   .EdLen,xmm2
   rcpps   xmm2,xmm2
   mulps   xmm3,xmm2
   andps   xmm3,xmm7 ;[zer_hgst]
   movaps  .normEd,xmm3
   mov     edi,.triangles_ptr
   mov     esi,[triangles_normals_ptr]
   xor     eax,eax
   mov     .tri_cnt,eax
 .nx_tri:  ; next triangle
   push    edi
   push    esi
   movdqu  xmm0,[edi]
   movdqu  xmm1,[edi]
   pcmpeqd xmm0,.indexEd1
   pcmpeqd xmm1,.indexEd2
   por     xmm1,xmm0
   movmskps eax,xmm1
   and     eax,111b
   or      eax,eax
   jnz     .end_l_tri


   ; Check  dot pr of normal vect of tri and
   ; edge (ray), if its near zero - skip - no intersection.

;   movups  xmm1,[esi]
;   mulps   xmm1,.normEd
;   haddps  xmm1,xmm1
;   haddps  xmm1,xmm1
;   andps   xmm1,[abs_mask]
;   comiss  xmm1,[eps]
;   jb     .end_l_tri

   mov     eax,[edi]
   mov     ebx,[edi+4]
   mov     edx,[edi+8]
   imul    eax,12
   imul    ebx,12
   imul    edx,12
   add     eax,.points_r_ptr
   add     ebx,.points_r_ptr
   add     edx,.points_r_ptr

   movups   xmm2,[eax]
   movups   xmm3,[ebx]
   movups   xmm4,[edx]
   movaps   .p1t,xmm2     ; .p1t - tri 1st vertex
   movaps   .p2t,xmm3
   movaps   .p3t,xmm4


;intersect_tri: procs header
; in:
;     xmm0 - ray direction  ; should be normalized
;     xmm1 - ray orgin
;     xmm2 - tri vert1
;     xmm3 - tri vert2
;     xmm4 - tri vert3
;     if  eax = 1 - intersction with edge
;        xmm6 - edge lenght
;     if  eax = 0 - intersect with ray (classic)
; out:
;     eax  = 1 - intersection occured
;     xmm0 - float lo -> hi = t, v, u, ...
 @@:
   movaps    xmm0,.normEd
   movaps    xmm1,.vertEd2
   movaps    xmm2,.p1t
   movaps    xmm3,.p2t
   movaps    xmm4,.p3t
   movss     xmm6,.EdLen
   mov       eax,1
   call      .intersect_tri

 .skip:
   cmp     eax,1
   je     .inter

  .end_l_tri:
   pop     esi
   pop     edi
   add     esi,12
   add     edi,12
   inc     .tri_cnt
   mov     edx,.tri_cnt
   cmp     edx,.triangles_count_var
   jnz     .nx_tri
  .nx_loop_end:
   pop     ecx
   pop     esi
   add     esi,8
   inc     ecx
   cmp     ecx,.edEnd
   jne     .nx_ed
   jmp     .end


 .inter:
 ;  [edi] - tri
 ;  [esi] - edge
   xor    eax,eax
   cmp    dword[thread_params+4],eax  ; no mark
   jne    @f
   mov    eax,ecx  ;.tri_cnt
   mov    ebx,ecx  ;.tri_cnt
   shr    eax,3
   and    ebx,111b
   add    eax,[edges_intersect_ptr]
   lock   bts   [eax],ebx
  @@:
   xor    eax,eax
   mov    ebx,[thread_params+4]
   cmp    ebx,eax
   je     .nx_end   ; check smooth inside edges cause
   cmp    ebx,2
   je     .sm_ins_vert  ; check smooth inside edges - inside vertices algo



   mov    ebx,.tri_cnt
   imul   ebx,12
   add    ebx,[triangles_normals_ptr]
   movups  xmm5,[ebx]
   movaps  .tri_norm,xmm5
   shufps  xmm0,xmm0,0  ; xmm0 - t
   mulps   xmm0,.normEd
   addps   xmm0,.vertEd2
  ; xmm0 -- intersection point coords
   movaps  xmm7,xmm0
   subps   xmm0,.vertEd1
   mulps   xmm0,.tri_norm
   haddps  xmm0,xmm0
   haddps  xmm0,xmm0 ; dot
   movmskps eax,xmm0

   movaps  xmm0,.normEd
   mulps   xmm0,.value ; remains margin value

   cmp     eax,0xf
   je      @f
   addps   xmm7,xmm0
   mov     ebx,.indexEd1
   jmp     .fix
  @@:
   mov     ebx,.indexEd2
   subps   xmm7,xmm0
  .fix:
   imul    ebx,12
   movhlps xmm6,xmm7
   add     ebx,[thread_params]
   movlps  [ebx],xmm7
   movss   [ebx+8],xmm6
   jmp     .nx_end

 .sm_ins_vert:


   movaps    .t,xmm0

   movss     xmm1,[f1]
   subss     xmm1,.vx
   subss     xmm1,.vy
   movss     xmm5,.vx
   movss     xmm6,.vy
   shufps    xmm1,xmm1,0
   shufps    xmm5,xmm5,0
   shufps    xmm6,xmm6,0
   mulps     xmm1,.p1t
   mulps     xmm5,.p2t
   mulps     xmm6,.p3t
   addps     xmm1,xmm5
   addps     xmm1,xmm6
   mov       eax,.indexEd1  ; vertices indexes
   mov       edx,.indexEd2
   mov       esi,eax
   mov       edi,edx
   shr       esi,3
   shr       edi,3
   and       eax,111b
   and       edx,111b
   mov       ebx,.indexEd2
   add       esi,.inner_vert_ptr
   add       edi,.inner_vert_ptr
;  check if at last one vertex is inside
; if yes choose its index to ebx
   bt        [esi],eax
   jc        @f
   mov       ebx,.indexEd1
   jmp       .ddo
 @@:
   bt        [edi],edx
   jc        .nx_end
   mov       ebx,.indexEd2
 .ddo:
   imul      ebx,12
   add       ebx,.points_r_ptr

   movd      ecx,xmm1
   lock      xchg [ebx],ecx
   psrldq    xmm1,4              ; need test !!
   movd      ecx,xmm1
   lock      xchg [ebx+4],ecx
   psrldq    xmm1,4
   movd      ecx,xmm1
   lock      xchg [ebx+8],ecx

;   movlps    [ebx],xmm1
;   movhlps   xmm1,xmm1
;   movss     [ebx+8],xmm1

  .nx_end:
   pop    esi
   pop    edi
   jmp    .nx_loop_end
 .end:

;   mov     ebx,.ed_coll_ptr
;   mov     ecx,.collEdCnt       ; Colided edges count

   add     esp,300
   pop     ebp
ret

;=============================================================



remove_dead_tri:
  or      edi,-1
  movd    xmm7,edi
  pshufd  xmm7,xmm7,0

  mov     esi,[triangles_ptr]
  mov     ecx,[triangles_count_var]
 .chck:
  jecxz   .cop
  mov     eax,[esi]
  cmp     eax,[esi+4]
  je      .tri_fail
  cmp     eax,[esi+8]
  je      .tri_fail
  mov     eax,[esi+4]
  cmp     eax,[esi+8]
  je      .tri_fail
  add     esi,12
  loop    .chck
  jmp     .cop
 .tri_fail:
  movq    [esi],xmm7
  movd    [esi+8],xmm7
  add     esi,12
  loop    .chck
 .cop:
  mov     esi,[triangles_ptr]
  mov     edi,[triangles_ptr]
  mov     ecx,[triangles_count_var]
  xor     edx,edx
  cls

 .cp:
  cmp     [esi],dword -1
  je      @f
  movsd
  movsd
  movsd
  inc     edx
  loop    .cp
  jmp     .en_cp
 @@:
  add     esi,12
  loop    .cp
 .en_cp:
  mov     [triangles_count_var],edx
ret

;============================================================


;====================================================================

do_variable_slices_ptr_buff:
; Procedure match every screen pixel with ptr, wich describes
; its depth history. If dword ptr = byte cnt = 0, not depth
; history, pixel has background color.
; in:  esi - counter buff
;      edi - ptr buff
;      eax - voxels depth history buff
;      ecx - count of all screen pixels
       jecxz  .end
       xor    ebx,ebx
     .again:
       movzx  edx,byte[esi]
       or     edx,edx
       jz     .zero
       mov    [edi],eax
       shl    edx,2
       add    eax,edx
       jmp    .u_cnts
     .zero:

       mov    [edi],ebx
     .u_cnts:
       inc    esi
       add    edi,4
       loop    .again
    .end:
ret
;================================================
count_transparent_voxels:     ; Thanks Agner Fog for optimiztion
                              ; phaddb on sse2   :D
; in:
;    edi - ptr to slices_cnt buffer
;          this buff describes how many
;          slices has every rendered pixel
;    eax - size x of screen
;    ebx - size y of scr
; out:
;    ecx - count of all transparent voxels

     push     ebp

     mul      ebx

     mov      ecx,eax
     and      eax,1111b
     shr      ecx,4
     xor      ebx,ebx
     pxor     xmm3,xmm3

  @@:
     movups   xmm1,[edi]
     pxor     xmm0,xmm0
     psadbw   xmm1,xmm0
     pshufd   xmm0,xmm1,0x0e
     paddd    xmm0,xmm1
     paddd    xmm3,xmm0
     add      edi,16
     loop     @b
     mov      ecx,eax
     jecxz    .en
   @@:
     movzx   eax,byte[edi]
     add     ebx,eax
     loop    @b
    .en:
     movd   ecx,xmm3
     add    ecx,ebx
     pop    ebp
ret

