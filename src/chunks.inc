sort_chunks:
   ; sort chunks, sort triangles, triangles normal vectors

   push   ebp
   mov	  ebp,esp

   .ptr1  equ [ebp-4]
   .ptr2  equ [ebp-8]
   .ptr3  equ [ebp-12]
   .i12   equ [ebp-16]
   .cnt   equ dword[ebp-20]
   .chunks_struct equ dword [ebp-24]
   .init	  equ [ebp-28]
   .ptr4	  equ [ebp-32]
   .cur_cnt	  equ [ebp-36]
   .new_points	  equ [ebp-40]
   .cur_tri	  equ [ebp-44]
   .cur_t	  equ [ebp-48]
   .uniq	  equ [ebp-52]
   .last_in_t	  equ [ebp-56]
   .biggest	  equ [ebp-60]
   .chunks_structEx equ [ebp-64]
   .was_used	    equ [ebp-68]
   .cnt 	    equ [ebp-72]
   .points_r	    equ [ebp-76]


    pushad
    call     remove_dead_tri
    popad

;    cmp      [chunks_count],1
;    je       .end


    mov      ebx,[triangles_count_var]
    shl      ebx,2
    lea      ebx,[ebx*3]
    add      ebx,2000

    invoke   VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    or	     eax,eax
    jnz      @f
    invoke   MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
    push     eax

    invoke   VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
    or	     eax,eax
    jnz      @f
    invoke   MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
    push     eax

    push     eax

    push     dword 12
    sub      esp,80
    push     [points_r_ptr]
    pop      dword .points_r

    mov    esi,[chunks_ptr]
    mov    edi,.ptr1
    xor    ecx,ecx
    cld
  @@:
	     ;make pivot table
    lodsw
    movzx  eax,ax
    stosd
    mov    eax,ecx
    stosd
    inc    ecx	; tri no
    cmp    ecx,[triangles_count_var]
    jnz    @b

    mov      esi,.ptr1
    mov      edi,.ptr2
    mov      ecx,[triangles_count_var]
    call     sort_hybrid1



    mov      esi,.ptr1
    mov      edi,.ptr2
    mov      ebx,[chunks_ptr]
    mov      ecx,[triangles_count_var]
    cld
   @@:
    lodsd
    mov      [ebx],ax	      ; renew chunks, triangles lists
    lodsd
    imul     eax,.i12
    add      eax,[triangles_ptr]
    movdqu   xmm0,[eax]
    movhlps  xmm1,xmm0
    movq     [edi],xmm0
    movd     [edi+8],xmm1
    add      ebx,2
    add      edi,12
    loop     @b



    mov      esi,.ptr1		      ; renew tri normals list
    mov      edi,[triangles_ptr]
    mov      ebx,[triangles_normals_ptr]
    mov      ecx,[triangles_count_var]
    cld
   @@:
    lodsd
    lodsd
    imul     eax,.i12
    add      eax,ebx
    movdqu   xmm0,[eax]
    movhlps  xmm1,xmm0
    movq     [edi],xmm0
    movd     [edi+8],xmm1
    add      edi,.i12
    loop     @b

   ; do chunks struct, renew points, triangles list, so -
   ; -	vert indexes/indices in tri list and rearange vertices list,
   ; sort according to every chunk..   not yet!!

   or	  eax,-1
   mov	  .chunks_struct,eax
   mov	  ebx,[chunks_count]
   cmp	  ebx,1
   je	  .end

   shl	  ebx,2
   add	  ebx,200
   malloc ebx
   mov	  .chunks_struct,eax

   shl	  ebx,4
   malloc ebx
   mov	  .chunks_structEx,eax	   ; max, min, avg vertices
				   ; in chunk

   mov	  ebx,[points_count_var]
   add	  ebx,300
   malloc ebx
   mov	  .was_used,eax


   mov	  edi,eax
   xor	  eax,eax
   mov	  ecx,ebx
   sub	  ecx,3
   shr	  ecx,2
   rep	  stosd


   mov	  edi,.chunks_struct	   ; make chunks stuct
   mov	  esi,[chunks_ptr]	   ; every dword - triangles count in chunk
   mov	  ecx,[triangles_count_var]
   mov	  edx,.ptr2  ;[triangles_ptr]

   cld
   lodsw
   inc	  dword[edi]
   dec	  ecx
   jecxz  .lab2
   mov	  bx,ax
   xorps  xmm0,xmm0
   xorps  xmm1,xmm1
   movss  .cnt,xmm0

 .lab1:
   lodsw
   cmp	  bx,ax
   jne	  .nx_1
   inc	  dword [edi]
   push   eax
   push   ebx
   push   ecx
   mov	  ecx,3
  .tri_lab:
   mov	  eax,[edx]
   mov	  ebx,eax
   add	  ebx,.was_used
   cmp	  byte [ebx],0
   jne	  .f_1
   mov	  byte [ebx],1
   shl	  eax,2  ;
   lea	  eax,[eax*3]  ;[i12]
   add	  eax,.points_r
   movups xmm1,[eax]
   maxps  xmm0,xmm1
   minps  xmm2,xmm1
  .f_1:
   add	  edx,4
   loop   .tri_lab

   pop	  ecx
   pop	  ebx
   pop	  eax
   loop   .lab1


   jecxz  .lab2
 .nx_1:
   push    edx
   mov	   edx,.cnt
   shl	   edx,6
   add	   edx,.chunks_structEx
 ;  int3
   movups  [edx],xmm0  ; max
   movups  [edx+12],xmm2 ; min
   subps   xmm0,xmm2
   mulps   xmm0,[f05x3]
   addps   xmm0,xmm2
   movups  [edx+24],xmm0
   pop	   edx
   xorps   xmm0,xmm0
   xorps   xmm2,xmm2
   add	   edi,4
   inc	   dword .cnt
   xchg    ebx,eax
   loop    .lab1

  .lab2:

     mov	eax,[chunks_count]
     cmp	eax,1
     je 	.end

     mov	esi,.chunks_struct
     mov	edi,esi
     add	esi,4
     mov	ecx,eax  ;[chunks_count]

     inc	ecx
   ;  rep	 movsd



   .end:
   invoke  VirtualFree , .was_used   ,0 , MEM_RELEASE
   invoke  VirtualFree ,[triangles_normals_ptr],0 , MEM_RELEASE
   invoke  VirtualFree ,.ptr1,0 , MEM_RELEASE

  ; invoke  VirtualFree ,[points_r_ptr],0 , MEM_RELEASE
   push   .chunks_struct
   pop	  [chunks_desc_ptr]
   push   dword .chunks_structEx
   pop	  [chunk_descEx_ptr]

   push    [triangles_ptr]
   pop	   [triangles_normals_ptr]

   push    dword .ptr2
   pop	   [triangles_ptr]


   mov	   esp,ebp
   pop	   ebp

ret
;================================================================================

delete_chunk:
; in eax - chunks No to delete
; Need perform remove dead triangles and remove
; unused vertices at the end of process.
  mov	 esi,[chunks_ptr]
  mov	 ecx,[triangles_count_var]
  mov	 edi,[triangles_ptr]
  pxor	 xmm0,xmm0
  mov	 bx,ax
  cld
 .nxx:
  lodsw
  cmp	 bx,ax
  jne	 @f
  movq	 [edi],xmm0
  movd	 [edi+8],xmm0
 @@:
  add	 edi,12
  loop	 .nxx
ret

;============================================================

invert_normals_ch:
; invert sense of normal vectors of selected chunk;
; in eax - index number of selected chunk

  mov	 esi,[chunks_ptr]
  mov	 ecx,[triangles_count_var]
  mov	 edi,[triangles_ptr]
  mov	 bx,ax
  cld
 .nxx:
  lodsw
  cmp	 bx,ax
  jne	 @f
  movq	 xmm0,[edi]
  pshufd xmm0,xmm0,11100001b
  movq	 [edi],xmm0
 @@:
  add	 edi,12
  loop	 .nxx
ret


;=========================================================================
detect_chunks:
; make pivot table, sort, remove unused vertices, find chunks...
; in  - some global variables and
;   eax = 0 or 1 - export or non export some lists
;   ebx = 0x33333333  -> make only pivot table
; out:

; if eax = 0
;      ebx - chunks list ptr
;      ecx - chunks number
; if eax = 1 above and -
;      esi - tri_ch    ; vertices with triangles list
;      edi - t_ptr     ; pointers to tri_ch list

    push ebp
    mov  ebp,esp
    sub  esp,68


   .tri_ch	   equ	dword[ebp-4]	; tri chunks list ptr
   .chunks	   equ	dword[ebp-8]	; chunks ptreach tri chunk No. as word
   .endt	   equ	dword[ebp-12]	;
   .t_ptr	   equ	dword[ebp-16]	; pointers list
   .tri_ch1	   equ	dword[ebp-20]	;
   .up		   equ	dword[ebp-24]	; upload ptr
   .chmr	   equ	dword[ebp-28]	; bit mark list if tri stored
   .str 	   equ	dword[ebp-32]	; store ptr
   .ltch1	   equ	dword[ebp-36]	; end of tri_ch1 ptr
   .ch_cnt	   equ	dword[ebp-40]
   .cntt	   equ	dword[ebp-44]
   .cc		   equ	dword[ebp-48]
   .lsparam	   equ	dword[ebp-52]
   .fix_mark	   equ	dword[ebp-56]
   .endVptr	   equ	dword[ebp-60]
   .pivot	   equ	dword[ebp-64]
   .old_esp	   equ	dword[ebp-68]


    mov     .lsparam,eax
    mov     .pivot,ebx
    call    remove_dead_tri

    mov     .fix_mark,0

if 1

   ;  push    [points_count_var]
     mov     eax,[triangles_ptr]
     mov     ebx,[points_r_ptr]
     mov     ecx,[triangles_count_var]
     mov     edx,[points_count_var]
     call    remove_unused_vertices
     mov     [points_count_var],ecx
    ; pop     ebx
   ;  cmp     ebx,ecx
   ;  jne     .ag
end if

   prompt  prompt_det_chunks1 ; macro

   mov	   ebx,[triangles_count_var]
   shl	   ebx,3
   lea	   ebx,[ebx*3]	  ; 8 * 3 - 24 bytes ?
   add	   ebx,65536
   invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or	   eax,eax
   jnz	   @f
   invoke  MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov	   .tri_ch,eax


   mov	   ebx,[triangles_count_var]
   lea	   ebx,[ebx*3]
   shl	   ebx,3
   add	   ebx,65536
   invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or	   eax,eax
   jnz	   @f
   invoke  MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov	   .tri_ch1,eax



   mov	   ebx,[triangles_count_var]
   shl	   ebx,2
   add	   ebx,30
   invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or	   eax,eax
   jnz	   @f
   invoke  MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov	   .t_ptr,eax

   cmp	  .pivot,0x33333333
   je	  .no_a

   mov	   ebx,[triangles_count_var]
   shl	   ebx,1
   add	   ebx,20
   invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or	   eax,eax
   jnz	   @f
   invoke  MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov	   .chunks,eax	   ; each tri chunk No. as word

   mov	   ebx,[triangles_count_var]
   shr	   ebx,3
   add	   ebx,20
   invoke  VirtualAlloc,NULL,ebx,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
   or	   eax,eax
   jnz	   @f
   invoke  MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  @@:
   mov	   .chmr,eax	 ; chunks mark if bit is set - tri was used





; .ag: ; again
;   mov     .fix_mark,0
 .ag:

   call    remove_dead_tri




   mov	   edi,.chmr
   pxor    xmm0,xmm0
   mov	   ecx,[triangles_count_var]
   shr	   ecx,7
   inc	   ecx
 @@:
   movdqa  [edi],xmm0
   add	   edi,16
   loop    @b

 .no_a:


   mov	  eax,[points_count_var]
   imul   eax,[i12]
   add	  eax,[points_r_ptr]
   mov	  .endVptr,eax

; make pivot table

   mov	     edi,.tri_ch
   mov	     esi,[triangles_ptr]
   xor	     ecx,ecx
  @@:
   movd      xmm1,ecx
   movq      xmm0,[esi]
   pshufd    xmm1,xmm1,0
   movd      xmm2,[esi+8]
   punpckldq xmm0,xmm1
   punpckldq xmm2,xmm1
   movdqu   [edi],xmm0
   movq     [edi+16],xmm2
   add	     esi,12
   add	     edi,24
   inc	     ecx
   cmp	     ecx,[triangles_count_var]
   jnz	     @b

; qsort


   mov	    esi,.tri_ch
   mov	    edi,.tri_ch1
   mov	    ecx,[triangles_count_var]
   lea	    ecx,[ecx*3]
   call     sort_hybrid1

   mov	     esi,.tri_ch
   mov	     edi,esi
;   sub       edi,2;  ??
if 0

     push    [points_count_var]
     mov     eax,[triangles_ptr]
     mov     ebx,[points_r_ptr]
     mov     ecx,[triangles_count_var]
     mov     edx,[points_count_var]
     call    remove_unused_vertices
     mov     [points_count_var],ecx
     pop     ebx
   ;  cmp     ebx,ecx
   ;  jne     .ag
end if


   mov	  ecx,[triangles_count_var]
   lea	  ecx,[ecx*3]

   mov	  esi,ecx
   shl	  esi,3
   add	  esi,.tri_ch
   mov	 .endt,esi

;check if remove unused vert must be done
  mov	 esi,.tri_ch
  cld
 .ptC:
  lodsd
    ; esi - vert index
  add	  esi,4
; .ptCff:
  cmp	  esi,.endt
  jae	  .dnC
  cmp	 eax,[esi]
  je	 .ptC
  lea	 ebx,[eax+1]
  cmp	 ebx,[esi]
  je	 .ptC
       ; check done


 .movt:


  push	  esi
  movd	  xmm7,ebx	; vert index + 1
  mov	  edi,[esi]	; edi - ver index
  sub	  edi,ebx
  movd	  xmm6,edi

 @@:
  cmp	  esi,.endt
  jnb	  @f
  sub	  [esi],edi    ; fix .tri_ch pivot table list
  add	  esi,8
  jmp	  @b

 @@:


  ;shrink vert
  lea	  ebx,[ebx*3]
  shl	  ebx,2
  add	  ebx,[points_r_ptr]
  imul	  edi,[i12]
  add	  edi,ebx

  cmp	  edi,.endVptr		 ; fix points_r  list
  ja	  .dnV
 @@:
  movq	  xmm0,[edi]
  movd	  xmm1,[edi+8]
  movq	  [ebx],xmm0
  movd	  [ebx+8],xmm1
  add	  edi,12
  add	  ebx,12
  cmp	  edi,.endVptr		 ; fix point_r	list
  jna	  @b

 .dnV:

; recalc tri  all indices above ebx - sub edi
;  push   ecx

  mov	 esi,[triangles_ptr]
  mov	 ecx,[triangles_count_var]
  lea	 ecx,[ecx*3]
  movd	 edi,xmm6
  movd	 ebx,xmm7
 .agT:
  cmp	 [esi],ebx  ; eax
  jb	 @f
  sub	 [esi],edi
 @@:
  add	esi,4
  loop	.agT


  pop	 esi

  sub	 [points_count_var],edi


  jmp	.ptC  ;ff	    ; again check sth found


 .dnC:	    ; check done


   prompt  prompt_det_chunks ; sec stage

 .do_ch:

;make t_ptr  - table with pointers/adresses

  mov	 ecx,[points_count_var]
  mov	 esi,.tri_ch
  mov	 edi,.t_ptr
  mov	 ebx,ecx

  mov	 [edi],esi
  add	 edi,4
  dec	 ecx
  jz	 .dn
 .pt:
  mov	 eax,[esi]	  ; [esi]   - vert ind
  add	 esi,8
  cmp	 eax,[esi]	  ; [esi+4] - tri ind
  je	 @f
  mov	 [edi],esi
  add	 edi,4
  dec	 ecx
  jz	 .dn
 @@:
  cmp	esi,.endt
  jb	.pt

 .dn:

  cmp	 .pivot,0x33333333
  je	 .end2_piv




   ; each dword position in .t_ptr list - adress of corresponding
   ; triangles indexes, each triangles from such index contains this vertice

  ; search for chunks
	mov	eax,[triangles_count_var]
	mov	.cntt,eax   ; temp help cnt
	xor	ecx,ecx
	mov	.cc,ecx
	mov	esi,[triangles_ptr]
	mov	edi,.tri_ch1
	imul	eax,[i12]
	shl	eax,3
	add	eax,edi
	mov	.ltch1,eax    ; last

	mov	.up,esi
	mov	.str,edi
    .lb1:

     ;	 mov	 edi,.str  ;	       ; nx chunk
	cmp	edi,.ltch1
	jnb	.endl	       ;nb
	mov	.str,edi
	mov	eax,.cc
	mov	edx,.cc
	inc	.cc
	cmp	edx,[triangles_count_var]
	jz	.endl
	shr	eax,3
	and	edx,111b
	add	eax,.chmr

	xor	ebx,ebx
	bt	[eax],edx	    ; mark
	jc	@f		    ; tri was stored
	inc	ecx
	or	ebx,1b
	mov	esi,.up
	movdqu	xmm0,[esi]
	movdqu	[edi],xmm0
	add	.str,12
      @@:
	add	.up,12
	or	ebx,ebx
	jz	.lb1

    .lb2:
	mov	eax,[edi]
	mov	edx,[edi] ; edx - vert ind
	shl	eax,2
	add	eax,.t_ptr
	mov	eax,[eax]	    ; [eax] -	t ptr
	or	eax,eax
	jz	.endl
    .nxt:

	mov	esi,[eax+4]
	mov	ebx,[eax+4]
	shr	esi,3
	and	ebx,111b
	add	esi,.chmr
	bts	[esi],ebx	    ; mark
	jc	@f		    ; tri was stored
	dec	.cntt
	je	.endl
	mov	esi,[eax+4]	    ; [eax+4] - tri ind
	add	esi,esi
	add	esi,.chunks
	mov	[esi],cx
	mov	esi,[eax+4]

	imul	esi,[i12]
	add	esi,[triangles_ptr]
	movups	xmm0,[esi]
	mov	esi,.str
	movups	[esi],xmm0
	add	.str,12
      @@:
	add	eax,8
	cmp	edx,[eax]
	je	.nxt
	add	edi,4

	cmp	edi,.str
	jne	.lb2
	jmp	.lb1

    .endl:

	mov	.ch_cnt,ecx


 .end:
   cmp	   .lsparam,1
   je	   @f
   invoke  VirtualFree ,.t_ptr,0 , MEM_RELEASE
   invoke  VirtualFree ,.tri_ch,0 , MEM_RELEASE
 @@:
   invoke  VirtualFree ,.chmr,0 , MEM_RELEASE
   mov	  ebx,.chunks
  .end2_piv:
   invoke  VirtualFree, .tri_ch1,0 , MEM_RELEASE

   cmp	  .pivot,0x33333333

   or	  eax,-1
   cmovne ebx,.chunks
   cmovne ecx,.ch_cnt
   cmove  ebx,eax
   cmove  ecx,eax


   mov	  esi,.tri_ch
   mov	  edi,.t_ptr

   cls	  ; macro

   mov	  esp,ebp
   pop	  ebp
ret

;--------------------------------------------------------------------------
