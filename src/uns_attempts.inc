;my unsuccesful attemptes
;===================================================================
tes_tiv_ie_wit:
; teslate triangles with at last inner vertex and with edge that intersect
; in  esi - ptr to inside vertices mask list
;     ebx - ptr to intersecting edges mask list
;     ecx - colided edges number
;     edx - inner vertices number

   push  ebp
   mov   ebp,esp

   .in_vr     equ dword[ebp-4]  ; ptr to inside vertices list
                                ; if correspond bit is zeroed ->
                                ; -> vertex is inside object

   .clidd_ed  equ dword[ebp-8]  ; ptr to colidded edges list
                                ; each bit in list -> edge
                                ; if bit is set->  edge intersect
   .clid_ed_numb   equ dword[ebp-12]
   .new_points_ptr equ dword[ebp-16]
   .new_tris_ptr   equ dword[ebp-20]
   .new_vert       equ dword[ebp-24] ; number of new
   .new_tris       equ dword[ebp-28]
   .in_vr_numb     equ dword[ebp-32]
   emms
   cmp     ecx,edx
   jb      @f
   mov     ecx,edx  ; chose mi

   push    esi
   push    ebx
   push    ecx
   sub     esp,20


   mov    .new_vert,0
   mov    .new_tris,0


   imul    ecx,[i36]    ; max six new vertices per edge that intersect
   lea     ecx,[2*ecx+20]
   push    ecx
   invoke  VirtualAlloc,NULL,ecx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov     .new_points_ptr,eax

;   mov     ecx,.clid_ed_numb
;   imul    ecx,[i12]    ; max six new tris per collided (intersects) edge
;   add     ecx,20
   pop     ecx
   invoke  VirtualAlloc,NULL,ecx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov     .new_tris_ptr,eax




   xor    ecx,ecx
 .main_loop:
   push   ecx
   mov    esi,ecx
   mov    ebx,ecx
   shr    esi,3
   and    ebx,111b
   add    esi,.in_vr
   bt     [esi],ebx
   jnc    @f
 .end_m_loop:
   pop    ecx
   inc    ecx
   cmp    ecx,[points_count_var]
   jne    .main_loop
   jmp    .end


 @@:
   movd      xmm0,ecx
   pshufd    xmm0,xmm0,0
   mov       esi,[edges_ptr]

   xor       edx,edx
  .chck_ed:
;   int3
   push      edx
   push      esi
   movdqa    xmm1,[esi]
   movdqa    xmm2,[esi]
   pcmpeqd   xmm1,xmm0
   movmskps  eax,xmm1
   mov       ebx,eax
   shr       ebx,2
   and       eax,11b
   or        eax,eax
   jnz       .found_ed1
   or        ebx,ebx
   jnz       .found_ed2
 .end_chck_ed:
   pop       esi
   pop       edx
   add       esi,16
   add       edx,2
   cmp       edx,[edges_count]
   jna       .chck_ed
   jmp       .end_m_loop

 .found_ed2:
   inc       edx
   movhlps   xmm3,xmm2
   jmp       .fx
 .found_ed1:
   movq      xmm3,xmm2
  .fx:
   pshufd    xmm3,xmm3,00010100b   ; xmm3 - edge
   mov       ebx,edx
   mov       edi,edx
   and       ebx,111b
   shr       edi,3
   add       edi,.clidd_ed
   bt        [edi],ebx
   jnc       .end_chck_ed

   ; edge collided found - search for tri contains that ed
   xor       edx,edx
   mov       esi,[triangles_ptr]
  .chck_tri:
 ;  int3
   push      edx
   push      esi
   movdqu    xmm4,[esi]
   movdqu    xmm5,[esi]
   movdqu    xmm6,[esi]
   movlhps   xmm4,xmm4
   pshufd    xmm5,xmm5,10011001b
   pshufd    xmm6,xmm6,10001000b
   pcmpeqd   xmm4,xmm3
   pcmpeqd   xmm5,xmm3
   pcmpeqd   xmm6,xmm3
   pmovmskb  eax,xmm4
   cmp       al,0xff
   jz        .tes
   cmp       ah,0xff
   jz        .tes
   pmovmskb  eax,xmm5
   cmp       al,0xff
   jz        .tes
   cmp       ah,0xff
   jz        .tes
   pmovmskb  eax,xmm6
   cmp       al,0xff
   jz        .tes
   cmp       ah,0xff
   jz       .tes
 .end_chck_tri:
   pop       esi
   pop       edx
   add       esi,12
   inc       edx
   cmp       edx,[triangles_count_var]
   jnz       .chck_tri
   jmp       .end_chck_ed

  .tes:   ; esi - ptr to triangle
;   int3
   mov       eax,[esi]    ; teslate this tri
   mov       ebx,[esi+4]
   mov       edx,[esi+8]
   imul      eax,[i12]
   imul      ebx,[i12]
   imul      edx,[i12]
   add       eax,[points_r_ptr]
   add       ebx,[points_r_ptr]
   add       edx,[points_r_ptr]
   movups    xmm5,[eax]
   movups    xmm6,[ebx]
   movups    xmm7,[edx]
   movaps    xmm4,xmm5
   addps     xmm5,xmm6
   addps     xmm6,xmm7
   addps     xmm4,xmm7
   mulps     xmm5,[f05x3]
   mulps     xmm6,[f05x3]
   mulps     xmm4,[f05x3]
   mov       edi,.new_vert
   imul      edi,[i12]
   add       edi,.new_points_ptr
   movups    [edi],xmm5        ; save new vertices to list
   movups    [edi+12],xmm6
   movups    [edi+24],xmm4
   ; determine new tris

   movd      mm1,[esi]
   movd      mm2,[esi+4]
   movd      mm3,[esi+8]
   mov       eax,.new_vert
   add       eax,[points_count_var]
   movd      mm4,eax
   movd      mm5,eax
   movd      mm6,eax
   paddd     mm5,[i1]
   paddd     mm6,[i2] ; mm1 - mm6 mmx registers - indexes of vertices
   add       .new_vert,3

   mov       edi,.new_tris ; new tri number
   imul      edi,[i12]
   add       edi,.new_tris_ptr
   ; dword[esi] - no change of first vertex index
   movd     [esi+4],mm4
   movd     [esi+8],mm6

; check below carefully once again !!!

 ;  int3                            ;           1
   movd     [edi],mm5          ;          / \
   movd     [edi+4],mm4        ;         /   \
   movd     [edi+8],mm2        ;        /     \
                               ;       4-------6
                               ;      / \    /  \
                               ;     /   \  /    \
   movd     [edi+12],mm4       ;    2------5-----3
   movd     [edi+16],mm5
   movd     [edi+20],mm6

   movd     [edi+24],mm5
   movd     [edi+28],mm6
   movd     [edi+32],mm3
   add      .new_tris,3
   jmp      .end_chck_tri
 ;  jmp      .end_chck_ed


  .end:
   mov      ecx,[points_count_var]
   add      ecx,.new_vert
   imul     ecx,[i12]
   invoke  VirtualAlloc,NULL,ecx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   push    eax
   mov     edi,eax


   mov     esi,[points_r_ptr]
   mov     ecx,[points_count_var]
  @@:
   movups  xmm0,[esi]
   movups  [edi],xmm0
   add     esi,12
   add     edi,12
   loop    @b
;   lea     ecx,[ecx*3]
;   cld
;   rep     movsd
   mov     esi,.new_points_ptr
   mov     ecx,.new_vert
 @@:
   movups  xmm0,[esi]
   movups  [edi],xmm0
   add     esi,12
   add     edi,12
   loop    @b

;   lea     ecx,[ecx*3]
;   rep     movsd
   invoke  VirtualFree,[points_r_ptr] ,0,MEM_RELEASE



   pop     [points_r_ptr]
   mov     ecx,.new_vert
   add     [points_count_var],ecx


   mov      ecx,[triangles_count_var]
   add      ecx,.new_tris
   imul     ecx,[i12]
   invoke  VirtualAlloc,NULL,ecx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   push    eax
   mov     edi,eax

   mov     esi,[triangles_ptr]
   mov     ecx,[triangles_count_var]
;   lea     ecx,[ecx*3]
;   cld
;   rep     movsd
  @@:
   movups  xmm0,[esi]
   movups  [edi],xmm0
   add     esi,12
   add     edi,12
   loop    @b

   mov     esi,.new_tris_ptr
   mov     ecx,.new_tris
;   lea     ecx,[ecx*3]
;   rep     movsd

  @@:
   movups  xmm0,[esi]
   movups  [edi],xmm0
   add     esi,12
   add     edi,12
   loop    @b


   invoke  VirtualFree,[triangles_ptr] ,0,MEM_RELEASE

   pop     [triangles_ptr]
   mov     ecx,.new_tris
   add     [triangles_count_var],ecx


   mov     esp,ebp
   pop     ebp
ret

if 0
teslate_colided_tri:
    push  ebp
    mov   ebp,esp
    sub   esp,20

    .new_vert  equ [ebp-4]
    .new_tri   equ [ebp-8]
    .tri_cnt   equ dword[ebp-12]   ; t counter
    .vert_cnt  equ dword[ebp-16]   ; v counter

    mov     ebx,[edges_coll_count]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_vert,eax  ; mem area for and new vert

    mov     ebx,[edges_coll_count]
    add     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_tri,eax  ; mem area for and new triangs
    mov     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     .new_tri,ebx
    push    eax
    mov     ebx,[triangles_count_var]
    mov     esi,[triangles_ptr]
    mov     edi,eax
    mov     ecx,[triangles_count_var]
    lea     ecx,[ecx*3]
    cld
    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
    pop    [triangles_ptr]





    mov    .tri_cnt,0
    mov    .vert_cnt,0




    xor     ecx,ecx
   .loopmain:
    push    ecx
    mov     esi,ecx
    mov     eax,ecx
    shr     esi,3
    and     eax,111b
    add     esi,[edges_intersect_ptr]
    bt      dword[esi],eax
    jnc     .skip
    mov     esi,ecx
    shl     esi,3
    add     esi,[edges_ptr]
    mov     eax,[esi]
    mov     ebx,[esi+4]
    imul    eax,[i12]
    imul    ebx,[i12]
    add     eax,[points_r_ptr]
    add     ebx,[points_r_ptr]
    movd    xmm2,[esi]
    movd    xmm3,[esi+4]
    movups  xmm7,[eax]
    movups  xmm1,[ebx]
    addps   xmm0,xmm1
    mulps   xmm0,[f05x3]
    pshufd  xmm2,xmm2,0
    pshufd  xmm3,xmm3,0

    mov     edi,[triangles_ptr]
    mov     esi,[triangles_normals_ptr]
    xor     ecx,ecx
  .next:
  ;  int3
    movdqu  xmm4,[edi]
    movdqu  xmm5,[edi]
    pcmpeqd xmm4,xmm2
    pcmpeqd xmm5,xmm3
    por     xmm4,xmm5
    movmskps eax,xmm4
    and     eax,0111b
    popcnt  ebx,eax
    cmp     ebx,2
    je      .found
    add     edi,12
    add     esi,12
    inc     ecx
    mov     ebx,[triangles_count_var]
    add     ebx,.tri_cnt
    cmp     ecx,ebx
    jnz     .next
    int3    ;sth_wrong
   .found:
    cmp     eax,011b
    jne     @f
;    movd    xmm6,[edi]
;    movd    xmm7,[edi+4]
    mov     ebx,[edi+8]
    jmp     .l
   @@:
    cmp    eax,101b
    jne    @f
 ;   movd    xmm6,[edi]
 ;   movd    xmm7,[edi+8]
    mov     ebx,[edi+4]
    jmp    .l
   @@:
 ;   movd    xmm6,[edi+4]
 ;   movd    xmm7,[edi+8]
    mov     ebx,[edi]
   .l:
     mov    edx,.vert_cnt
    imul   edx,[i12]
    add    edx,.new_vert
    movups [edx],xmm0   ; new calculated vertex
    mov    edx,.vert_cnt
    add    edx,[points_count_var]
    inc    .vert_cnt

;    movups xmm0,[esi]
    mov    eax,.tri_cnt   ; 1st to new list
    imul   eax,[i12]
    add    eax,.new_tri
    mov    [eax],edx
    mov    [eax+4],ebx
    movd   [eax+8],xmm2

    mov    [edi],edx      ; 2cond to old list
    mov    [edi+4],ebx
    movd   [edi+8],xmm3
    inc    .tri_cnt
  .skip:
    pop    ecx
    inc    ecx
    cmp    ecx,[edges_count]
    jne    .loopmain

    ;join vert and tri lists
;    mov    ebx,[triangles_count_var]
;    add    ebx,.tri_cnt
;    imul   ebx,[i12]
;    add    ebx,2000
;    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
;    push   eax
;    mov    esi,[triangles_ptr]
;    mov    edi,eax
;    mov    ecx,[triangles_count_var]
;    lea    ecx,[ecx*3]
;    cld
;    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
;    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
;    pop    [triangles_ptr]

    mov    ebx,[points_count_var]
    add    ebx,.vert_cnt
    imul   ebx,[i12]
    add    ebx,2000
    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    push   eax
    mov    esi,[points_r_ptr]
    mov    edi,eax
    mov    ecx,[points_count_var]
    lea    ecx,[ecx*3]
    rep    movsd
    mov    ecx,.vert_cnt
    lea    ecx,[ecx*3]
    mov    esi,.new_vert
    rep    movsd
    invoke VirtualFree ,[points_r_ptr],0 , MEM_RELEASE
    invoke VirtualFree ,dword .new_vert,0 , MEM_RELEASE
    pop    [points_r_ptr]

    mov    eax,.vert_cnt
    mov    ebx,.tri_cnt
    add    [points_count_var],eax
    add    [triangles_count_var],ebx

    mov   esp,ebp
    pop   ebp
ret
end if
if 0
;===================================================================
divide_colided_edges:
; Proc divide by 2 all edges that intersect other triangles..
; Before call mark collided edges proc.

    push  ebp
    mov   ebp,esp
    sub   esp,120
    and   ebp,-16


    .new_vert  equ [ebp-4]
    .new_tri   equ [ebp-8]
    .tri_cnt   equ dword[ebp-12]   ; t counter
    .vert_cnt  equ dword[ebp-16]   ; v counter
    .vec1      equ [ebp-32]
    .vec2      equ [ebp-48]
    .norm      equ [ebp-64]
    .vert1     equ [ebp-80]
    .vert2     equ [ebp-96]
    .msk1      equ dword[ebp-100]       ; mask if norm equal
    mov     ebx,[edges_coll_count]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_vert,eax  ; mem area for and new vert

    mov     ebx,[edges_coll_count]
    add     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_tri,eax  ; mem area for and new triangs
    mov     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     .new_tri,ebx
    push    eax
    mov     ebx,[triangles_count_var]
    mov     esi,[triangles_ptr]
    mov     edi,eax
    mov     ecx,[triangles_count_var]
    lea     ecx,[ecx*3]
    cld
    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
    pop    [triangles_ptr]





    mov    .tri_cnt,0
    mov    .vert_cnt,0




    xor     ecx,ecx
   .loopmain:
    push    ecx
    mov     esi,ecx
    mov     eax,ecx
    shr     esi,3
    and     eax,111b
    add     esi,[edges_intersect_ptr]
    bt      dword[esi],eax
    jnc     .skip
    mov     esi,ecx
    shl     esi,3
    add     esi,[edges_ptr]
    mov     eax,[esi]
    mov     ebx,[esi+4]
    imul    eax,[i12]
    imul    ebx,[i12]
    add     eax,[points_r_ptr]
    add     ebx,[points_r_ptr]
    movd    xmm5,[esi]
    movd    xmm6,[esi+4]
    movups  xmm7,[eax]
    movups  xmm1,[ebx]
    movaps  .vert1,xmm7  ; ed vertex 1
    movaps  .vert2,xmm1  ; edge vert 2
    addps   xmm7,xmm1
    mulps   xmm7,[f05x3]
    pshufd  xmm5,xmm5,0
    pshufd  xmm6,xmm6,0

    mov     edi,[triangles_ptr]
    mov     esi,[triangles_normals_ptr]
    xor     ecx,ecx
  .next:
    movdqu  xmm0,[edi]
    movdqu  xmm1,[edi]
    pcmpeqd xmm0,xmm5
    pcmpeqd xmm1,xmm6
    por     xmm0,xmm1
    movmskps eax,xmm0
    and     eax,0111b
    popcnt  ebx,eax
    cmp     ebx,2
    je      .found
    add     edi,12
    add     esi,12
    inc     ecx
    mov     ebx,[triangles_count_var]
 ;   sub     ebx,20
    add     ebx,.tri_cnt
    cmp     ecx,ebx
    jl      .next
    int3    ;sth_wrong
   .found:
    cmp     eax,011b
    jne     @f
    mov     ebx,[edi+8]
    jmp     .l
   @@:
    cmp    eax,101b
    jne    @f
    mov     ebx,[edi+4]
    jmp    .l
   @@:
    mov     ebx,[edi]
   .l:

    mov    edx,.vert_cnt
    imul   edx,[i12]
    add    edx,.new_vert
    movups [edx],xmm7   ; new calculated vertex
    mov    edx,.vert_cnt
    add    edx,[points_count_var]
    inc    .vert_cnt




    mov    eax,ebx
    movd   xmm0,eax             ; check if normal vector of old triangle
    movd   xmm1,[points_count_var]  ; equal to new triangles
    pminud  xmm0,xmm1
    movd   eax,xmm0
    imul   eax,[i12]
    add    eax,[points_r_ptr]
    movups xmm0,[eax]
    movaps xmm1,.vert1
    subps  xmm0,xmm7
    subps  xmm1,xmm7
    movaps .vec1,xmm0
    movaps .vec2,xmm1
    push   edi
    push   ebx
    push   esi
    lea    esi,.vec1
    lea    edi,.vec2
    lea    ebx,.norm
    call   cross_aligned
    lea    edi,.norm
    call   normalize_vector
    pop     esi
    pop     ebx
    pop     edi
    movups  xmm0,[esi]    ; norm orginal tri
    movups  xmm1,[esi]
    subps   xmm0,[epsilon1]
    addps   xmm1,[epsilon1]
    movaps  xmm3,.norm
    movaps  xmm4,.norm
    cmpltps xmm3,xmm0 ;.norm
    cmpltps xmm4,xmm1 ;.norm
    xorps   xmm3,xmm4
    movmskps eax,xmm3
    and    eax,111b
    mov    .msk1,eax



    mov    eax,ebx
    movd   xmm0,eax
    movd   xmm1,[points_count_var]
    pminud  xmm0,xmm1
    movd   eax,xmm0
    imul   eax,[i12]
    add    eax,[points_r_ptr]
    movups xmm0,[eax]
    movaps xmm1,.vert2
    subps  xmm0,xmm7
    subps  xmm1,xmm7
    movaps .vec1,xmm0
    movaps .vec2,xmm1
    push   edi
    push   ebx
    push   esi
    lea    esi,.vec1
    lea    edi,.vec2
    lea    ebx,.norm
    call   cross_aligned
    lea    edi,.norm
    call   normalize_vector

  ; calc orginal norm !!!!
    pop     esi
    pop     ebx
    pop     edi

    movups  xmm0,[esi]    ; norm orginal tri
    movups  xmm1,[esi]
    subps   xmm0,[epsilon1]
    addps   xmm1,[epsilon1]
    movaps  xmm3,.norm
    movaps  xmm4,.norm
    cmpltps xmm3,xmm0 ;.norm
    cmpltps xmm4,xmm1 ;.norm
    xorps   xmm3,xmm4
    movmskps eax,xmm3
    and    eax,111b


    mov    esi,.tri_cnt
    imul   esi,[i12]
    add    esi,.new_tri
    mov    [esi],edx     ; esi -  new list
    mov    [edi],edx     ; edi -  old list
    cmp    eax,0  ;111b
    je     @f
    movd   [edi+8],xmm6
    mov    [edi+4],ebx
    jmp    .f
   @@:
    mov    [edi+8],ebx
    movd   [edi+4],xmm6
   .f:


    cmp    .msk1,111b
    je     @f
    movd   [esi+4],xmm5
    mov    [esi+8],ebx
    jmp    .ff
   @@:
    mov    [esi+4],ebx
    movd   [esi+8],xmm5
   .ff:


    inc    .tri_cnt
  .skip:
    pop    ecx
    inc    ecx
    cmp    ecx,[edges_count]
    jne    .loopmain

    ;join vert and tri lists
;    mov    ebx,[triangles_count_var]
;    add    ebx,.tri_cnt
;    imul   ebx,[i12]
;    add    ebx,2000
;    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
;    push   eax
;    mov    esi,[triangles_ptr]
;    mov    edi,eax
;    mov    ecx,[triangles_count_var]
;    lea    ecx,[ecx*3]
;    cld
;    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
;    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
;    pop    [triangles_ptr]

    mov    ebx,[points_count_var]
    add    ebx,.vert_cnt
    imul   ebx,[i12]
    add    ebx,2000
    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    push   eax
    mov    esi,[points_r_ptr]
    mov    edi,eax
    mov    ecx,[points_count_var]
    lea    ecx,[ecx*3]
    rep    movsd
    mov    ecx,.vert_cnt
    lea    ecx,[ecx*3]
    mov    esi,.new_vert
    rep    movsd
    invoke VirtualFree ,[points_r_ptr],0 , MEM_RELEASE
    invoke VirtualFree ,dword .new_vert,0 , MEM_RELEASE
    pop    [points_r_ptr]

    mov    eax,.vert_cnt
    mov    ebx,.tri_cnt
    add    [points_count_var],eax
    add    [triangles_count_var],ebx

    add   esp,120
    pop   ebp
ret
end if
;================================================================
if 0
crop_front:
; crop front faces
    push   ebp
    mov    ebp,esp

    .new_tri   equ  dword[ebp-4]
    .cnt       equ  dword[ebp-8]

    mov    ebx,[triangles_count_var]
    imul   ebx,[i12]
    add    ebx,300
    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    push   eax  ; mem area for and new vert
    push   dword 0


    mov    eax,6000.1
    mov    edi,[Zbuffer_ptr]
    movzx  ecx,[xres_var]
    movzx  ebx,[yres_var]
    imul   ecx,ebx
    call   fill_aligned

    mov    esi,[triangles_ptr]
    mov    ecx,[triangles_count_var]
   @@:
    push   esi
    push   ecx
    mov    eax,[esi]
    mov    ebx,[esi+4]
    mov    ecx,[esi+8]
    imul   eax,[i12]
    imul   ebx,[i12]
    imul   ecx,[i12]
    add    eax,[points_rotated_ptr]
    add    ebx,[points_rotated_ptr]
    add    ecx,[points_rotated_ptr]
    movlps xmm7,[eax]
    movlps xmm6,[ebx]
    movlps xmm5,[ecx]
    movss  xmm0,[eax+8]
    movhps xmm0,[ebx+8]
    shufps xmm0,xmm0,01011001b
    movhps xmm0,[ecx+8]
    andps  xmm0,[zero_hgst_dd]
    cvtps2dq xmm7,xmm7
    cvtps2dq xmm6,xmm6
    cvtps2dq xmm5,xmm5
    packssdw xmm7,xmm7
    packssdw xmm6,xmm6
    packssdw xmm5,xmm5
    movd   eax,xmm7
    movd   ebx,xmm6
    movd   ecx,xmm5
    mov    edx,[xres_vard]
    ror    edx,16
    mov    esi,[Zbuffer_ptr]
    call   stencil_tri
    pop    ecx
    pop    esi
    add    esi,12
    dec    ecx
    jnz    @b

    mov    edi,.new_tri
    mov    esi,[triangles_ptr]
    mov    ecx,[triangles_count_var]
   .next:
    push   ecx
    mov    eax,[esi]
    mov    ebx,[esi+4]
    mov    ecx,[esi+8]
    imul   eax,[i12]
    imul   ebx,[i12]
    imul   ecx,[i12]
    add    eax,[points_rotated_ptr]
    add    ebx,[points_rotated_ptr]
    add    ecx,[points_rotated_ptr]
    movss  xmm7,[eax+8]
    movss  xmm6,[ebx+8]
    movss  xmm5,[ecx+8]
    movlps xmm0,[eax]
    movlps xmm1,[ebx]
    movlps xmm2,[ecx]
    cvtps2dq xmm0,xmm0
    cvtps2dq xmm1,xmm1
    cvtps2dq xmm2,xmm2
    movzx   ebx,[xres_var]
    movd    edx,xmm0
    psrldq  xmm0,4
    movd    eax,xmm0
    imul    eax,ebx
    add     eax,edx
    shl     eax,2
    add     eax,[Zbuffer_ptr]
    movss   xmm3,[eax]
    movss   xmm4,[eax]
    addss   xmm3,[epsilon2]
    subss   xmm4,[epsilon2]
    cmpltps xmm3,xmm7
    cmpltps xmm4,xmm7
    pxor    xmm3,xmm4
    movmskps eax,xmm3
    and     eax,1b
    cmp     eax,1
    jne     @f

    movd    edx,xmm1
    psrldq  xmm1,4
    movd    eax,xmm1
    imul    eax,ebx
    add     eax,edx
    shl     eax,2
    add     eax,[Zbuffer_ptr]
    movss   xmm3,[eax]
    movss   xmm4,[eax]
    addss   xmm3,[epsilon2]
    subss   xmm4,[epsilon2]
    cmpltps xmm3,xmm6
    cmpltps xmm4,xmm6
    pxor    xmm3,xmm4
    movmskps eax,xmm3
    and     eax,1b
    cmp     eax,1
    jne     @f

    movd    edx,xmm2
    psrldq  xmm2,4
    movd    eax,xmm2
    imul    eax,ebx
    add     eax,edx
    shl     eax,2
    add     eax,[Zbuffer_ptr]
    movss   xmm3,[eax]
    movss   xmm4,[eax]
    addss   xmm3,[epsilon2]
    subss   xmm4,[epsilon2]
    cmpltps xmm3,xmm5
    cmpltps xmm4,xmm5
    pxor    xmm3,xmm4
    movmskps eax,xmm3
    and     eax,1b
    cmp     eax,1
    jne     @f
    jmp     .skip

  @@:
    movups  xmm0,[esi]
    movups  [edi],xmm0
    add     edi,12
    inc     .cnt
  .skip:
    add     esi,12
    pop     ecx
    dec     ecx
    jnz     .next

    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE

    push   .new_tri
    push   .cnt
    pop    [triangles_count_var]
    pop    [triangles_ptr]

    mov    esp,ebp
    pop    ebp
ret
end if

if 0        ; begin comment
intersect_tri: ; Moeller-Trumbore method
; It is good method, but requires bug investigetion...
; in:
;     xmm0 - ray direction  ; should be normalized
;     xmm1 - ray orgin
;     xmm2 - tri vert1
;     xmm3 - tri vert2
;     xmm4 - tri vert3
;     xmm5 - normal vect    ; should be normalized
;     if  eax = 1 - intersction with edge
;        xmm6 - edge lenght
;     if  eax = 0 - intersect with ray (classic)
; out:
;     eax  = 1 - intersection occured
;     xmm0 - float lo -> hi = t, v, u, ...
      push    ebp
      mov     ebp,esp
      and     ebp,-16
      sub     esp,250
       .dir    equ [ebp-16]
       .origin equ [ebp-32]
       .ta     equ [ebp-48]
       .tb     equ [ebp-64]
       .tc     equ [ebp-80]
       .n      equ [ebp-96]
       .ed_l   equ [ebp-112]
       .dao    equ [ebp-128]
       .ao     equ [ebp-128-16]
       .det    equ [ebp-160]
       .u      equ [ebp-168]
       .v      equ [ebp-172]
       .t      equ [ebp-176]
       .invdet equ [ebp-192]
       .e1     equ [ebp-192-16]
       .e2     equ [ebp-192-32]
       .ift    equ [ebp-192-36]

      movaps   .dir,xmm0
    ;  int3
      movaps   .origin,xmm1
      movaps   .ta,xmm2
      movaps   .tb,xmm3
      movaps   .tc,xmm4
      movaps   .n,xmm5
      mov      .ift,eax
      movaps   .ed_l,xmm6
      subps    xmm3,xmm2
      subps    xmm4,xmm2
      subps    xmm1,xmm2
      movaps   .e1,xmm3
      movaps   .e2,xmm4
      movaps   .ao,xmm1
   ;   int3

      movaps   xmm0,.dir
      mulps    xmm0,.n
      andps    xmm0,[zero_hgst_dd]
      haddps   xmm0,xmm0
      haddps   xmm0,xmm0
      xorps    xmm0,[sign_mask]
  ;    movss    .det,xmm0
      andps    xmm0,[abs_mask]
      movss    .det,xmm0
      comiss   xmm0,[eps]
      jb       @f

      rcpss    xmm0,.det
      movss    .invdet,xmm0
      lea      esi,.dir
      lea      edi,.ao
      lea      ebx,.dao
      call     cross_aligned
      lea      edi,.ao
      call     normalize_vector
      movaps   xmm1,.ao
      mulps    xmm1,.n
      haddps   xmm1,xmm1
      haddps   xmm1,xmm1
      mulss    xmm1,.invdet
      movss    .t,xmm1
      xorps    xmm1,[sign_mask]
 ;     comiss   xmm1,[the_zero]  ;.ed_l
 ;     jb       @f

      movss    xmm0,xmm1
      cmpnless xmm0,[the_zero]
      cmpnless xmm1,.ed_l
      xorps    xmm0,xmm1
      movd     eax,xmm0
      or       eax,eax
      jz       @f

      lea      edi,.dao
      call     normalize_vector
      lea      edi,.e1
      call     normalize_vector
      lea      edi,.e2
      call     normalize_vector
      movaps   xmm1,.e2
      movaps   xmm0,.e1
      mulps    xmm1,.dao
      mulps    xmm0,.dao
      andps    xmm1,[zero_hgst_dd]
      andps    xmm0,[zero_hgst_dd]
      haddps   xmm1,xmm1
      haddps   xmm0,xmm0
      haddps   xmm1,xmm1
      haddps   xmm0,xmm0
      mulss    xmm1,.invdet
      mulss    xmm0,.invdet
         xorps    xmm1,[sign_mask]
      movss    .u,xmm1
      comiss   xmm1,[the_zero]
      jb       @f

      ;    xorps    xmm0,[sign_mask]
      comiss   xmm0,[the_zero]
      jb       @f
      movss    .v,xmm0
      addss    xmm0,xmm1
      comiss   xmm0,[f1]
      ja      @f
      mov      eax,1
      movaps   xmm0,.t
      jmp      .end
   @@:
      xor      eax,eax
    .end:
      add      esp,250
      pop      ebp
ret
end if

if 0
smooth_inside_edges:
   push  ebp
   mov   ebp,esp
   sub   esp,160
   and   ebp,-16
   .vert_unv_ptr   equ [ebp-4]
   .ed_counter     equ dword[ebp-8]
   .side0          equ dword[ebp-12]
   .side1          equ dword[ebp-16]
   .side2          equ dword[ebp-20]
   .matrix         equ [ebp-56]
   .sinx           equ dword[ebp-60]
   .cosx           equ dword[ebp-64]
   .siny           equ dword[ebp-68]
   .cosy           equ dword[ebp-72]
   .sinz           equ dword[ebp-76]
   .cosz           equ dword[ebp-80]
   .ed1_vert       equ [ebp-96]
   .ed2_vert       equ [ebp-112]
   .ed1_vert_rot   equ [ebp-128]
   .fact           equ ebp-128
   .fAddx4         equ ebp-128-16

  mov      .ed_counter,0
 .nx_edge:
   mov     eax,.ed_counter
   mov     ebx,.ed_counter
   and     eax,111b
   shr     ebx,3
   add     ebx,[edges_intersect_ptr]
   bt      [ebx],eax
   jnc     .no_coll_ed      ; no colided edge detected
   mov     esi,.ed_counter
   shl     esi,3
   add     esi,[edges_ptr]
   mov     eax,[esi]
   mov     ebx,[esi+4]
   imul    eax,[i12]
   imul    ebx,[i12]
   add     eax,[points_r_ptr]
   add     ebx,[points_r_ptr]
   movups  xmm0,[eax]
   movups  xmm1,[ebx]
   movaps  .ed1_vert,xmm0
   movaps  .ed2_vert,xmm1
   subps   xmm0,xmm1
   movaps  xmm2,xmm0
   mulps   xmm0,xmm0
   andps   xmm0,[zero_hgst_dd]
   haddps  xmm0,xmm0
   haddps  xmm0,xmm0
   rsqrtps xmm0,xmm0
   mulps   xmm2,xmm0
   movaps  .ed_norm,xmm2
   mov     ecx,1
  .repeat:
   push     ecx
   movaps   xmm0,.ed1_vert
   cvtsi2ss xmm1,ecx
   shufps   xmm1,xmm1,0
   mulps    xmm1,.ed_factor
   addps    xmm1,.ed1_vert
;find_intersection:
; in:
;   xmm0 - ray  orgin
;   xmm4 - ray  end
;   xmm1 - triangle first vertex_
;   xmm2 - tri second vert
;   xmm3 - tri 3th vert
; out:
;   eax = 1 intersection occured
;   eax = 0 no intersection
    movaps    xmm0,.ed1_vert
    movaps    xmm4,xmm1
    movaps    xmm1,

   jmp     .do_rot


mark_inside_vert:
; mark inner vertices, need perform "mark_colided_edges" proc at first

   push  ebp
   mov   ebp,esp
   sub   esp,160
   and   ebp,-16
   .vert_unv_ptr   equ [ebp-4]
   .ed_counter     equ dword[ebp-8]
   .side0          equ dword[ebp-12]
   .side1          equ dword[ebp-16]
   .side2          equ dword[ebp-20]
   .matrix         equ [ebp-56]
   .sinx           equ dword[ebp-60]
   .cosx           equ dword[ebp-64]
   .siny           equ dword[ebp-68]
   .cosy           equ dword[ebp-72]
   .sinz           equ dword[ebp-76]
   .cosz           equ dword[ebp-80]
   .ed1_vert       equ [ebp-96]
   .ed2_vert       equ [ebp-112]
   .ed1_vert_rot   equ [ebp-128]
   .fact           equ ebp-128
   .fAddx4         equ ebp-128-16




   mov     eax,[points_count_var]
   shr     eax,3
   add     eax,16
   invoke  VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov     .vert_unv_ptr,eax            ; unvisible vertices list


   mov     ecx,[points_count_var]
   mov     edi,.vert_unv_ptr
   xor     eax,eax
   shr     ecx,5
   add     ecx,8
   call    fill_aligned

  mov      .ed_counter,0
 .nx_edge:
   mov     eax,.ed_counter
   mov     ebx,.ed_counter
   and     eax,111b
   shr     ebx,3
   add     ebx,[edges_intersect_ptr]
   bt      [ebx],eax
   jnc     .no_coll_ed      ; no colided edge detected
   mov     esi,.ed_counter
   shl     esi,3
   add     esi,[edges_ptr]
   mov     eax,[esi]
   mov     ebx,[esi+4]
   imul    eax,[i12]
   imul    ebx,[i12]
   add     eax,[points_r_ptr]
   add     ebx,[points_r_ptr]
   movups  xmm0,[eax]
   movups  xmm1,[ebx]
   movaps  .ed1_vert,xmm0
   movaps  .ed2_vert,xmm1
   jmp     .do_rot

  .no_coll_ed:
   inc     .ed_counter
   jnz     .nx_edge
   jmp     .done

  .do_rot:
   mov     .side0,0
  .next_side0:
   mov     .side1,0
  .next_side1:
   mov     .side2,0
  .next_side2:

   fninit
   fld   [one_deg]
   fld   st
   fimul .side0   ; z
   fsincos
   fstp  .sinx
   fstp  .cosx
   fld   st
   fimul .side1 ; x
   fsincos
   fstp  .siny
   fstp  .cosy
   fimul .side2 ; y
   fsincos
   fstp  .sinz
   fstp  .cosz

   pushad
   push   .sinx
   push   .cosx
   push   .siny
   push   .cosy
   push   .sinz
   push   .cosz
   lea    edi,.matrix
   call   make_rotation_matrix
   popad

   push    ebp
   lea     esi,.ed1_vert           ; rotate vertices
   mov     edi,.ed1_vert_rot
   mov     ecx,1
   lea     ebx,.matrix
   call    rotary
   pop     ebp


   mov    esi,[triangles_ptr]
   xor    edx,edx
  .rd:  ; render
   push   esi
   push   edx
   push   ebp
   mov    eax,[esi]
   mov    ebx,[esi+4]
   mov    ecx,[esi+8]
   imul   eax,[i12]
   imul   ebx,[i12]
   imul   ecx,[i12]
   add    eax,.points_rot_ptr
   add    ebx,.points_rot_ptr
   add    ecx,.points_rot_ptr
   movups xmm0,[eax]
   movups xmm1,[ebx]
   movups xmm2,[ecx]

   mulps  xmm0,[.fact]
   mulps  xmm1,[.fact]
   mulps  xmm2,[.fact]
;   addps  xmm0,xmm0
;   addps  xmm1,xmm1
;   addps  xmm2,xmm2
;
;   addps  xmm0,[f500x3]
;   addps  xmm1,[f500x3]
;   addps  xmm2,[f500x3]
   addps  xmm0,[.fAddx4]
   addps  xmm1,[.fAddx4]
   addps  xmm2,[.fAddx4]

   movhlps xmm3,xmm0
   movhlps xmm4,xmm1
   movhlps xmm5,xmm2

   cvtps2dq xmm0,xmm0
   cvtps2dq xmm1,xmm1
   cvtps2dq xmm2,xmm2
   packssdw xmm0,[the_zero]
   packssdw xmm1,[the_zero]
   packssdw xmm2,[the_zero]
   movd     eax,xmm0
   movd     ebx,xmm1
   movd     ecx,xmm2
  ; shufps   xmm4,xmm4,11110011b
   movaps   xmm0,xmm3
   movlhps  xmm0,xmm4
   shufps   xmm0,xmm0,11111000b
;   orps     xmm0,xmm4
   movlhps  xmm0,xmm5
   int3
   andps    xmm0,[zero_hgst_dd]
   mov      edx,3000 shl 16 + 3000 ; x, y res of prj scr
   mov      esi,.z_buff_ptr
   add      esi,15000
   call     stencil_tri

   pop    ebp
   pop    edx
   pop    esi
   add    esi,12
   inc    edx
   cmp    edx,[triangles_count_var]
   jne    .rd

;check vertices
   mov      esi,.points_rot_ptr
   xor      ecx,ecx
  .d:       ; draw
   push     ecx
   movups   xmm0,[esi]
   mulps    xmm0,[.fact]
;   addps    xmm0,xmm0
   addps    xmm0,[.fAddx4]
;   addps    xmm0,[f500x3]
   movhlps  xmm1,xmm0
   cvtps2dq xmm0,xmm0
   movaps   xmm2,xmm1
   movd     eax,xmm0
   psrldq   xmm0,4
   movd     ebx,xmm0
   subss    xmm2,.margin
   addss    xmm1,.margin
   shufps   xmm2,xmm2,0
   shufps   xmm1,xmm1,0
   imul     ebx,[i3000]
 ;  add      ebx,ebx
   add      ebx,eax
   cmp      ebx,3000*3000+400
   ja       @f
   shl      ebx,2

   mov      edi,ebx
   add      ebx,.z_buff_ptr
   add      ebx,15000
 ;  int3
   movups   xmm0,[ebx-4]
   movups   xmm3,[ebx-4]
   movups   xmm4,[ebx+1490*4-4]
   movups   xmm5,[ebx+1490*4-4]
   movups   xmm6,[ebx-1490*4-4]
   movups   xmm7,[ebx-1490*4-4]
   cmpltps  xmm0,xmm2  ;,[ebx]
   cmpltps  xmm3,xmm1  ;,[ebx]
   cmpltps  xmm4,xmm2  ;,[ebx]
   cmpltps  xmm5,xmm1  ;,[ebx]
   cmpltps  xmm6,xmm2  ;,[ebx]
   cmpltps  xmm7,xmm1  ;,[ebx]
   xorps    xmm0,xmm3
   xorps    xmm4,xmm5
   xorps    xmm6,xmm7
   orps      xmm0,xmm4
   orps      xmm0,xmm6
   movmskps  eax,xmm0
   and      eax,111b
   or       eax,eax
   jz       @f
   mov      eax,ecx
   shr      ecx,3
   and      eax,111b
   add      ecx,.vert_unv_ptr
   bts      dword[ecx],eax    ; 1 - vert outside, 0 - inside

;   add      edi,.prj_buff_ptr
;   mov      [edi],ecx
;   mov      [edi+4],ecx
;   add      edi,4000
;   mov      [edi],ecx
;   mov      [edi+4],ecx

 @@:
   pop      ecx
   add      esi,12
   inc      ecx
   cmp      ecx,[points_count_var]
   jne      .d



   add    .side2,16
   cmp    .side2,256
   jna    .next_side2
   add    .side1,16
   cmp    .side1,256
   jna    .next_side1
   add    .side0,16
   cmp    .side0,256
   jna    .next_side0

  .done:

; count inside vert

   mov    ecx,[points_count_var]
   xor    ebx,ebx
  .cnt:
   mov    esi,ecx
   mov    eax,ecx
   shr    esi,3
   and    eax,111b
   add    esi,.vert_unv_ptr
   bt     dword[esi],eax
   jc     @f
   inc    ebx
 @@:
   loop   .cnt


   mov    .vert_unv_cnt,ebx
   mov    ecx,ebx
   int3
   mov    ebx,.vert_unv_ptr



   add   esp,160
   pop   ebp
ret
end if ; end comment
;===================================================================
teslate_colided_tri:
    push  ebp
    mov   ebp,esp
    sub   esp,20

    .new_vert  equ [ebp-4]
    .new_tri   equ [ebp-8]
    .tri_cnt   equ dword[ebp-12]   ; t counter
    .vert_cnt  equ dword[ebp-16]   ; v counter

    mov     ebx,[edges_coll_count]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_vert,eax  ; mem area for and new vert

    mov     ebx,[edges_coll_count]
    add     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_tri,eax  ; mem area for and new triangs
    mov     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     .new_tri,ebx
    push    eax
    mov     ebx,[triangles_count_var]
    mov     esi,[triangles_ptr]
    mov     edi,eax
    mov     ecx,[triangles_count_var]
    lea     ecx,[ecx*3]
    cld
    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
    pop    [triangles_ptr]





    mov    .tri_cnt,0
    mov    .vert_cnt,0




    xor     ecx,ecx
   .loopmain:
    push    ecx
    mov     esi,ecx
    mov     eax,ecx
    shr     esi,3
    and     eax,111b
    add     esi,[edges_intersect_ptr]
    bt      dword[esi],eax
    jnc     .skip
    mov     esi,ecx
    shl     esi,3
    add     esi,[edges_ptr]
    mov     eax,[esi]
    mov     ebx,[esi+4]
    imul    eax,[i12]
    imul    ebx,[i12]
    add     eax,[points_r_ptr]
    add     ebx,[points_r_ptr]
    movd    xmm2,[esi]
    movd    xmm3,[esi+4]
    movups  xmm7,[eax]
    movups  xmm1,[ebx]
    addps   xmm0,xmm1
    mulps   xmm0,[f05x3]
    pshufd  xmm2,xmm2,0
    pshufd  xmm3,xmm3,0

    mov     edi,[triangles_ptr]
    mov     esi,[triangles_normals_ptr]
    xor     ecx,ecx
  .next:
  ;  int3
    movdqu  xmm4,[edi]
    movdqu  xmm5,[edi]
    pcmpeqd xmm4,xmm2
    pcmpeqd xmm5,xmm3
    por     xmm4,xmm5
    movmskps eax,xmm4
    and     eax,0111b
    popcnt  ebx,eax
    cmp     ebx,2
    je      .found
    add     edi,12
    add     esi,12
    inc     ecx
    mov     ebx,[triangles_count_var]
    add     ebx,.tri_cnt
    cmp     ecx,ebx
    jnz     .next
    int3    ;sth_wrong
   .found:
    cmp     eax,011b
    jne     @f
;    movd    xmm6,[edi]
;    movd    xmm7,[edi+4]
    mov     ebx,[edi+8]
    jmp     .l
   @@:
    cmp    eax,101b
    jne    @f
 ;   movd    xmm6,[edi]
 ;   movd    xmm7,[edi+8]
    mov     ebx,[edi+4]
    jmp    .l
   @@:
 ;   movd    xmm6,[edi+4]
 ;   movd    xmm7,[edi+8]
    mov     ebx,[edi]
   .l:
     mov    edx,.vert_cnt
    imul   edx,[i12]
    add    edx,.new_vert
    movups [edx],xmm0   ; new calculated vertex
    mov    edx,.vert_cnt
    add    edx,[points_count_var]
    inc    .vert_cnt

;    movups xmm0,[esi]
    mov    eax,.tri_cnt   ; 1st to new list
    imul   eax,[i12]
    add    eax,.new_tri
    mov    [eax],edx
    mov    [eax+4],ebx
    movd   [eax+8],xmm2

    mov    [edi],edx      ; 2cond to old list
    mov    [edi+4],ebx
    movd   [edi+8],xmm3
    inc    .tri_cnt
  .skip:
    pop    ecx
    inc    ecx
    cmp    ecx,[edges_count]
    jne    .loopmain

    ;join vert and tri lists
;    mov    ebx,[triangles_count_var]
;    add    ebx,.tri_cnt
;    imul   ebx,[i12]
;    add    ebx,2000
;    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
;    push   eax
;    mov    esi,[triangles_ptr]
;    mov    edi,eax
;    mov    ecx,[triangles_count_var]
;    lea    ecx,[ecx*3]
;    cld
;    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
;    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
;    pop    [triangles_ptr]

    mov    ebx,[points_count_var]
    add    ebx,.vert_cnt
    imul   ebx,[i12]
    add    ebx,2000
    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    push   eax
    mov    esi,[points_r_ptr]
    mov    edi,eax
    mov    ecx,[points_count_var]
    lea    ecx,[ecx*3]
    rep    movsd
    mov    ecx,.vert_cnt
    lea    ecx,[ecx*3]
    mov    esi,.new_vert
    rep    movsd
    invoke VirtualFree ,[points_r_ptr],0 , MEM_RELEASE
    invoke VirtualFree ,dword .new_vert,0 , MEM_RELEASE
    pop    [points_r_ptr]

    mov    eax,.vert_cnt
    mov    ebx,.tri_cnt
    add    [points_count_var],eax
    add    [triangles_count_var],ebx

    mov   esp,ebp
    pop   ebp
ret


;===================================================================
divide_colided_edges:
; Proc divide by 2 all edges that intersect other triangles..
; Call after calling mark collided edges proc.

    push  ebp
    mov   ebp,esp
    sub   esp,120
    and   ebp,-16

    .new_vert  equ [ebp-4]
    .new_tri   equ [ebp-8]
    .tri_cnt   equ dword[ebp-12]   ; t counter
    .vert_cnt  equ dword[ebp-16]   ; v counter
    .vec1      equ [ebp-32]
    .vec2      equ [ebp-48]
    .norm      equ [ebp-64]

    mov     ebx,[edges_coll_count]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_vert,eax  ; mem area for and new vert

    mov     ebx,[edges_coll_count]
    add     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     ebx,300
    invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    mov     .new_tri,eax  ; mem area for and new triangs
    mov     ebx,[triangles_count_var]
    imul    ebx,[i12]
    add     .new_tri,ebx
    push    eax
    mov     ebx,[triangles_count_var]
    mov     esi,[triangles_ptr]
    mov     edi,eax
    mov     ecx,[triangles_count_var]
    lea     ecx,[ecx*3]
    cld
    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
    pop    [triangles_ptr]





    mov    .tri_cnt,0
    mov    .vert_cnt,0




    xor     ecx,ecx
   .loopmain:
    push    ecx
    mov     esi,ecx
    mov     eax,ecx
    shr     esi,3
    and     eax,111b
    add     esi,[edges_intersect_ptr]
    bt      dword[esi],eax
    jnc     .skip
    mov     esi,ecx
    shl     esi,3
    add     esi,[edges_ptr]
    mov     eax,[esi]
    mov     ebx,[esi+4]
    imul    eax,[i12]
    imul    ebx,[i12]
    add     eax,[points_r_ptr]
    add     ebx,[points_r_ptr]
    movd    xmm5,[esi]
    movd    xmm6,[esi+4]
    movups  xmm7,[eax]
    movups  xmm1,[ebx]
    movaps  .vec1,xmm7
    movaps  .vec2,xmm1
    addps   xmm7,xmm1
    mulps   xmm7,[f05x3]
    pshufd  xmm5,xmm5,0
    pshufd  xmm6,xmm6,0

    mov     edi,[triangles_ptr]
    mov     esi,[triangles_normals_ptr]
    xor     ecx,ecx
  .next:
    movdqu  xmm0,[edi]
    movdqu  xmm1,[edi]
    pcmpeqd xmm0,xmm5
    pcmpeqd xmm1,xmm6
    por     xmm0,xmm1
    movmskps eax,xmm0
    and     eax,0111b
    popcnt  ebx,eax
    cmp     ebx,2
    je      .found
    add     edi,12
    add     esi,12
    inc     ecx
    mov     ebx,[triangles_count_var]
 ;   sub     ebx,20
    add     ebx,.tri_cnt
    cmp     ecx,ebx
    jl      .next
    int3    ;sth_wrong
   .found:
    cmp     eax,011b
    jne     @f
    mov     ebx,[edi+8]
    jmp     .l
   @@:
    cmp    eax,101b
    jne    @f
    mov     ebx,[edi+4]
    jmp    .l
   @@:
    mov     ebx,[edi]
   .l:

    mov    edx,.vert_cnt
    imul   edx,[i12]
    add    edx,.new_vert
    movups [edx],xmm7   ; new calculated vertex
    mov    edx,.vert_cnt
    add    edx,[points_count_var]
    inc    .vert_cnt


if 1
    mov    eax,ebx
    imul   eax,[i12]
    add    eax,[points_r_ptr]
    movups xmm0,[eax]
    movaps xmm1,.vec1
;    movaps xmm6,.vec2
    subps  xmm0,xmm7
    subps  xmm1,xmm7
    movaps .vec1,xmm0
    movaps .vec2,xmm1
    push   edi
    push   ebx
    lea    esi,.vec1
    lea    edi,.vec2
    lea    ebx,.norm
    call   cross_aligned
    lea    edi,.norm
    call   normalize_vector

  ; calc orginal norm !!!!

    movups xmm0,[esi]    ; norm orginal tri
    movups xmm1,[esi]
    subps  xmm0,[epsilon1]
    addps  xmm1,[epsilon1]
    pop    ebx
    pop    edi
    movaps  xmm3,.norm
    movaps  xmm4,.norm
    cmpltps xmm3,xmm0 ;.norm
    cmpltps xmm4,xmm1 ;.norm
    pxor    xmm3,xmm4
    movmskps eax,xmm3
    and    eax,111b
end if
    mov    esi,.tri_cnt
    imul   esi,[i12]
    add    esi,.new_tri
    mov    [esi],edx     ; esi -  new list
    mov    [edi],edx     ; edi -  old list
    cmp    eax,111b
    je     @f
    mov    [esi+4],ebx
    movd   [esi+8],xmm5
    movd   [edi+4],xmm6
    mov    [edi+8],ebx
    jmp    .f
   @@:
    movd   [esi+4],xmm5
    mov    [esi+8],ebx
    mov    [edi+4],ebx
    movd   [edi+8],xmm6
   .f:
    inc    .tri_cnt
  .skip:
    pop    ecx
    inc    ecx
    cmp    ecx,[edges_count]
    jne    .loopmain

    ;join vert and tri lists
;    mov    ebx,[triangles_count_var]
;    add    ebx,.tri_cnt
;    imul   ebx,[i12]
;    add    ebx,2000
;    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
;    push   eax
;    mov    esi,[triangles_ptr]
;    mov    edi,eax
;    mov    ecx,[triangles_count_var]
;    lea    ecx,[ecx*3]
;    cld
;    rep    movsd
;    mov    ecx,.tri_cnt
;    lea    ecx,[ecx*3]
;    mov    esi,.new_tri
;    rep    movsd
;    invoke VirtualFree ,[triangles_ptr],0 , MEM_RELEASE
;    invoke VirtualFree ,dword .new_tri,0 , MEM_RELEASE
;    pop    [triangles_ptr]

    mov    ebx,[points_count_var]
    add    ebx,.vert_cnt
    imul   ebx,[i12]
    add    ebx,2000
    invoke VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    push   eax
    mov    esi,[points_r_ptr]
    mov    edi,eax
    mov    ecx,[points_count_var]
    lea    ecx,[ecx*3]
    rep    movsd
    mov    ecx,.vert_cnt
    lea    ecx,[ecx*3]
    mov    esi,.new_vert
    rep    movsd
    invoke VirtualFree ,[points_r_ptr],0 , MEM_RELEASE
    invoke VirtualFree ,dword .new_vert,0 , MEM_RELEASE
    pop    [points_r_ptr]

    mov    eax,.vert_cnt
    mov    ebx,.tri_cnt
    add    [points_count_var],eax
    add    [triangles_count_var],ebx

    add   esp,120
    pop   ebp
ret

if 0      ; begin comment of marl in vert


; detect_inside_vert:
; Procedure detects inner vertices. Only vertices of intersecting
; edges are looking for. (Checks only vertices from begin and end
; of intersecting edge.) For each such vertex look for matrix that
; rotates all vertices (normal vector of this vertex should be
; prependicular to screen surface). Renders all triangles that
; contains coordinates of projection of vertex that we discussing.
; (Projection coords inside x max, x min, y max, y min of rotated
; triangle.) If projected vertex lies on mesh surface it's not
; inner !




; detect inner vertices - ultra slow and not work as expectd
; i tried it do by projecting mesh many times
   mov     eax,[points_count_var]
   shr     eax,3
   add     eax,16
   invoke  VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke  MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
 ;  mov     .vert_unv_ptr,eax
   mov     [vertices_unvisible_ptr],eax

   mov     ecx,[points_count_var]
   mov     edi,eax
   xor     eax,eax
   shr     ecx,5
   add     ecx,8
   call    fill_aligned


     invoke CreateThread,NULL,NULL,th_smoo_ed0,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID0]
     mov    [hthread0],eax
     invoke SetThreadPriority,hthread0,THREAD_PRIORITY_TIME_CRITICAL


     invoke CreateThread,NULL,NULL,th_smoo_ed1,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID1]
     mov    [hthread1],eax
     invoke SetThreadPriority,hthread1,THREAD_PRIORITY_TIME_CRITICAL



     invoke CreateThread,NULL,NULL,th_smoo_ed2,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID2]
     mov    [hthread2],eax
     invoke SetThreadPriority,hthread2,THREAD_PRIORITY_TIME_CRITICAL


     invoke CreateThread,NULL,NULL,th_smoo_ed3,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID3]
     mov    [hthread3],eax
     invoke SetThreadPriority,hthread3,THREAD_PRIORITY_TIME_CRITICAL
 if 0
     invoke CreateThread,NULL,NULL,th_smoo_ed4,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID4]
     mov    [hthread4],eax
     invoke SetThreadPriority,hthread4,THREAD_PRIORITY_TIME_CRITICAL

     invoke CreateThread,NULL,NULL,th_smoo_ed5,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID5]
     mov    [hthread5],eax
     invoke SetThreadPriority,hthread5,THREAD_PRIORITY_TIME_CRITICAL

     invoke CreateThread,NULL,NULL,th_smoo_ed6,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID6]
     mov    [hthread6],eax
     invoke SetThreadPriority,hthread6,THREAD_PRIORITY_TIME_CRITICAL

     invoke CreateThread,NULL,NULL,th_smoo_ed7,\
            NULL,NORMAL_PRIORITY_CLASS,\
            [ThreadID7]
     mov    [hthread7],eax
     invoke SetThreadPriority,hthread7,THREAD_PRIORITY_TIME_CRITICAL
end if

     invoke SetThreadAffinityMask,[hthread0],0 ;1
     invoke SetThreadAffinityMask,[hthread1],0 ;2
     invoke SetThreadAffinityMask,[hthread2],0 ;3
     invoke SetThreadAffinityMask,[hthread3],0 ;4
  if 0
     invoke SetThreadAffinityMask,[hthread4],0 ;1
     invoke SetThreadAffinityMask,[hthread5],0 ;2
     invoke SetThreadAffinityMask,[hthread6],0 ;3
     invoke SetThreadAffinityMask,[hthread7],0 ;4
  end if

     invoke ResumeThread,[hthread0]
     invoke ResumeThread,[hthread1]
     invoke ResumeThread,[hthread2]
     invoke ResumeThread,[hthread3]
   ;  invoke ResumeThread,[hthread4]
   ;  invoke ResumeThread,[hthread5]
   ;  invoke ResumeThread,[hthread6]
   ;  invoke ResumeThread,[hthread7]


     invoke WaitForMultipleObjectsEx,4,hthread0,1,-1,0
     invoke CloseHandle,[hthread0]
     invoke CloseHandle,[hthread1]
     invoke CloseHandle,[hthread2]
     invoke CloseHandle,[hthread3]
;     invoke CloseHandle,[hthread4]
;     invoke CloseHandle,[hthread5]
;     invoke CloseHandle,[hthread6]
;     invoke CloseHandle,[hthread7]


   xor    ecx,ecx      ; count invisible vert
   xor    ebx,ebx
  .cnt:
   mov    esi,ecx
   mov    eax,ecx
   shr    esi,3
   and    eax,111b
   add    esi,[vertices_unvisible_ptr]  ;.vert_unv_ptr
   bt     dword[esi],eax
   jc     @f
   inc    ebx
 @@:
   inc    ecx
   cmp    ecx,[points_count_var]
   jnz    .cnt


;   mov    .vert_unv_cnt,ebx
   mov    ecx,ebx
;   int3
;   mov    ebx,.vert_unv_ptr
ret

th_smoo_ed0:
   mov   eax,0
   call  smooth_inside_edges_th
ret
th_smoo_ed1:
   mov   eax,1
   call  smooth_inside_edges_th
ret
th_smoo_ed2:
   mov   eax,2
   call  smooth_inside_edges_th
ret
th_smoo_ed3:
   mov   eax,3
   call  smooth_inside_edges_th
ret
th_smoo_ed4:
   mov   eax,4
   call  smooth_inside_edges_th
ret
th_smoo_ed5:
   mov   eax,5
   call  smooth_inside_edges_th
ret
th_smoo_ed6:
   mov   eax,6
   call  smooth_inside_edges_th
ret
th_smoo_ed7:
   mov   eax,7
   call  smooth_inside_edges_th
ret


smooth_inside_edges_th:
   push  ebp
   mov   ebp,esp
   sub   esp,200
   and   ebp,-16
   .vert_unv_ptr   equ [ebp-4]
   .prj_buff_ptr   equ [ebp-8]
   .side0          equ dword[ebp-12]
   .side1          equ dword[ebp-16]
   .side2          equ dword[ebp-20]
   .matrix         equ [ebp-56]
   .sinx           equ dword[ebp-60]
   .cosx           equ dword[ebp-64]
   .siny           equ dword[ebp-68]
   .cosy           equ dword[ebp-72]
   .sinz           equ dword[ebp-76]
   .cosz           equ dword[ebp-80]
   .points_rot_ptr equ [ebp-84]
   .z_buff_ptr     equ [ebp-88]
   .vert_unv_cnt   equ [ebp-92]
   .vert_ed_cnt    equ [ebp-96]
   .vert_unv2      equ [ebp-100]
 ;  .margin         equ dword[ebp-104]
   .th_start       equ dword[ebp-108]
   .th_end         equ dword[ebp-112]
   .fact           equ ebp-128
   .fAddx4         equ ebp-128-16
   .margin         equ ebp-160

   shl     eax,6
   mov     .th_start,eax
   add     eax,64
   mov     .th_end,eax

   mov     eax,3.5
   movd    xmm0,eax
   shufps  xmm0,xmm0,0
   movaps  [.margin],xmm0
   mov     eax,1250.0
   movd    xmm0,eax
   shufps  xmm0,xmm0,0
   movaps  [.fact],xmm0
   mov     eax,1900.0
   movd    xmm0,eax
   shufps  xmm0,xmm0,0
   movaps  [.fAddx4],xmm0

   mov     eax,[points_count_var]
   imul    eax,[i12]
   add     eax,60
   invoke  VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov     .points_rot_ptr,eax

 ;  mov     eax,[points_count_var]
 ;  shr     eax,3
 ;  add     eax,16
 ;  invoke  VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
 ;  or      eax,eax
 ;  jnz     @f
 ;  invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
 ; @@:
 ;  mov     .vert_unv_ptr,eax            ; unvisible vertices list



   mov     eax,3850*3850*4+65536
   invoke  VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or      eax,eax
   jnz     @f
   invoke MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov     .z_buff_ptr,eax            ; z buffer

;   mov     ecx,[points_count_var]
;   mov     edi,.vert_unv_ptr
;   xor     eax,eax
;   shr     ecx,5
;   add     ecx,8
;   call    fill_aligned

   ; fill prj bufer - draw stencil triangles (fill only z buff)
   ; after that  draw vertices of each triangle , mark
   ; if vertices are hidden

   ;  mark_inside_vertices
  mov     eax,.th_start
  mov     .side0,eax
 .next_side0:
   mov     .side1,0
 .next_side1:
   mov     .side2,0
 .next_side2:
   fninit
   fld   [one_deg]
   fld   st
   fimul .side0   ; z
   fsincos
   fstp  .sinx
   fstp  .cosx
   fld   st
   fimul .side1 ; x
   fsincos
   fstp  .siny
   fstp  .cosy
   fimul .side2 ; y
   fsincos
   fstp  .sinz
   fstp  .cosz

   pushad
   push   .sinx
   push   .cosx
   push   .siny
   push   .cosy
   push   .sinz
   push   .cosz
   lea    edi,.matrix
   call   make_rotation_matrix
   popad


   lea  esi,.matrix        ;esi - pointer to 3x3 matrix
   lea  ebx,[.fact]        ;ebx - ptr to scale
   call add_scale_to_matrix

   push   ebp
   mov    esi,[points_r_ptr]           ; rotate vertices
   mov    edi,.points_rot_ptr
   mov    ecx,[points_count_var]
   lea    ebx,.matrix
   call   rotary
   pop ebp

   mov    esi,.points_rot_ptr
   mov    ecx,[points_count_var]
   lea    ecx,[ecx*3]
   shr    ecx,2
   add    ecx,4
  @@:
   movaps xmm0,[esi]
   addps  xmm0,[.fAddx4]
   movaps [esi],xmm0
   add    esi,16
   loop   @b



   mov     ecx,3850*3850+7000
   mov     edi,.z_buff_ptr
   mov     eax,60000.1
   call    fill_aligned

   mov    esi,[triangles_ptr]
   xor    edx,edx
  .rd:  ; render
   push   esi
   push   edx
   push   ebp
   mov    eax,[esi]
   mov    ebx,[esi+4]
   mov    ecx,[esi+8]
   imul   eax,[i12]
   imul   ebx,[i12]
   imul   ecx,[i12]
   add    eax,.points_rot_ptr
   add    ebx,.points_rot_ptr
   add    ecx,.points_rot_ptr
   movups xmm0,[eax]
   movups xmm1,[ebx]
   movups xmm2,[ecx]

   movss  xmm3,[eax+8]
   movss  xmm4,[ebx+8]
   movss  xmm5,[ecx+8]

   cvtps2dq xmm0,xmm0
   cvtps2dq xmm1,xmm1
   cvtps2dq xmm2,xmm2
   packssdw xmm0,[the_zero]
   packssdw xmm1,[the_zero]
   packssdw xmm2,[the_zero]
   movd     eax,xmm0
   movd     ebx,xmm1
   movd     ecx,xmm2
   movaps   xmm0,xmm3
   movlhps  xmm0,xmm4
   shufps   xmm0,xmm0,11111000b
   movlhps  xmm0,xmm5
;   int3
   andps    xmm0,[zero_hgst_dd]
   mov      edx,3800 shl 16 + 3800 ; x, y res of prj scr
   mov      esi,.z_buff_ptr
   add      esi,15000
   call     stencil_tri

   pop    ebp
   pop    edx
   pop    esi
   add    esi,12
   inc    edx
   cmp    edx,[triangles_count_var]
   jne    .rd

;check vertices
   mov      esi,.points_rot_ptr
   xor      ecx,ecx
  .d:       ; draw
   push     ecx
   mov      edx,3800
   movups   xmm0,[esi]
   movss    xmm1,[esi+8]
   cvtps2dq xmm0,xmm0
   movd     eax,xmm0
   psrldq   xmm0,4
   movd     ebx,xmm0
   shufps   xmm1,xmm1,0

   imul     ebx,edx
   add      ebx,eax
 ;  cmp      ebx,3000*3000+400
 ;  ja       @f
   shl      ebx,2
   add      ebx,.z_buff_ptr
   add      ebx,15000
 ;  int3


   movups   xmm0,[ebx-4]
   movups   xmm3,[ebx-4]
   movups   xmm4,[ebx+3800*4-4]
   movups   xmm5,[ebx+3800*4-4]
   movups   xmm6,[ebx-3800*4-4]
   movups   xmm7,[ebx-3800*4-4]
   subss    xmm0,[.margin]
   addss    xmm3,[.margin]
   subps    xmm4,[.margin]
   addps    xmm5,[.margin]
   subps    xmm6,[.margin]
   addps    xmm7,[.margin]
   cmpltps  xmm0,xmm1
   cmpltps  xmm3,xmm1
   cmpltps  xmm4,xmm1
   cmpltps  xmm5,xmm1
   cmpltps  xmm6,xmm1
   cmpltps  xmm7,xmm1
   xorps    xmm0,xmm3
   xorps    xmm4,xmm5
   xorps    xmm6,xmm7
   orps     xmm0,xmm4
   orps     xmm0,xmm6
   movmskps  eax,xmm0
   and      eax,1b
   or       eax,eax
   jz       @f

   mov      eax,ecx
   shr      ecx,3
   and      eax,111b
   add      ecx,[vertices_unvisible_ptr]  ;.vert_unv_ptr
   mov      ebx,[ecx]
   bts      ebx,eax
   lock     xchg  [ecx],ebx
 ;  bts      dword[ecx],eax    ; 1 - vert outside, 0 - inside

 @@:
   pop      ecx
   add      esi,12
   inc      ecx
   cmp      ecx,[points_count_var]
   jne      .d

   add    .side2,32   ;12
   cmp    .side2,256
   jna    .next_side2
   add    .side1,32  ;12
   cmp    .side1,256
   jna    .next_side1
   mov    eax,.th_end
   add    .side0,12     ; insert here "4" to more adequate result
   cmp    .side0,eax
   jna    .next_side0



   invoke   VirtualFree ,.points_rot_ptr ,0 , MEM_RELEASE
   invoke   VirtualFree ,.z_buff_ptr ,0 , MEM_RELEASE


   add   esp,200
   pop   ebp
ret


end if     ; end comment of  mark inside vertices

;=====================================================
