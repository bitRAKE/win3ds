if 0  ; oct tree comment
;================================================
oct_tree_th:
      xor      eax,eax
      cmp      [edges_intersect_ptr],eax
      jne      @f
      
      mov      ebx,[edges_count]
      shr      ebx,3
      add      ebx,32
      malloc   ebx
      mov      [edges_intersect_ptr],eax
    @@:
      mov     ebx,2000
      malloc  ebx 
      mov     [intersections_ptr],eax
      mov     ebx,eax

      xor     ecx,ecx
    @@:   
      push    ecx
      nalloc  1024*1024+16       ; fill with -1
      pop     ecx                ; carefully free memory
      mov     [ebx+ecx*4],eax    ; of this construction.
      inc     ecx
      cmp     ecx,[CoresCount]
      jne     @b
      
      mov     ebx,[edges_count]
      add     ebx,20
      lea     ebx,[ebx*3]
      nalloc  ebx
      mov     [edges_inter_indices_ptr],eax
      mov     eax,build_oct_tree
      mov     ecx,1 ;[CoresCount]
      xor     edx,edx
      call    call_thread
      mov     ecx,[edges_count]
      shr     ecx,3 + 2
      inc     ecx
      mov     esi,[edges_intersect_ptr]
      xor     ebx,ebx
      cld
   @@:
      lodsd
      popcnt  edx,eax
      add     ebx,edx
      loop    @b
      mov     [edges_coll_count],ebx
   
ret
;====================================================
free_intersection_mem:
      mov     ebx,[intersections_ptr]

      xor     ecx,ecx
    @@:   
      push    ecx
      mfree   [ebx+ecx*4]      
      pop     ecx                ; carefully free memory
                                 ; of this construction.
      inc     ecx
      cmp     ecx,[CoresCount]
      jne     @b
      mfree   [intersections_ptr]
      mfree   [edges_inter_indices_ptr]
ret
end if
;====================================================
draw_oct_tree:
      push     ebp
      mov      ebp,esp
   
      and      ebp,-16
      sub      esp,200
      .counters_ptr     equ dword [ebp-4]   
      .boxes_ptr        equ dword [ebp-8]   
      .nest_level       equ dword [ebp-12]   
      .curr_pos         equ dword [ebp-16]

      .points_count_var equ dword [ebp-64]
      .trian_count_var  equ dword [ebp-60]
      .points_r_ptr     equ dword [ebp-56]
      .triangles_ptr    equ dword [ebp-52]
      .po_rot_ptr       equ dword [ebp-48]
      .points_n_rot_ptr equ dword [ebp-44]
      .edges_ptr        equ dword [ebp-40]
      .edges_count      equ dword [ebp-36]

      .startA           equ xword [ebp-80]
      .endA             equ xword [ebp-96]
      .edcoord2        equ xword [ebp-112]
   
      NLEVEL = 3
      cld
      lea      esi,[points_count_var]
      lea      edi,.points_count_var
      cld
      mov      ecx,8
      rep      movsd
      
      xorps    xmm0,xmm0
      
      movaps   xmm1,xmm0
      movss    xmm2,[scale]
      shufps   xmm2,xmm2,0
      cvtdq2ps xmm3,[xxadd]
      mulps    xmm1,xmm2
      addps    xmm1,xmm3
      cvtss2si eax,xmm1
      shufps   xmm1,xmm1,11100001b
      cvtss2si ebx,xmm1
      movzx    edx,[xres_var]
      imul     ebx,edx
      add      ebx,eax
      shl      ebx,2
      and      ebx,-16
      add      ebx,[screen_ptr]
      shl      edx,2
      pcmpeqd  xmm7,xmm7
      mov      ecx,8
    @@:  
      movaps   xmm6,[ebx]
      orps     xmm6,xmm7
      movaps   [ebx],xmm6       
      add      ebx,edx
      loop     @b
      mov      eax,0.5
      movd     xmm6,eax
      shufps   xmm6,xmm6,0
      movaps   xmm5,xmm6
 
      pcmpeqd  xmm1,xmm1
      cvtdq2ps xmm2,xmm1
      psrld    xmm1,31
      cvtdq2ps xmm1,xmm1
      movaps   .startA,xmm2
      movaps   .endA,xmm1
      subps    xmm1,xmm2
      mov      eax,4
      cvtsi2ss xmm3,eax
      shufps   xmm3,xmm3,0
      divps    xmm1,xmm3
      xorps    xmm7,xmm7
      xorps    xmm6,xmm6
      xorps    xmm5,xmm5
      movlhps  xmm7,xmm1
      movlhps  xmm6,xmm1
      movlhps  xmm5,xmm1
      shufps   xmm7,xmm7,00000010b
      shufps   xmm6,xmm6,00001000b
      shufps   xmm5,xmm5,00100000b
      mov      esi,[intersect_counters_ptr]
      add      esi,4+8*4
      cld
      mov      ecx,1
    .l1:  
      push     ecx
    
      mov      ecx,4
    .l2:  
      push     ecx
    
      mov      ecx,4
    .l3:
      push     ecx
  
      movaps   xmm1,xmm2

      movss    xmm3,[scale]
      shufps   xmm3,xmm3,0
      cvtdq2ps xmm4,[xxadd]
      mulps    xmm1,xmm3
      addps    xmm1,xmm4
      pmovzxwd xmm3,[min_work_x]
      movlhps  xmm1,xmm1
      cvtdq2ps xmm3,xmm3
      cmpltps  xmm3,xmm1
      movmskps ebx,xmm3
      cmp      ebx,0011b
      jne      .skp
      cvtss2si eax,xmm1
      shufps   xmm1,xmm1,11110001b
      cvtss2si ebx,xmm1
      movzx    edx,[xres_var]
      imul     ebx,edx
      add      ebx,eax
      shl      ebx,2
      add      ebx,[screen_ptr]
      shl      edx,2
      lodsd
  ;    int3
      mov      ecx,eax
      or       eax,-1
      shr      eax,cl
      movd     xmm3,eax
      shufps   xmm3,xmm3,0
;      movd     xmm4,eax
;      shufps   xmm4,xmm4,0
   ;   pcmpeqd  xmm4,xmm4
   ;   psrldq   xmm4,28
   ;   pmulld   xmm3,xmm4
      mov      ecx,8
    @@:  
      movups   xmm4,[ebx]
      orps     xmm4,xmm3
      movups   [ebx],xmm4       
      add      ebx,edx
      loop     @b
   .skp:
      addps    xmm2,xmm7
      pop      ecx
      loop     .l3
      addps    xmm2,xmm6
      shufps   xmm2,xmm2,11100111b ; zero x
      pop      ecx
      loop     .l2
      addps    xmm2,xmm5
      shufps   xmm2,xmm2,11101100b ; zer y
      pop      ecx
      loop     .l1
      
      add      esp,200
      pop      ebp
ret
;=================================================
build_oct_tree:

      push     ebp
      mov      ebp,esp
   

      and      ebp,-16
      sub      esp,250
      .counters_ptr     equ dword [ebp-4]   
      .boxes_ptr        equ dword [ebp-8]   
      .nest_level       equ dword [ebp-12]   
      .curr_pos         equ dword [ebp-16]

      .points_count_var equ dword [ebp-64]
      .trian_count_var  equ dword [ebp-60]
      .points_r_ptr     equ dword [ebp-56]
      .triangles_ptr    equ dword [ebp-52]
      .po_rot_ptr       equ dword [ebp-48]
      .points_n_rot_ptr equ dword [ebp-44]
      .edges_ptr        equ dword [ebp-40]
      .edges_count      equ dword [ebp-36]

      .comp_mask        equ xword [ebp-80]
      .edcoord1         equ xword [ebp-96]
      .edcoord2         equ xword [ebp-112]
      .ed_counter       equ dword [ebp-116]
      .tab_ptrs_ptr     equ dword [ebp-120]
    
      .curr_f           equ dword [ebp-124]
      .curr_mask        equ dword [ebp-128]
      .part             equ       [ebp-132]
      
      .pivot            equ xword [ebp-148]
      .curr_divisior    equ xword [ebp-164]
      .ed_source        equ dword [ebp-168]
      .insert           equ byte  [ebp-169]
      .rest             equ byte  [ebp-170]
      .bx_counter       equ dword [ebp-174]
      .edindex1         equ xword [ebp-192]
      .edindex2         equ xword [ebp-208]
      .bx_address       equ dword [ebp-212]
      .th_no            equ dword [ebp-216]
      .ed_start         equ dword [ebp-220]
      .ed_end           equ dword [ebp-224]
   
      

      NLEVEL = 4
      cld
      lea      esi,[points_count_var]
      lea      edi,.points_count_var
      cld
      mov      ecx,8
      rep      movsd
      mov      .th_no,ebx
      mov      ecx,1
      
      mov      eax,.edges_count
      cdq
      idiv     ecx
      mov      ecx,eax
      imul     eax,ebx
      mov      .ed_start,eax
      add      eax,ecx
      xor      ecx,ecx
      cmp      ebx,8
      mov      ecx,edx
      add      eax,ecx
      mov      .ed_end,eax 

      
      xor      eax,eax
      mov      [edges_coll_count],eax
      ; I assume: 1. regular tree boxes
      ;           2. 3 level depth= 8+8^2+8^3 boxes
      ;           3. linear ptr and counter buffer
      mov      ebx,(8+8*8+8*8*8+64*64+4096*8+64) shl 2
      ;calc tirs count at each box
      malloc   ebx
      mov      .counters_ptr,eax
   
      malloc   ebx
      mov      .boxes_ptr,eax
      mov      ecx,ebx
      mov      edi,eax
      cld
      shr      ecx,2
      xor      eax,eax
      rep      stosd
      mov      eax,.trian_count_var
      add      eax,10
      shl      eax,2
      malloc   eax
      mov      .tab_ptrs_ptr,eax
      mov      .insert,0
    .ins:

      mov      ecx,8+8*8+8*8*8+64*64+4096*8+64
      mov      edi,.counters_ptr
      cld

      xor      eax,eax
      rep      stosd
    
      mov      esi,.triangles_ptr
      mov      ecx,.trian_count_var
       
      cld
    .nx_tri:
      mov      edi,.points_r_ptr
      ; position in counter list
      lodsd
      xchg     eax,ebx
      lodsd
      xchg     eax,edx
      lodsd
      imul     eax,12
      imul     ebx,12
      imul     edx,12
  
      xorps    xmm0,xmm0
      ; xm0 = pivot point
      movups   xmm1,[edi+eax]    
      movups   xmm2,[edi+ebx]
      movups   xmm3,[edi+edx]
      push     ecx
      xor      ecx,ecx
      mov      .nest_level,ecx
      mov      .curr_pos,ecx
      mov      .part,dword 0.5
      xor      ebx,ebx
    .ll:
      movaps   xmm4,xmm0
      movaps   xmm5,xmm0
      movaps   xmm6,xmm0
      cmpltps  xmm4,xmm1
      cmpltps  xmm5,xmm2
      cmpltps  xmm6,xmm3
      
      movaps   xmm7,xmm4
      pcmpeqd  xmm4,xmm5
      pcmpeqd  xmm5,xmm6
      pcmpeqd  xmm7,xmm6
      
      andps    xmm5,xmm4
      andps    xmm5,xmm7
      
      movmskps eax,xmm5
      
      and      eax,111b
      cmp      .nest_level,NLEVEL-1
      je       .store
      cmp      eax,111b
      jne      .store
      ; must increase cnt corresp tri in previous level

   .divide:
      movaps   xmm5,xmm6
      movmskps eax,xmm6
      or       ebx,eax
      shl      ebx,3   
      ; extend xm6 from -1 to 0 into -1 to 1
      xorps    xmm4,xmm4   
      pcmpeqd  xmm4,xmm5
      psrld    xmm4,31
      ; xm5 = 0 or 1
      paddd    xmm5,xmm4
      ; xm5 = -1 or 1
      cvtdq2ps xmm5,xmm5  
      movlps   xmm4,.part
      shufps   xmm4,xmm4,0
      mulps    xmm5,xmm4
      subps    xmm0,xmm5
      mov      eax, 0.5
      movd     xmm5,eax
      mulps    xmm4,xmm5
      movss    .part,xmm4      
      ; xm0 = new pivot
      inc      .nest_level


      ; 0,  1,  2,   3,    4,    5,    ; nest lev
      ; 0,  8,  64,  512,  4096, 32768 ; offfset
      ; 0,  8,  8^2, 8^3,  8^4,  8^5
      
      cmp      .nest_level,NLEVEL
      jna      .ll
     

    .store:    ; store ptr / increase counter
      ; ebx = stsrt msk;
      ; 1.unpack
      ; ebx =        ... 0111,     0111,     0111,     0111
      ; 2.mul by .nest level,  so 32 bit, max 10 nest levels      
      ; ebx = hi->lo ... 8^(nl-4), 8^(nl-3), 8^(nl-2), 8^(nl-1)
      mov      eax,.nest_level
      call     oct_tree_calc_adress

      cmp      .insert,1
      jne      @f
      mov      edi,.counters_ptr
      mov      eax,dword[edi+edx]
      shl      eax,2
      mov      ebx,.boxes_ptr
      mov      ebx,[ebx+edx]
      mov      ecx,esi        ; insert tri to oct tree
      sub      ecx,12
      mov      [ebx+eax],ecx

    @@:
      mov      edi,.counters_ptr
      inc      dword[edi+edx]
      pop      ecx
      dec      ecx
      jnz      .nx_tri
      cmp      .insert,1
      je       .en1
      ; assign ptr to every box
      cld
      mov      edx,.tab_ptrs_ptr
      mov      edi,.boxes_ptr
      mov      esi,.counters_ptr
      mov      ecx,8+64+64*8+64*64+8*4096+2
      mov      eax,edx
     ; xor      ebx,ebx
    @@:  
      stosd
      lodsd
    ;  add      ebx,eax
      shl      eax,2
      add      edx,eax
      mov      eax,edx
      loop     @b

      mov      .insert,1
      jmp      .ins
   .en1:
     
      

      
      mfree     .tab_ptrs_ptr
    ;  mfree     .counters_ptr
      mfree     .boxes_ptr
      mov       eax,.counters_ptr
      mov       [intersect_counters_ptr] ,eax
      add       esp,250
      pop       ebp
ret
if 0                                 
;=====================================================
.divide_box:
      movmskps eax,xmm5
      and      eax,111b
      shl      ebx,3
      and      ebx,eax
      mov      .curr_mask,ebx
      ; extend xm5 from -1 to 0 into -1 to 1
      xorps    xmm4,xmm4   
      pcmpeqd  xmm4,xmm5
      psrld    xmm4,31
      ; xm5 = 0 or 1
      paddd    xmm5,xmm4
      ; xm5 = -1 or 1
      cvtdq2ps xmm5,xmm5  
      movlps   xmm4,.part
      shufps   xmm4,xmm4,0
      mulps    xmm5,xmm4
      subps    xmm0,xmm5
      mov      eax, 0.5
      movd     xmm5,eax
      mulps    xmm4,xmm5
      movss    .part,xmm4      
      ; xm0 = new pivot
  ;    inc      .nest_level

ret
end if
if 1
;================================================
oct_tree_calc_adress:
; in eax = nest level, from 1  to 4
;    ebx = mask of pivot points compare
; out: 
;    edx = adress
;    ecx = times of repeat in box (rest cause)
          push     eax ebx esi edi
          xor      edx,edx
          or       eax,eax
          jz       .end
          
          mov      esi,1
        @@:
          mov      ecx,eax
          dec      ecx
          lea      ecx,[ecx*3]
          shl      esi,cl

         @@:
          mov      edi,ebx
          shr      ebx,3
          and      edi,111b
         ; inc      edi
          mov      ecx,eax
          dec      ecx
          lea      ecx,[ecx*3]
          shl      edi,cl
          add      edx,edi
          dec      eax
          jnz      @b    
          mov      ecx,esi
          inc      edx
       .end:
          shl      edx,2
          shl      ecx,3
          pop      edi esi ebx eax
ret
end if
if 0
;===================================================================
traverse_tree:
; in: ebx = adress of struct with params
;           lowest 4 bits = thread No   
      .counters_ptr     equ dword [ebp-4]   
      .boxes_ptr        equ dword [ebp-8]   
      .nest_level       equ dword [ebp-12]   
      .curr_pos         equ dword [ebp-16]

      .points_count_var equ dword [ebp-64]
      .trian_count_var  equ dword [ebp-60]
      .points_r_ptr     equ dword [ebp-56]
      .triangles_ptr    equ dword [ebp-52]
      .po_rot_ptr       equ dword [ebp-48]
      .points_n_rot_ptr equ dword [ebp-44]
      .edges_ptr        equ dword [ebp-40]
      .edges_count      equ dword [ebp-36]

      .comp_mask        equ xword [ebp-80]
      .edcoord1         equ xword [ebp-96]
      .edcoord2         equ xword [ebp-112]
      .ed_counter       equ dword [ebp-116]
      .tab_ptrs_ptr     equ dword [ebp-120]
    
      .curr_f           equ dword [ebp-124]
      .curr_mask        equ dword [ebp-128]
      .part             equ       [ebp-132]
      
      .pivot            equ xword [ebp-148]
      .curr_divisior    equ xword [ebp-164]
      .ed_source        equ dword [ebp-168]
      .insert           equ byte  [ebp-169]
      .rest             equ byte  [ebp-170]
      .bx_counter       equ dword [ebp-174]
      .edindex1         equ xword [ebp-192]
      .edindex2         equ xword [ebp-208]
      .bx_address       equ dword [ebp-212]
      .th_no            equ dword [ebp-216]
      .ed_start         equ dword [ebp-220]
      .ed_end           equ dword [ebp-224]
      push     ebp
      sub      esp,250
     ; int3
      mov      ebp,ebx      
      and      ebp,0xfffffff0
      ; ebp is aligned
      and      ebx,11b


      mov      .th_no,ebx
      mov      ecx,2  ;[CoresCount]
      
      mov      eax,.edges_count
      cdq
      idiv     ecx
      mov      ecx,eax
      imul     eax,ebx
      mov      .ed_start,eax
      add      eax,ecx
      xor      ecx,ecx
      cmp      ebx,7
      cmove    ecx,edx
      add      eax,ecx
      mov      .ed_end,eax 
     
      mov       ecx,.ed_start
      mov       esi,ecx
      shl       esi,3
      add       esi,.edges_ptr
     
   .nx_edge:
   
      movlps    xmm0,[esi]
      movlps    xmm1,[esi]
      mov       .ed_counter,ecx                           
      lodsd
      xchg      eax,ebx
      lodsd
      shufps    xmm0,xmm0,0
      shufps    xmm1,xmm1,01010101b
      mov       .part,dword 0.5
      mov       .ed_source,esi
      movups    .edindex1,xmm0
      movups    .edindex2,xmm1
   
      imul      ebx,12
      imul      eax,12
      mov       edi,.points_r_ptr
      pcmpeqd   xmm7,xmm7 
      xorps     xmm0,xmm0
      psrldq    xmm7,4 
      movups    .pivot,xmm0
      ; xm0 = pivot point
   
      movups    xmm1,[edi+ebx]
      movups    xmm2,[edi+eax]
      pand      xmm1,xmm7
      pand      xmm2,xmm7
      movups    .edcoord1,xmm1
      movups    .edcoord2,xmm2
      ; xm1, xm2 = edge coords
      xor       ebx,ebx
      mov      .curr_mask,ebx
      mov      .nest_level,ebx
      mov      .rest,bl
      xor      edx,edx
      xor      ecx,ecx
    .nx_bx:
      mov      .bx_counter,ecx
      mov      .bx_address,edx
      cmp      edx,(8*8+8*8*8+64*64+64)*4
      ja       .chck_rest
      mov      esi,edx
      mov      edi,edx  
      add      esi,.boxes_ptr
      add      edi,.counters_ptr

   .tree:
      ; chck part of tree if ecx = 1 only one box
      push     ecx 
      mov      ecx,[edi]
    
      ; check box of curr nest level
      lodsd
      push     esi edi
      or       ecx,ecx
      jz       .nx_tree
      xchg     eax,esi  
    .chck_box: 
      lodsd            
      
      push     esi ecx
      xchg     eax,esi
      movups   xmm2,[esi]
      movups   xmm3,[esi]
      pcmpeqd  xmm2,.edindex1
      pcmpeqd  xmm3,.edindex2
      por      xmm3,xmm2
      xor      eax,eax
      movmskps ebx,xmm3
      and      ebx,111b
      or       ebx,ebx
      jnz       .skip    ; edge possessed by curr tri
      lodsd
      xchg     eax,ebx
      lodsd
      xchg     eax,edx
      lodsd
      mov      edi,.points_r_ptr
      imul     ebx,12
      imul     edx,12
      imul     eax,12

      movups   xmm2,[edi+ebx]
      movups   xmm3,[edi+edx]
      movups   xmm4,[edi+eax]
   
;      intersect_tri: ; Moeller-Trumbore method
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
   
      movups   xmm0,.edcoord1
      movups   xmm1,.edcoord2

      movups   xmm7,xmm0
      subps    xmm0,xmm1
      movaps   xmm1,xmm0
      dpps     xmm0,xmm0,01110111b
      sqrtps   xmm0,xmm0
      movss    xmm6,xmm0
      rcpps    xmm0,xmm0
      mulps    xmm0,xmm1
      movups   xmm1,.edcoord2
      mov      eax,1
      call     intersect_tri
    .skip:
      pop      ecx esi
      cmp      eax,1
      jne      .ff
      mov      eax,.ed_counter
      mov      edx,eax
      shr      edx,3
      add      edx,[edges_intersect_ptr]
      and      eax,111b
   lock     bts      [edx],eax    ; mark if itersected
      pop      edi esi ecx
      ; next edge
      jmp      .nx_ed             ; break loop
   .ff:
      sub      ecx,1
      jnz      .chck_box
   .nx_tree:   
      pop      edi esi ecx
      cmp      .rest,1
      jne      @f
   

      
      mov      edx,.bx_address
                                                                                                      
      add      edx,4
      mov      ecx,.bx_counter
      dec      ecx
      jnz      .nx_bx
      jmp      .chck_rest

      @@:
   .divide2:
      movups   xmm0,.pivot
      movups   xmm1,.edcoord1
      movups   xmm2,.edcoord2
      cmpltps  xmm1,xmm0
      cmpltps  xmm2,xmm1
      pcmpeqd  xmm1,xmm2
      movmskps ebx,xmm1
      and      ebx,111b
      cmp      ebx,111b
      jne      .chck_rest
      ; divide_box
      movmskps eax,xmm2
      mov      ebx,.curr_mask
      and      eax,111b
      shl      ebx,3
      and      ebx,eax
      mov      .curr_mask,ebx
      add      .nest_level,1

      ; extend xm6 from -1 to 0 into -1 to 1
      xorps    xmm4,xmm4   
      pcmpeqd  xmm4,xmm2
      psrld    xmm4,31
      ; xm5 = 0 or 1
      paddd    xmm2,xmm4
      ; xm5 = -1 or 1
      movups   xmm0,.pivot
      cvtdq2ps xmm2,xmm2  
      movlps   xmm4,.part
      shufps   xmm4,xmm4,0
      mulps    xmm2,xmm4
      subps    xmm0,xmm2
      movups   .pivot,xmm0
      mov      eax, 0.5
      movd     xmm5,eax
   ;   mulps    xmm4,xmm2
      mulps    xmm4,xmm5 
      movss    .part,xmm4      
      ; xm0 = new pivot
      mov      eax,.nest_level
      mov      ebx,.curr_mask
      call     oct_tree_calc_adress
      mov      ecx,1  ; single box                                                                                                                                                                                                                                                                                 
      cmp      .nest_level,NLEVEL
      jne      .nx_bx
    
    .chck_rest:
      mov      .rest,1
  
      inc      .nest_level
      mov      ebx,.curr_mask
      mov      eax,ebx
      and      eax,111b
      shr      ebx,3
      or       ebx,eax
      mov      .curr_mask,ebx
      mov      eax,.nest_level
  
      cmp      eax,NLEVEL
      ja       .nx_ed
      call     oct_tree_calc_adress
 
      jmp      .nx_bx
      
    .nx_ed:
      mov       esi,.ed_source
      mov       ecx,.ed_counter
      add       ecx,1
      cmp       ecx,.ed_end   ;.edges_count
      jnae      .nx_edge
      
    
      add       esp,250
      pop       ebp
ret
end if
if 0
;====================================================================
mark_colided_edges:
; Proc has function of smothing inside edges also.
;   if eax = 1,2 smooth inside edges method selector
;   if eax = 3 -> tesselate, new vert in intersected point

      push     ebp
      mov      ebp,esp
      sub      esp,76

      .minx_ptr         equ dword [ebp-4]   ;
      .minx_ptr2        equ dword [ebp-8]   ;
      .srt_ptr          equ dword [ebp-12]  ; sorted tris
      .ed_srt           equ dword [ebp-16]

      .points_count_var equ dword [ebp-64]
      .trian_count_var  equ dword [ebp-60]
      .points_r_ptr     equ dword [ebp-56]
      .triangles_ptr    equ dword [ebp-52]
      .po_rot_ptr       equ dword [ebp-48]
      .points_n_rot_ptr equ dword [ebp-44]
      .edges_ptr        equ dword [ebp-40]
      .edges_count      equ dword [ebp-36]

      .vert_sum         equ dword [ebp-40]  ; \  not xchg
      .tri_sum          equ       [ebp-44]  ; /  order
      .t_ptr            equ dword [ebp-48]
      .v_ptr            equ dword [ebp-52]
      .cores            equ dword [ebp-56]

      cld
      lea      esi,[points_count_var]
      lea      edi,.points_count_var
      cld
      mov      ecx,8
      rep      movsd

      push     eax
      mov      [thread_params+4],eax
      cmp      al,2
      je       @f
      cmp      al,1
      je       @f
      prompt   prompt_det_coll_ed  ; macro
      jmp      .f
    @@:
      prompt   prompt_smooth_in_ed
      jmp      .no_mallo
    .f:
      cmp      byte [thread_params+4],3
      jne      .no_mallo
      mov      eax,[triangles_count_var]
      shr      eax,3
      add      eax,200
      malloc   eax
      ; memory for tri to rem msk
      mov      [thread_params+16],eax
      mov      edi,eax
      mov      ecx,[triangles_count_var]
      shr      ecx,3 + 2
      add      ecx,10
      xor      eax,eax
      cld
      rep      stosd
   .no_mallo:
      mov      ebx,.points_count_var
      add      ebx,80
      imul     ebx,12
      malloc   ebx
      mov      [thread_params],eax
      push     eax
      ; **************************
      ; speed up mem structs below
      ; **************************
      mov      eax,.trian_count_var
      add      eax,100
      imul     eax,12
      malloc   eax
      ; sorted  triangles list
      mov      .srt_ptr,eax
      mov      [thread_params+12],eax

      mov      eax,.trian_count_var
      add      eax,100
      shl      eax,3
      push     eax
      malloc   eax
      mov      .minx_ptr,eax
      ; ptr to tri indices + min tri and max ed 'x' coord
      pop      eax
      malloc   eax
      mov      .minx_ptr2,eax

      mov      esi,.triangles_ptr
      xor      ecx,ecx
      mov      edi,eax
      cld
      mov      eax,10000
      cvtsi2ss xmm3,eax
      shl      eax,2
      cvtsi2ss xmm4,eax
    @@:
      lodsd
      xchg     ebx,eax
      lodsd
      xchg     edx,eax
      lodsd
      push     esi
      imul     ebx,12
      imul     edx,12
      imul     eax,12
      mov      esi,.points_r_ptr
      movups   xmm0,[eax+esi]
      movups   xmm1,[ebx+esi]
      movups   xmm2,[edx+esi]
      minps    xmm0,xmm1
      minps    xmm0,xmm2
      mulps    xmm0,xmm3
      addps    xmm0,xmm4
      cvtss2si eax,xmm0
      stosd
      mov      eax,ecx
      stosd
      pop      esi
      inc      ecx
      cmp      ecx,.trian_count_var
      jne      @b

      mov      edi,.minx_ptr
      mov      esi,.minx_ptr2
      mov      ecx,.trian_count_var
      call     sort_hybrid
      ; sort to allow early reject from chck loop
      mov      esi,.minx_ptr2
      mov      edi,.srt_ptr
      mov      ecx,.trian_count_var
      cld
     @@:
      lodsd
      lodsd
      imul     eax,12
      add      eax,.triangles_ptr
      xchg     esi,eax
      movsd
      movsd
      movsd
      xchg     esi,eax
      loop     @b
      ; str_ptr = adress to sorted triangles list
      ; minimal X coord is taken as key sort order

     ; **************************
     ; speed up mem structs above
     ; **************************

     mfree   .minx_ptr
     mfree   .minx_ptr2

     pop     eax
     mov     edi,eax
     mov     ecx,.points_count_var
     lea     ecx,[ecx*3]
     mov     eax,-1
     cld
     rep     stosd

     mov     eax,mark_colided_edges_th
     xor     edx,edx
     mov     ecx,[CoresCount]
     mov     .cores,ecx
     call    call_thread

     cmp     [thread_params+4],byte 3 ; tess ?
     jne     .noTess

     ;   thread_params+20  ++
     ;   granularity 16 bytes
     ;   definitions like this:
     ;
     ;  .new_vert_list_ptr          + 0
     ;  .curr_new_vert_index        + 4
     ;  .curr_new_tris_index        + 8
     ;  .new_tris_list_ptr          + 12

     mov     esi,thread_params+20
     pxor    xmm0,xmm0
     mov     ecx,.cores
    @@:
     movups  xmm1,[esi]
     paddd   xmm0,xmm1
     add     esi,16
     loop    @b

     shufps  xmm0,xmm0,11111001b
     movlps  .tri_sum,xmm0 ; t and v sums
     movd    eax,xmm0      ; sum of tris
     or      eax,eax
     jz      .skip_cnt
     add     eax,[triangles_count_var]

     add     eax,100
     imul    eax,12
     malloc  eax
     mov     .t_ptr,eax

     mov     edi,eax
     mov     esi,[thread_params+12]
     ; triangles list != [triangles_ptr] list
     mov     edx,[triangles_count_var]
     xor     ecx,ecx
   .filter:
     mov     ebx,ecx
     mov     eax,ecx
     cld
     shr     ebx,3
     and     eax,111b
     add     ebx,[thread_params+16]
     bt      [ebx],eax    ; check mask
     jc      @f           ; if tri should be removed
     movsd
     movsd
     movsd
     jmp     .f4
   @@:
     add     esi,12
   .f4:
     inc     ecx
     cmp     ecx,edx
     jnz     .filter

     mov     eax,[thread_params+16]  ; free mem mask
     mfree   eax

     mov     ecx,.cores                   ;   \
     lea     esi,[thread_params+20]   ;
     mov     edx,[points_count_var]   ;
   .llfix:                            ;
     push    ecx                      ;      |
     push    esi                      ;
     mov     ecx,[esi+4]   ; t cnt    ;      |
     mov     esi,[esi]     ; t ptr    ;
     or      ecx,ecx                  ;      |
     jz      .nxa                     ;
     lea     ecx,[ecx*3]              ;
   .lfix:                             ;
     lodsd                            ;
     btr     eax,31                   ;      >  fix t lists
     jnc     @f                       ;
     add     eax,edx                  ;
   @@:                                ;      |
     stosd                            ;
     loop    .lfix                    ;      |
   .nxa:                              ;
     pop     esi                      ;      |
     add     edx,[esi+8]  ; v cnt     ;
     add     esi,16                   ;
     pop     ecx                      ;    /
     loop    .llfix                   ;  /
     ; t list is renewed

     mov     ecx,.vert_sum
     add     ecx,[points_count_var]
     add     ecx,100
     imul    ecx,12
     malloc  ecx
     mov    .v_ptr,eax
     mov     edi,eax
     mov     ecx,[points_count_var]
     mov     esi,[points_r_ptr]
     lea     ecx,[ecx*3]
     cld
     rep     movsd

     mov     ecx,.cores
     mov     esi,thread_params+20
   .v_lis:
     push    esi ecx
     mov     ecx,[esi+8]  ; v cnt
     mov     esi,[esi+12] ; v ptr
     lea     ecx,[ecx*3]
     rep     movsd
     pop     ecx esi
     add     esi,16
     loop    .v_lis
     ; v list is renewed

     mov     ecx,.cores
     mov     esi,thread_params+20
   .fre:
     push    esi ecx
     mov     eax,[esi]
     mov     ebx,[esi+12]
     push    eax
     mfree   ebx
     pop     eax
     mfree   eax
     pop     ecx esi
     add     esi,16
     loop    .fre

     mfree   [points_r_ptr]
     mov     eax,.v_ptr
     mov     [points_r_ptr],eax
     mfree   [triangles_ptr]
     mov     ebx,.t_ptr
     mov     [triangles_ptr],ebx
     mov     ecx,.tri_sum
     mov     edx,.vert_sum
     add     [triangles_count_var],ecx
     add     [points_count_var],edx
     jmp     .skip_cnt

   .noTess:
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
     pop     eax           ; mark 0, 1, 2 or 3
     cmp     eax,3
     je      @f
     or      eax,eax
     jnz     .skip_cnt     ; smooth ins edges cause
   @@:
     mov     ecx,[edges_count]
     shr     ecx,3 + 2
     inc     ecx
     mov     esi,[edges_intersect_ptr]
     xor     ebx,ebx
     cld
   @@:
     lodsd
     popcnt  edx,eax
     add     ebx,edx
     loop    @b


     mov     [edges_coll_count],ebx
   .skip_cnt:
     mfree   dword[thread_params]
     mfree   .srt_ptr
     leave
ret
end if
;======================================================
if 0
smooth_jagged2:
   .tcv3               equ dword [ebp-4]
   .ang_sum            equ       [ebp-8]
 
   .normEd             equ xword [ebp-64]
   .vertEd1            equ       [ebp-80]   ; \
   .vertEd2            equ       [ebp-96]   ; /  not xchg order
   .indexEd1           equ       [ebp-112]  ; \  broadcasted index
   .indexEd2           equ       [ebp-128]  ; /  not xchg order
   .value              equ xword [ebp-144]
   
   .curr_ed_ptr        equ dword [ebp-44]
   .points_count_var   equ dword [ebp-40]
   .trian_count_var    equ dword [ebp-36]
   .points_r_ptr       equ dword [ebp-32]
   .triangles_ptr      equ dword [ebp-28]
   .po_rot_ptr         equ dword [ebp-24]
   .points_n_rot_ptr   equ dword [ebp-20]
   .edges_ptr          equ dword [ebp-16]
   .edges_count        equ dword [ebp-12]

    

    push     ebp
    mov      ebp,esp
    and      ebp,-16
    sub      esp,160

    cld
    lea      esi,[points_count_var]
    lea      edi,.points_count_var
    cld
    mov      ecx,8
    rep      movsd
    mov      edx,- 0.008889
    movd     xmm0,edx
    shufps   xmm0,xmm0,0
    movaps   .value,xmm0    ; margin value
    mov      eax,.trian_count_var
    lea      eax,[eax*3]
    mov      .tcv3,eax
     
   

   mov     esi,[edges_inter_indices_ptr]
   xor     ecx,ecx
 .nx_ed:
   mov     .curr_ed_ptr,esi
   push    ecx
   lodsb
   cmp     al,-1
   je      .nxe
   movzx   eax,al
   mov     ebx,[intersections_ptr]
   mov     ebx,[ebx+eax*4]
   ; ebx = page
   lodsw

   movzx   eax,ax
   ; eax = index
   imul    eax,20
   mov     esi,[eax+ebx]
   ; esi =  record:
   ; tri index, ed index, t, u, v
   lodsd
   mov     ebx,eax
   shl     eax,3
   add     eax,.edges_ptr
   movlps  xmm0,[eax]
   movlps  xmm1,[eax]
   shufps  xmm0,xmm0,0
   shufps  xmm1,xmm1,01010101b
   movaps  .indexEd1,xmm0
   movaps  .indexEd2,xmm1
   movups  xmm6,[esi+4]
   ; xm6 = t, u, v
   mov     ebx,[eax+4]
   mov     edx,[eax]
   imul    ebx,12
   imul    edx,12
   mov     edi,.points_r_ptr
   movups  xmm0,[ebx+edi]
   movups  xmm1,[edx+edi]
   movups  .vertEd2,xmm0  
   movups  .vertEd1,xmm1
   subps   xmm0,xmm1
   movaps  xmm2,xmm0
   dpps    xmm0,xmm0,01110111b
   rsqrtps xmm0,xmm0
   mulps   xmm2,xmm0
   movups  .normEd,xmm2
 .second_method:      ; 2cond algo based on summing angles around
                      ; base vertex. I assume both edge verices
                      ; are not boundary if both sine angles sums
                      ; are above 3.8.
   
   xor      eax,eax
   mov      .ang_sum,eax
   lea      ebx,.indexEd1
 .calc_ang_sum:
   push     ebx
   mov      ebx,[ebx]
   mov      esi,.triangles_ptr
   
   xor      ecx,ecx
   xorps    xmm7,xmm7
 .search:
   lodsd
   cmp      ebx,eax
   je       @f
   inc      ecx
   cmp      ecx,.tcv3 
   jnz      .search
   jmp      .ang_done
 @@:
   push     esi
   mov      edx,ecx
   mov      eax,ecx
   xor      edx,edx
   push     ebx
   mov      ebx,3
   div      ebx
   pop      ebx

   push     edx
   shr      eax,2
   ; edx = tri index
   mov      esi,eax             ; i tried sum all angles around vert with
   imul     esi,12              ; .indexEd1 and .indexEd2
   add      esi,.triangles_ptr
   mov      edi,.points_r_ptr
   lodsd
   imul     eax,12
   movups   xmm0,[eax+edi]
   lodsd
   imul     eax,12
   movups   xmm1,[eax+edi]
   lodsd
   imul     eax,12
   movups   xmm2,[eax+edi]
   movaps   xmm3,xmm0
   subps    xmm0,xmm1
   subps    xmm1,xmm2
   subps    xmm2,xmm3
   movaps   xmm3,xmm0
   movaps   xmm4,xmm1
   movaps   xmm5,xmm2
   dpps     xmm0,xmm0,01110111b
   dpps     xmm1,xmm1,01110111b
   dpps     xmm2,xmm2,01110111b
   rsqrtps  xmm0,xmm0

   rsqrtps  xmm1,xmm1
   rsqrtps  xmm2,xmm2            ;         1
   mulps    xmm0,xmm3            ;    xm0/  \
   mulps    xmm1,xmm4            ;     /     \
   mulps    xmm2,xmm5            ;   0 \      \
   pop      edx                  ;       \     \ xm1
;   and      edx,111b            ;         \    \
   cmp      edx,1                ;           \   \
   ; angle "1"                   ;       xm2   \  \     xm3 = pi - xm0 - xm1
   jne      @f                   ;               \ \
   dpps     xmm0,xmm1,01110111b  ;                 \
   movaps   xmm5,xmm0            ;                   2
   jmp      .ang
  @@:
   cmp      edx,2
   jne      @f
   ; angle "2"
   dpps     xmm2,xmm1,01110111b
   movaps   xmm5,xmm2
   jmp      .ang
  @@:
   ; angke "0"
   dpps     xmm0,xmm2,01110111b
   movaps   xmm5,xmm0
 .ang:
;   xorps    xmm1,xmm1
   movaps   xmm2,[the_one]
;   comiss   xmm5,xmm1        ; is cosinus negative ?
;   ja       @f
;   xorps    xmm5,[sign_mask] ; .. so negate,
;   addps    xmm5,xmm2        ; add one,
;   movaps   xmm2,xmm5        ; and add to angles sum instead sinus..
;   jmp      .adan
  @@:
   ; I calc sinus of angles ..
   mulps    xmm5,xmm5
   subps    xmm2,xmm5
   sqrtps   xmm2,xmm2  ; sin
 .adan:
   ; ... and add to xm7
   addps    xmm7,xmm2
   pop      esi
   inc      ecx
   cmp      ecx,.tcv3 ;eax
   jnz      .search
 .ang_done:
   pop      ebx
   mov      eax,[ebx]
   cmp      eax,.indexEd1
   jne      @f
   movss    .ang_sum,xmm7
   sub      ebx,16
   jmp      .calc_ang_sum
  @@:
   mov      ebx,3.8
   movlps   xmm5,.ang_sum
   movd     xmm4,ebx
   mov      eax,.indexEd1
   comiss   xmm7,xmm5      ; second (indexEd2) sum is greater?
   ja       .Ed1_outer     ; means vertex with first Ed1 index is outer
   mov      eax,.indexEd2
 .Ed1_outer:
   cmpnltss xmm7,xmm4
   cmpnltss xmm5,xmm4
   andps    xmm5,xmm7
   movmskps ebx,xmm5
   ; I assume if both sums of sinuses are
   ; below 3.8 means both verts are not border.
   and      ebx,1b
   cmp      ebx,1
   je       .nxe
   movaps   xmm0,xmm6
   shufps   xmm0,xmm0,0    ; xmm0 - t
   mulps    xmm0,.normEd
   addps    xmm0,.vertEd2  ; vert Ed 2 is ray origin
   ; xmm0 -- intersection point coords
   movaps   xmm7,.normEd
   mulps    xmm7,.value    ; remains margin value
   movaps   xmm5,.vertEd1
   cmp      eax,.indexEd2
   je       @f
   movaps   xmm5,.vertEd2
 @@:
   movaps   xmm6,xmm0
   movaps   xmm4,xmm0
   addps    xmm6,xmm7
   subps    xmm4,xmm7
   movaps   xmm0,xmm6
   movaps   xmm2,xmm4
   subps    xmm6,xmm5
   subps    xmm4,xmm5
   dpps     xmm6,xmm6,01110111b
   dpps     xmm4,xmm4,01110111b
   comiss   xmm6,xmm4 ; compare lenghts^2
   jna      @f
   movaps   xmm0,xmm2 ; choose value appropriate to greater lenght
 @@:
   imul     eax,12
   movhlps  xmm6,xmm0
   add      eax,.points_r_ptr
   movlps   [eax],xmm0
   movss    [eax+8],xmm6
 .nxe:  
   pop      ecx 
   mov      esi,.curr_ed_ptr
   inc      ecx
   add      esi,3
   cmp      ecx,.edges_count
   jnz      .nx_ed
   add      esp,160
   pop      ebp
ret
end if
