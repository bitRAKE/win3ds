
tri_fc_th0:
  xor    eax,eax
  movaps xmm0,xword[tri_area_x1]
  call   tri_fc_th_frame
  invoke SendMessage,hthread0 ,WM_FINISH,0,0
  invoke ExitThread,0
ret

tri_fc_th1:
  mov    eax,1
  movaps xmm0,xword[tri_area_x1]
  call   tri_fc_th_frame
  invoke SendMessage,hthread1 ,WM_FINISH,0,0
  invoke ExitThread,1
ret

tri_fc_th2:
  mov    eax,2
  movaps xmm0,xword[tri_area_x1]
  call   tri_fc_th_frame
  invoke SendMessage,hthread2 ,WM_FINISH,0,0
  invoke ExitThread,2
ret

tri_fc_th3:
  mov    eax,3               ;hwnd
  movaps xmm0,xword[tri_area_x1]
  call   tri_fc_th_frame
  invoke SendMessage,hthread3,WM_FINISH,0,0
  invoke ExitThread,3
ret
tri_fc_th_frame:
;   triangulize threaded proc
;   in: eax - th id
;       xmm0 - triang area as 4 dwords

   .tri_frame    equ  [ebp-16]
   .vert_rot     equ  [ebp-32]
   .vert_counter equ  [ebp-36]
   push     ebp
   mov      ebp,esp
   sub      esp,64
   and      ebp,-16
   movaps   .tri_frame,xmm0

   emms
   mov      edi,[new_tri_ptr]  ; mem buffer
   mov      ecx,[triangles_count_var]
   mov      ebx,[triangles_count_var]
   and      ebx,0011b
   shr      ecx,2
   mov      edx,ecx
   imul     edx,eax
   imul     edx,[i12]
   cmp      eax,3
   jne      @f
   add      ecx,ebx
 @@:
   mov      esi,[triangles_ptr]
   add      esi,edx
   shl      edx,2
   add      edi,edx

   ; do new triangles list
  .look_for:
   push     ecx

   mov      ecx,3
   mov      .vert_counter,dword 0
  .search:    ; search through edges list
   push     ecx
   cmp      ecx,3
   jne      @f
   movq     mm0,[esi]
   movq     mm1,[esi]
   pshufw   mm1,mm1,01001110b
   jmp      .do
 @@:
   cmp      ecx,2
   jne      @f
   movq     mm0,[esi+4]
   movq     mm1,[esi+4]
   pshufw   mm1,mm1,01001110b
   jmp      .do
 @@:
   movdqu   xmm0,[esi]
   pshufd   xmm0,xmm0,00001000b
   movdq2q  mm0,xmm0
   movdq2q  mm1,xmm0
   pshufw   mm1,mm1,01001110b
 .do:
   mov      ebx,[edges_ptr]
   xor      edx,edx      ; edx - edges counter == index
   mov      ecx,[edges_count]
  @@:
   movq     mm2,mm0
   movq     mm3,mm1
   pcmpeqd  mm2,[ebx]
   pcmpeqd  mm3,[ebx]
   pmovmskb eax,mm2
   cmp      eax,0xff
   je       .found
   pmovmskb eax,mm3
   cmp      eax,0xff
   je       .found
   add      edx,1
   add      ebx,8
   sub      ecx,1
   jnz      @b
  ; pop      ecx
  ; jmp      .next
  ; int3    ; sth not ok
  ; prompt -  object degenerated
  .found:
   add      edx,[points_count_var]
   mov      [edi],edx  ; index of vert temporaly to new triangles list
   ; rotate, scale and translate this vertex
   ; and check if it lay in triangulation frame
   shl      edx,2
   pushad
   push     esi
   push     edi
;   push     ecx
   push     ebx

   lea      esi,[edx*3]
   add      esi,[new_vert_ptr]

   lea    ebx,[matrix_scaled]
   mov    ecx,1
   lea    edi,.vert_rot
   call   rotary

   movaps   xmm2,.tri_frame
   movaps   xmm0,.vert_rot
   movhlps  xmm3,xmm2
   movaps   xmm1,.vert_rot
   movdqu   xmm4,[xxadd]
   cvtdq2ps xmm4,xmm4
   addps    xmm0,xmm4
   addps    xmm1,xmm4
   cmpltps  xmm2,xmm0
   cmpltps  xmm3,xmm1
   xorps    xmm3,xmm2
   movmskps eax,xmm3
   and      eax,11b
   cmp      eax,11b
   jne      .no_in_f
   ; vert of tri in frame area
   cmp      [td_wp_flag],0
   je       @f    ;whole, both pos & negative
   movmskps eax,xmm0
   and      eax,100b
   cmp      eax,100b
   jne      .no_in_f
  @@:
   add      dword .vert_counter,1
   ; vertices count in trianglation area
 .no_in_f:

   pop     ebx
;   pop     ecx
   pop     edi
   pop     esi
   popad
   add      edi,4
   pop      ecx
   sub      ecx,1
   jnz      .search

   sub      edi,12
   cmp      dword .vert_counter,3
   jge      .do_tri   ; tri full in triangulize area
 @@:
   pxor     xmm5,xmm5
   movdqu   xmm4,[esi]
   movdqu   [edi],xmm4
 ;  cld
 ;  movsd
 ;  movsd
 ;  movsd
   movdqu   [edi+12],xmm5
   movdqu   [edi+16+12],xmm5
   movd     [edi+32+12],xmm5
   jmp      .next
 .do_tri:
   movd     mm4,[edi]  ;   (x)mm4 - (x)mm6   ->  indexes
   movd     mm5,[edi+4]
   movd     mm6,[edi+8]
   movd     xmm4,[esi]
   movd     xmm5,[esi+4]
   movd     xmm6,[esi+8]

   movd     [edi],xmm4     ; indexes in new triangles list
   movd     [edi+4],mm4
   movd     [edi+8],mm6

   movd     [edi+12],mm4
   movd     [edi+16],mm5
   movd     [edi+20],mm6

   movd     [edi+24],mm4
   movd     [edi+28],xmm5
   movd     [edi+32],mm5

   movd     [edi+36],mm6
   movd     [edi+40],mm5
   movd     [edi+44],xmm6
  .next:
   add      edi,48
   pop      ecx
   add      esi,12
   sub      ecx,1
   jnz      .look_for


   add     esp,64
   pop     ebp

ret

tri_fc_th:
;   triangulize threaded proc
;   in: eax - th id


   emms
   mov      edi,[new_tri_ptr]  ; mem buffer
   mov      ecx,[triangles_count_var]
   mov      ebx,[triangles_count_var]
   and      ebx,0011b
   shr      ecx,2
   mov      edx,ecx
   imul     edx,eax
   imul     edx,[i12]
   cmp      eax,3
   jne      @f
   add      ecx,ebx
 @@:
   mov      esi,[triangles_ptr]
   add      esi,edx
   shl      edx,2
   add      edi,edx

   ; do new triangles list
  .look_for:
   push     ecx

   mov      ecx,3
  .search:    ; search through edges list
   push     ecx
   cmp      ecx,3
   jne      @f
   movq     mm0,[esi]
   movq     mm1,[esi]
   pshufw   mm1,mm1,01001110b
   jmp      .do
 @@:
   cmp      ecx,2
   jne      @f
   movq     mm0,[esi+4]
   movq     mm1,[esi+4]
   pshufw   mm1,mm1,01001110b
   jmp      .do
 @@:
   movdqu   xmm0,[esi]
   pshufd   xmm0,xmm0,00001000b
   movdq2q  mm0,xmm0
   movdq2q  mm1,xmm0
   pshufw   mm1,mm1,01001110b
 .do:
   mov      ebx,[edges_ptr]
   xor      edx,edx      ; edx - edges counter == index
   mov      ecx,[edges_count]
  @@:
   movq     mm2,mm0
   movq     mm3,mm1
   pcmpeqd  mm2,[ebx]
   pcmpeqd  mm3,[ebx]
   pmovmskb eax,mm2
   cmp      eax,0xff
   je       .found
   pmovmskb eax,mm3
   cmp      eax,0xff
   je       .found
   add      edx,1
   add      ebx,8
   sub      ecx,1
   jnz      @b
  ; pop      ecx
  ; jmp      .next
  ; int3    ; sth not ok

  .found:
   add      edx,[points_count_var]
   mov      [edi],edx  ; index
   add      edi,4
   pop      ecx
   sub      ecx,1
   jnz      .search

   sub      edi,12
   movd     mm4,[edi]  ;   (x)mm4 - (x)mm6   ->  indexes
   movd     mm5,[edi+4]
   movd     mm6,[edi+8]
   movd     xmm4,[esi]
   movd     xmm5,[esi+4]
   movd     xmm6,[esi+8]

   movd     [edi],xmm4     ; indexes in new triangles list
   movd     [edi+4],mm4
   movd     [edi+8],mm6

   movd     [edi+12],mm4
   movd     [edi+16],mm5
   movd     [edi+20],mm6

   movd     [edi+24],mm4
   movd     [edi+28],xmm5
   movd     [edi+32],mm5

   movd     [edi+36],mm6
   movd     [edi+40],mm5
   movd     [edi+44],xmm6
   add      edi,48
  .next:
   pop      ecx
   add      esi,12
   sub      ecx,1
   jnz      .look_for

ret
triangulize_all_faces:   ;all faces from teslate area
; in:
;  uses global variables that describes triangles, vertices and edges
;  eax - thread id
; out:
;  sets new global variables that describes triangles and vertices,
;  but edges parameters should be computed externally.
   push ebp
   mov  ebp,esp
   sub  esp,100
   and  ebp,0xfffffff0
   prompt  prompt_tri
   .new_vert_ptr equ [ebp-4]
   .new_tri_ptr  equ [ebp-8]
   .new_edge_ptr equ [ebp-12]
   .th_no        equ [ebp-16]
   .end_tri      equ [ebp-20]
   .tri_ptr      equ [ebp-24]
   mov    .th_no,eax
   mov    eax,[edges_count]
   add    eax,[points_count_var]
   add    eax,10
   shl    eax,2
   lea    eax,[eax*3]

   invoke VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   mov    .new_vert_ptr,eax
   mov    [new_vert_ptr],eax
   mov    esi,[points_r_ptr]
   mov    edi,eax
   mov    ecx,[points_count_var]
 @@:
   movups xmm0,[esi]
   movups [edi],xmm0
   add    esi,12
   add    edi,12
   loop   @b


   mov      esi,[edges_ptr]
   mov      ecx,[edges_count]
   mov      eax,0.5
   movd     xmm0,eax
   shufps   xmm0,xmm0,0
 .calc_mid_vert:
   mov      eax,[esi]
   mov      ebx,[esi+4]
   shl      eax,2
   shl      ebx,2
   lea      eax,[eax*3]
   lea      ebx,[ebx*3]
   add      eax,[points_r_ptr]
   add      ebx,[points_r_ptr]
   movups   xmm1,[eax]
   movups   xmm2,[ebx]
   subps    xmm1,xmm2
   mulps    xmm1,xmm0
   addps    xmm2,xmm1
   movups   [edi],xmm2
   add      esi,8
   add      edi,12
   sub      ecx,1
   jnz      .calc_mid_vert

   mov      eax,[triangles_count_var]
   add      eax,10
   shl      eax,4
   lea      eax,[eax*3]
   invoke VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   mov      .new_tri_ptr,eax
   mov      [new_tri_ptr],eax

;   mov      eax,[triangles_count_var]
;   add      eax,10
;   shl      eax,4
;   lea      eax,[eax*3]
;   invoke VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
;   mov      .tri_ptr,eax


   invoke CreateThread,NULL,NULL,tri_fc_th0,\
           NULL,NORMAL_PRIORITY_CLASS,\
           [ThreadID0]
    mov    [hthread0],eax
    invoke SetThreadPriority,hthread0,THREAD_PRIORITY_TIME_CRITICAL

    invoke CreateThread,NULL,NULL,tri_fc_th1,\
           NULL,NORMAL_PRIORITY_CLASS,\
           [ThreadID1]
    mov    [hthread1],eax
    invoke SetThreadPriority,hthread1,THREAD_PRIORITY_TIME_CRITICAL

    invoke CreateThread,NULL,NULL,tri_fc_th2,\
           NULL,NORMAL_PRIORITY_CLASS,\
           [ThreadID2]
    mov    [hthread2],eax
    invoke SetThreadPriority,hthread2,THREAD_PRIORITY_TIME_CRITICAL

    invoke CreateThread,NULL,NULL,tri_fc_th3,\
           NULL,NORMAL_PRIORITY_CLASS,\
           [ThreadID3]
    mov    [hthread3],eax
    invoke SetThreadPriority,hthread3,THREAD_PRIORITY_TIME_CRITICAL

    invoke SetThreadAffinityMask,[hthread0],[thread_array]
    invoke SetThreadAffinityMask,[hthread1],[thread_array+4]
    invoke SetThreadAffinityMask,[hthread2],[thread_array+8]
    invoke SetThreadAffinityMask,[hthread3],[thread_array+12]

    invoke ResumeThread,[hthread0]
    invoke ResumeThread,[hthread1]
    invoke ResumeThread,[hthread2]
    invoke ResumeThread,[hthread3]

    invoke WaitForMultipleObjectsEx,4,hthread0,1,-1,0
    invoke CloseHandle,[hthread0]
    invoke CloseHandle,[hthread1]
    invoke CloseHandle,[hthread2]
    invoke CloseHandle,[hthread3]




   invoke  VirtualFree ,[points_r_ptr],0 , MEM_RELEASE
   invoke  VirtualFree ,[triangles_ptr],0 , MEM_RELEASE


   push      dword .new_vert_ptr
   pop       [points_r_ptr]




if 1
   mov       esi,.new_tri_ptr
   mov       edi,.new_tri_ptr
   mov       ecx,[triangles_count_var]
   shl       ecx,2
   xor       edx,edx
 .remove:
   cmp       dword[esi],0
   jne       @f
   cmp       dword[esi+4],0
   jne       @f
   cmp       dword[esi+8],0
   jne       @f
   add       esi,12
   loop      .remove
   jmp       .done
  @@:
   movdqu    xmm0,[esi]
   movq      [edi],xmm0
   psrldq    xmm0,8
   movd      [edi+8],xmm0
   add       edi,12
   add       edx,1
   add       esi,12
   loop      .remove
  .done:
end if

   push   dword .new_tri_ptr
   pop    [triangles_ptr]

   mov    eax,[edges_count]
   add    [points_count_var],eax
;   mov    eax,[edges_count]
;   lea    eax,[eax*3]
;   mov    [edges_count],eax
;   mov    eax,[triangles_count_var]
;   shl    eax,2
   mov    [triangles_count_var],edx

   cls ;macro


   add  esp,100
   pop  ebp
ret


do_variable_slices_ptr_buff:
; Procedure match every screen pixel with ptr, wich describes
; its depth history. If dword ptr = byte cnt = 0, not depth
; history, pixel has background color.
; in:  esi - counter buff
;      edi - ptr buff
;      eax - voxels depth history buff
;      ecx - count of all screen pixels
       jecxz  .end
     .again:
       movzx  edx,byte[esi]
       or     edx,edx
       jz     .zero
       mov    [edi],eax
       shl    edx,2
       add    eax,edx
       jmp    .u_cnts
     .zero:
       mov    [edi],dword 0
     .u_cnts:
       add    esi,1
       add    edi,4
       sub    ecx,1
       jnz    .again
    .end:
ret

count_transparent_voxels:
; in:
;    edi - ptr to slices_cnt buffer
;          this buff describes how many
;          slices has every rendered pixel
;    eax - size x of screen
;    ebx - size y of scr
; out:
;    ecx - count of all transparent voxels
     push  ebp
   ;  int3
     mul   ebx
     xor   ebp,ebp
     shr   eax,2
     add   eax,1
     mov   esi,eax
   @@:
     movzx eax,byte[edi]
     movzx ebx,byte[edi+1]
     movzx ecx,byte[edi+2]
     movzx edx,byte[edi+3]
     add   ebp,eax
     add   ebp,ebx
     add   ebp,ecx
     add   ebp,edx
     add   edi,4
     sub   esi,1
     jnz   @b
     mov   ecx,ebp
     pop   ebp
ret
if 1   ; dd count
remove_unused_vertices:
; in:
;    eax - triangles (faces) ptr
;    ebx - points (vertices) ptr
;    ecx - triangles (faces) count
;    edx - points (vertices) count
; out:
;    changed points_ptr(ebx) list
;    ecx - new vertices count

    push  ebp
    mov   ebp,esp
    sub   esp,32

  .triangles_ptr           equ [ebp-4]
  .points_ptr              equ [ebp-8]
  .triangles_count         equ [ebp-12]
  .points_count            equ [ebp-16]
  .new_vert_with_old_i_ptr equ [ebp-20]
;  .new_tri_list_ptr        equ [ebp-24]
  .points_new_cnt          equ [ebp-28]

  mov   .triangles_ptr,eax
  mov   .points_ptr,ebx
  mov   .triangles_count,ecx
  mov   .points_count,edx

  prompt  prompt_unused_vert

  mov     eax,[points_count_var]
  shl     eax,4
;  mul     [i16]
  add     eax,65536
  invoke  VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
  or      eax,eax
  jnz     @f
  int3
 @@:
  mov    .new_vert_with_old_i_ptr,eax

;  movzx   eax,[triangles_count_var]
;  mul     [i6]
;  add     eax,65536
;  invoke  VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
;  or      eax,eax
;  jnz     @f
;  int3
; @@:
;   mov    .new_tri_list_ptr,eax

; od zm=0 do points_count rob - sprawdz czy w liœcie triangles
; jest zm jesli tak pisz dany vertex do listy .new_vert wraz z jego
; starym indeksem zm
;---------
; from zm=0 to points_count do - check if in triangles list
; is zm, if yes, write this vertex with old index zm to .new_vert list

  mov   dword .points_new_cnt,0
  mov   edi,.new_vert_with_old_i_ptr
  xor   eax,eax
  mov   edx,.triangles_count
  lea   edx,[edx*3]
 .find_index:
  mov   esi,.triangles_ptr
  xor   ecx,ecx
 .find:
  cmp   eax,[esi]
  je    .vert_exist
  add   esi,4
  add   ecx,1
  cmp   ecx,edx
  jnz   .find
  jmp   .loop_e ; vertex not exist in triangles list

 .vert_exist:
  mov    ebx,eax
  shl    ebx,2
  lea    ebx,[ebx*3]
  add    ebx,.points_ptr
  movups xmm0,[ebx]
  movlps  [edi],xmm0
  movhlps xmm0,xmm0
  movss   [edi+8],xmm0
  mov    [edi+12],eax
  add    edi,16
  add    dword .points_new_cnt,1
 .loop_e:
  add    eax,1
  cmp    eax,.points_count
  jnz    .find_index

; in the list pointed by .new_vert..._ptr are new
; vertices and its old index, list pointed by .triangles_ptr
; (.new_tri.._ptr) need renew too, instead old, it will be
; new indexes

  xor  eax,eax
  mov  edx,.triangles_count
  lea  edx,[edx*3]
  mov  edi,.new_vert_with_old_i_ptr
 .find_again:
  mov  ebx,[edi+12]
  mov  esi,.triangles_ptr
  xor  ecx,ecx
 .search:
  cmp  [esi],ebx
  jne  @f
  mov  [esi],eax
 @@:
  add  esi,4
  add  ecx,1
  cmp  ecx,edx
  jnz  .search
  add  edi,16
  add  eax,1
  cmp  eax,.points_new_cnt
  jnz  .find_again

  mov  esi,.new_vert_with_old_i_ptr    ;copy mem
  mov  edi,.points_ptr
  mov  ecx,.points_new_cnt

 @@:
  movups xmm0,[esi]
  movups [edi],xmm0
  add    esi,16
  add    edi,12
  sub    ecx,1
  jnz    @b

  invoke  VirtualFree ,.new_vert_with_old_i_ptr,0 , MEM_RELEASE
  cls
  mov   ecx,.points_new_cnt

  mov   esp,ebp
  pop   ebp
ret

end if ; dd count

if 0
; Remove slots - small slits that are side effect of teslate faces
; inside defined area.
;;----
; usun szczeliny -> najpierw przeszukuj liste krawedzi,
; jesli w innej krawedzi jeden z indeksow sie powtarza (ale nie oba),
; licz wektrory jednostkowe tej pierwszej i drugiej krawedzi.
; Jesli ich iloczyn skalarny jest rowny jeden, licz dlugosc
; tych krawedzi. Teraz bierz werteks krotszej krawedzi (tylko
; nie ten opisany przez wspolny indeks) i sprawdz czy lezy on
; miedzy werteksami dluzszej krawedzi. Jesli tak podziel trojkat
; zawierajacy dluzsza krawedz, taki powinien byc tylko jeden
; (choc niekoniecznie); wzdluz krawedzi przebiegajacej od srodka
; dluzszej krawedzi do wierzcholka (werteksu) nie bedacego
; poczatkiem, ani koncem dluzszej krawedzi.
;;----
; remove slots -> at first search in edges list, if in another
; edge index is repeated (but not both), calculate unity
; vectors this first and second edge. If they dot prodduct is
; equal 1.0, calculate lenght both edges. Now take vertex
; of shorter edge (not described by shared index) and check
; if its position is between vertices of longer edge. If yes
; divide triangle that contains longer edge, it should be only
; one such triangle (but not always); along edge, that is described
; from middle of longer edge, to vertex that not be begin,nor end
; of longer edge. (I hope, I described algo anough clear.)
 remove_slots:
; in:
;     eax - ptr to edges
;     ebx - ptr to triangles
;     ecx - edges count
;     edx - ptr to vertices (points)
;     esi - triangles count
;     edi - ypsylon -> senitivity margin
;     memory pointed by ebx, must be enough to write new
;     triangles in it.
; out:
;     ecx - new triangles count

     push  ebp
     mov   ebp,esp
     sub   esp,128
 ;    add   ebp,16
 ;    and   ebp,0xfffffff0
         .edges_ptr      equ [ebp-4]
         .triangles_ptr  equ dword[ebp-8]
         .edges_count    equ [ebp-12]
         .vertices_ptr   equ dword[ebp-16]
         .ypsylon        equ dword[ebp-20]
         .edges_viewed   equ dword[ebp-24]
         .rest_edges     equ dword[ebp-28]
         .edge_found     equ dword[ebp-32]
         .first_index    equ dword[ebp-36]  ; index shared by both edges

         .1sec_index     equ dword[ebp-40]  ; second ind. shared by both ed.
         .2sec_index     equ dword[ebp-44]  ; sec. ind. of longer edge
         .ed_1st_len     equ dword[ebp-48]  ; longer edge lenght
         .ed_2cond_len   equ dword[ebp-52]  ; shorter edge lenght
         .third_index    equ dword[ebp-56]  ; "big" triangle 3rd index
         .tri_count      equ dword[ebp-60]
         .offset1        equ dword[ebp-64]
         .tri_counter    equ dword[ebp-68]

     mov   .edges_ptr,eax
     mov   .triangles_ptr,ebx
     mov   .edges_count,ecx
     mov   .vertices_ptr,edx
     mov   .ypsylon,edi
     mov   .tri_count,esi


   ;  int3
   .search:
    ; int3
     mov    esi,eax
  ;   cmp    eax,.edges_ptr
  ;   jne    @f
  ;   add    esi,4     ; proteza
  ; @@:
     mov    .rest_edges,ecx
     sub    .rest_edges,1

     cmp     ecx,1  ;4
     jle     .the_end
    .search_index:
    @@:
      ; search for similar indexes
   ;  int3
     add      esi,4
     movd     xmm0,[esi]
     movd     xmm1,[eax]
     pcmpeqw  xmm0,xmm1
     pmovmskb  edx,xmm0
     and      edx,0x0000000f
     cmp      edx,0011b  ; less significant word equal?
     je       .lsw

     cmp      edx,1100b  ; most significant word equal?
     je       .msw
     sub      .rest_edges,1
     jnz      @b
     add      eax,4

     sub      ecx,1
     jnz      .search


    .lsw:
     mov      edx,[eax]
     movzx    ebx,dx
     mov      .first_index,ebx   ; .first_index -> shared index
     shr      edx,16
     mov      .1sec_index,edx    ; .1sec_index -> index of longer edge
     movzx    ebx,word[esi+2]    ; .2sec_index -> index of shorter edge
     mov      .2sec_index,ebx
     jmp      .calc_uv
    .msw:
     mov      edx,[eax]
     mov      ebx,edx
     shr      ebx,16
     mov      .first_index,ebx
     movzx    edx,dx
     mov      .1sec_index,edx
     movzx    ebx,word[esi]
     mov      .2sec_index,ebx
   ;  int3
    .calc_uv:                    ; calc unit vectors
     mov      edx,.first_index
     mov      ebx,.1sec_index
     mov      edi,.2sec_index
     shl      edx,2
     shl      ebx,2
     shl      edi,2
     lea      edx,[edx*3]
     lea      ebx,[ebx*3]
     lea      edi,[edi*3]
     add      edx,.vertices_ptr
     add      ebx,.vertices_ptr
     add      edi,.vertices_ptr
     movups   xmm1,[edx]
     movups   xmm2,[ebx]
     movups   xmm3,[edi]
     subps    xmm2,xmm1
     subps    xmm3,xmm1
     andps    xmm2,[zero_hgst_dd]
     andps    xmm3,[zero_hgst_dd]

     movaps   xmm4,xmm2    ; xmm4 = xmm2 = first vector
     movaps   xmm5,xmm3    ; xmm5 = xmm3 = second vector
     mulps    xmm2,xmm2
     mulps    xmm3,xmm3
     haddps   xmm2,xmm2
     haddps   xmm3,xmm3
     haddps   xmm2,xmm2
     haddps   xmm3,xmm3
     sqrtps   xmm2,xmm2    ; xmm2 -> lenght of first vector
     sqrtps   xmm3,xmm3    ; xmm3 -> lenght of second vector
     movss    .ed_1st_len,xmm2
     movss    .ed_2cond_len,xmm3
     rcpps    xmm2,xmm2
     rcpps    xmm3,xmm3
     mulps    xmm4,xmm2
     mulps    xmm5,xmm3
  ;   movaps   xmm2,xmm4    ; xmm4 = xmm2 = first unity vector
  ;   movaps   xmm3,xmm5    ; xmm5 = xmm3 = second unity vctor

     mulps    xmm4,xmm5
     haddps   xmm4,xmm4
     haddps   xmm4,xmm4   ; xmm4 - dot product of 1st and 2cond vector
     mov      edx,0.001   ; check if dot product equal 1.0
     mov      ebx,1.0
     andps    xmm4,[abs_mask] ;broadcasted 0x7fffffff  absolute val
     movd     xmm0,edx
     movd     xmm1,ebx
     movd     xmm2,ebx
     subss    xmm1,xmm0
     addss    xmm2,xmm0
     cmpnltss xmm1,xmm4
     cmpnltss xmm2,xmm4
     xorps    xmm1,xmm2
     pmovmskb  edx,xmm1
     and      edx,0x0000000f
     cmp      edx,0x0000000f ; if equal unity vectors are pararell
                             ; and edges collinear
    ; jz       .search_index
     jnz      .end_loop_s_index
     movss    xmm0,.ed_1st_len
     movss    xmm1,.ed_2cond_len
     cmpnltss xmm0,xmm1
     pmovmskb  edx,xmm0
     and      edx,0x0000000f
     cmp      edx,0x0000000f
     jnz      @f                   ; no exchange
     push     .ed_1st_len
     push     .ed_2cond_len
     pop      .ed_1st_len
     pop      .ed_2cond_len
     push     .1sec_index
     push     .2sec_index
     pop      .1sec_index
     pop      .2sec_index
    @@:
     ; now first edge longer than second

     ; search for third index
 ;    mov      edx,.first_index
     push     .tri_count
     pop      .tri_counter
     mov      edi,.triangles_ptr
   @@:
   .search_edge:
     mov      edx,.first_index
     xor      ebx,ebx
     cmp      [edi],dx
     je       .first_found
     add      ebx,2
     cmp      [edi+ebx],dx
     je       .first_found
     add      ebx,2
     cmp      [edi+ebx],dx
     je       .first_found
     add      edi,6
     sub      .tri_counter,1
     jnz      @b
     jmp      .end_loop_s_index

    .first_found:
     mov     .offset1,ebx
     xor     ebx,ebx
     mov     edx,.1sec_index
     cmp     [edi],dx
     je      .second_found
     add     ebx,2
     cmp     [edi+ebx],dx
     je      .second_found
     add     ebx,2
     cmp     [edi+ebx],dx
     je      .second_found
     sub     .tri_counter,1
     jnz     .search_edge              ;.end_loop_search
     jmp     .end_loop_s_index   ;search_edge
    .second_found:
     add     ebx,.offset1
     cmp     ebx,2           ; offset 0 and 2 first&1sec index
     jne     @f
     movzx   edx,word[edi+4]
     jmp     .th_ind_found
    @@:
     cmp     ebx,4           ; offset 0 and 4
     jne     @f
     movzx   edx,word[edi+2]
     jmp     .th_ind_found
    @@:
     movzx   edx,word[edi]   ; offset 2 and 4
   .th_ind_found:   ; 3rd index found
     mov     .third_index,edx
   ;  mov     edx,.third_index
     mov     [edi],dx
     mov     edx,.first_index
     mov     [edi+2],dx
     mov     edx,.1sec_index      ;;;
     mov     [edi],dx

     mov     edi,.tri_count
   ;  add     edi,1
     add     edi,edi
     lea     edi,[edi*3]
     add     edi,.triangles_ptr
     mov     edx,.1sec_index
     mov     [edi],dx
     mov     edx,.third_index
     mov     [edi+2],dx
     mov     edx,.2sec_index
     mov     [edi+4],dx
     add     .tri_count,1
    .end_loop_s_index:
     sub      .rest_edges,1
     jnz      .search_index

    .end_loop_search:
     add      eax,4
     sub      ecx,1
     jnz      .search

   .the_end:
     mov   ecx,.tri_count

     add   esp,128
     pop   ebp
ret
end if




















































































