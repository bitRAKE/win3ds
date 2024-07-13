; Some fog procedures
; thanks to Inigo Quilez for algo
init_fog:
; intialise fog matrices
; in: esi = ptr to fog matrices

    .val_mx1   equ [esi-32]   ; value 1 matrix
    .val_mx2   equ [esi-64]
    .val_mx3   equ [esi-96]
    .val_mx4   equ [esi-112]
    .val_mx5   equ [esi-128]
;    .agreg_mx  equ [ebp-96]  ; agregated matrix

    push   ebp
    mov    ebp,esp
    sub    esp,110
    cld
    mov    edi,esi

    mov    eax,11110000111100001111000011110000b
    mov    ecx,8
    rep    stosd

    xor    eax,eax
    or     ax,-1
    mov    ecx,4
    rep    stosd
    ror    eax,16
    mov    ecx,4
    rep    stosd

    mov    ecx,8
    mov    eax,11001100110011001100110011001100b
    rep    stosd

    mov    eax,11111111000000001111111100000000b
    mov    ecx,8
    rep    stosd




    mov    esp,ebp
    pop    ebp
ret
;=============================================================
agregate_fog:
; agreg. and transform to fog_tex
; in: esi = ptr to fog matrices
;     edi = ptr to agregated fog  mx
;     edx = ptr to fog texture
      .val_mx1       equ [esi-32]   ; value 1 matrix
      .val_mx2       equ [esi-64]
      .val_mx3       equ [esi-96]
      .val_mx4       equ [esi-112]
      .val_mx5       equ [esi-128]
      .agreg_mx_ptr  equ [ebp-4]   ; agregated matrix
      .val_mxs_ptr   equ [ebp-8]   ; values matrices

    ; agregated mx = 8 dwords values
    ; fog texture  = 8 X 32 dwords values, width is 32, height is 8

    push   ebp
    mov    ebp,esp
    sub    esp,20

    mov    .val_mxs_ptr,esi
    mov    .agreg_mx_ptr,edi
    xor    eax,eax
    ; zero agregated mx
    cld
    mov    ecx,8   ; 8 x 32 bit values
    rep    stosd


    mov    ecx,5

  .agreg:
    push   ecx
    mov    edi,.agreg_mx_ptr      ; agregate
    mov    ecx,8
   @@:
    lodsd
    or     [edi],eax
    add    edi,4
    loop   @b
    pop    ecx
    loop   .agreg

    mov    edi,edx
    mov    esi,.agreg_mx_ptr
    mov    ecx,32
  .tran:
    push   ecx
    lodsd
    mov    ecx,32
  @@:
  ;  int3
    or     ebx,-1
    shr    eax,1
    adc    ebx,0
    xchg   eax,ebx
    stosd
    xchg   eax,ebx
    loop   @b
    pop    ecx
    loop   .tran

    mov    esp,ebp
    pop    ebp
ret
;======================================================================
animate_fog:
; in esi = ptr to fog matrices
    push   ebp
    mov    ebp,esp
    ; mx 1,2,3 rotate bits horizontally
    ; mx 4,5 rotate bit vertically
    mov    edi,esi
    cld
    mov    ecx,16
  @@:
    lodsd
    ror    eax,1
    stosd
    loop   @b

    lodsd  ; add        esi 4
    xchg   eax,ebx
    mov    ecx,7
   @@:
    lodsd
    mov    [edi],eax
    add    edi,4
    loop   @b
    ; copy adress 4 bytes back
    xchg   eax,ebx
    stosd

    lodsd
    xchg   eax,ebx
    mov    ecx,7
   @@:
    lodsd
    mov   [edi],eax
    add   edi,4
    loop  @b
  ;  rep    movsd
    xchg   eax,ebx
    stosd


    mov    esp,ebp
    pop    ebp
ret
;=====================================================
draw_fog:
;  in: esi ptr to fog texture

     mov        edi,[screen_ptr]
     movzx      edx,[xres_var]

     sub        edx,32
     shl        edx,2
   ;  int3
     cld
     mov        ecx,8
  .nxX:
     push       ecx
     mov        ecx,32
   @@:
     lodsd
     or         eax,[edi]
     stosd
     loop       @b
     add        edi,edx
     pop        ecx
     loop       .nxX
ret



