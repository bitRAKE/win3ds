

macro calc_reflected_ray a,b,c
;in:
;a -   normal vector
;b -   light vector
;out:
;c -   reflected ray
{
  movaps   c,a
  andps    c,[zero_hgst_dd]
  mulps    c,b
  haddps   c,c
  haddps   c,c
  mulps    c,a
  mulps    c,[the_two]
  subps    c,b
}

macro calc_refracted_ray n,l,cn,d,t,f
;in:
;n  -	 Normal vector - unit vector of surface
;l  -	 Light vector  - unit light vect
;cn -	 broadCasted N - transparency factor
;d  -	 Dot pr <n,l>
;t  -	 Tmp
;out:
;f  -	 reFracted ray
{
  movaps t,n
  movaps f,[the_one]
  mulps  t,t
  subps  f,t
  movaps t,cn
  mulps  t,cn
  mulps  f,t
  movaps t,[the_one]
  subps  t,f
  sqrtps t,t
  movaps f,d
  mulps  f,cn
  addps  t,f
  mulps  t,n
  movaps f,cn
  mulps  f,l
  subps  f,t
}

;============================================================




Bputpixel:   ; Next Mesh edit
; in: eax - x + y shl 16
;     cl  - markup
;     esi - color 0x00rrggbb

  mov	  ebx,(BYRES-5) shl 16 +BXRES-5
  movd	  xmm0,ebx
  mov	  ebx,5 shl 16 +5
  movd	  xmm1,ebx
  movd	  xmm2,eax
  pmaxsw  xmm2,xmm1
  pminsw  xmm2,xmm0

  movd	 eax,xmm2
  mov	 edx,BXRES
  movzx  ebx,ax
  shr	 eax,16
  mul	 edx
  add	 eax,ebx
  shl	 eax,2
  add	 eax,Bbuffer

  mov	  edi,eax	       ; draw line handle
  and	  esi,0x00ffffff
  mov	  al,cl 	       ; cl -> crucial point number
  shl	  eax,24
  or	  eax,esi
  movd	  xmm0,eax
  pshufd  xmm0,xmm0,0
  mov	  eax,BXRES * 4
  mov	  ebx,16
  sub	  edi,2*BXRES*4+20

  mov	  ecx,5
 @@:
  movdqu  [edi],xmm0
  movd	  [edi+ebx],xmm0
  add	  edi,eax
  loop	  @b


ret
;============================================================

NextMdraw_all:	;   Next Mesh edit

;in  eax - dword value to fill,
;    ecx - area size in dwords
;    edi - mem adress
;    addres must be aligned
     
     mov   ecx,BXRES * BYRES
     mov   eax,0xff1f1f1f
     mov   edi,Bbuffer
     cld
     rep   stosd

     mov     eax,[NextMxadd]  ;xmm0
     mov     cl,1
     mov     esi,0x0000ffff
     call    Bputpixel	; write bar on Bbuffer area
     mov     ax,[NextMzadd]
     shl     eax,16
     mov     ax,5
     mov     cl,2
     mov     esi,0x00ff00ff
     call    Bputpixel	; write bar on Bbuffer area
     mov     ax,[NextScale]
     shl     eax,16
     mov     ax,BXRES - 10
     mov     cl,3
     mov     esi,0x00ffff00
     call    Bputpixel	; write bar on Bbuffer area
     mov     eax,[NextRotat]
 ;    sub     eax,10 shl 16 + 10
     mov     cl,4
     mov     esi,0x00ff0f0f
     call    Bputpixel	; write bar on Bbuffer area
     mov     eax,[NextScaleXY]
   ;  sub     eax,10 shl 16 + 10
     mov     cl,6
     mov     esi,0x0000ff00
     call    Bputpixel	; write bar on Bbuffer area
     mov     eax,[NextBend]
   ;  sub     eax,10 shl 16 + 10
     mov     cl,5
     mov     esi,0x00ffffff
     call    Bputpixel	; write bar on Bbuffer area

ret



;------------------------------------------------------------------------
write_info:   ; Display unique edges, vertices, faces count, colided edges
	      ; and individual chunks info.
    push ebp
    mov  ebp,esp
    sub  esp,100

    .str_ed   equ  [ebp-100]
;    .str_vert equ  [ebp-100]

    xor    eax,eax	    ; clear draw buffer
    mov    edi,info_screen
    mov    ecx,INFOX * INFOY
    rep    stosd

    mov    eax,5 shl 16 + 2
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    mov    esi,uniq_ed
    mov    edi,info_screen
    call   write_text

; unsigned dword integer to ascii procedure
;     in   eax - variable
;	   esi - Pointer to ascii string
;   out    esi - desired ascii string
;	   edi - end of ascii string  - ptr to memory

    mov    eax,[edges_count]
    lea    esi,.str_ed
    call   itoa
    mov    byte[edi+1],0

;   eax - x * 65536 + y -> where to display
;   ebx - pointer to character table
;   ecx - size x * 65536 + size y -> size of scr buffer
;   esi - pointer to ASCIIZ string to display
;   edi - pointer to scr buffer

    mov    eax,5 shl 16 + 19
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    lea    esi,.str_ed
    mov    edi,info_screen
    call   write_text


    mov    eax,5 shl 16 + 36
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    mov    esi,faces
    mov    edi,info_screen
    call   write_text

    mov    eax,[triangles_count_var]
    lea    esi,.str_ed
    call   itoa
    mov    byte[edi+1],0

    mov    eax,5 shl 16 + 36 + 17
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    lea    esi,.str_ed
    mov    edi,info_screen
    call   write_text

    mov    eax,5 shl 16 + 36 + 17*2
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    mov    esi,vertices
    mov    edi,info_screen
    call   write_text

    mov    eax,[points_count_var]
    lea    esi,.str_ed
    call   itoa
    mov    byte[edi+1],0

    mov    eax,5 shl 16 + 36 + 3*17
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    lea    esi,.str_ed
    mov    edi,info_screen
    call   write_text

    cmp    [edges_intersect_ptr],0
    je	   @f

    mov    eax,5 shl 16 + 36 + 17*4
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    mov    esi,edges_inter
    mov    edi,info_screen
    call   write_text

    mov    eax,[edges_coll_count]  ; edges collided count
    lea    esi,.str_ed
    call   itoa
    mov    byte[edi+1],0

    mov    eax,5 shl 16 + 36 + 17*5
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    lea    esi,.str_ed
    mov    edi,info_screen
    call   write_text
  @@:

    cmp    [chunks_ptr],0
    je	   @f
    cmp    [chunks_count],0
    je	   @f

    mov    eax,200 shl 16 + 17*0
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    mov    esi,chunks_info
    mov    edi,info_screen
    call   write_text

    mov    eax,[chunks_count]  ; edges collided count
    lea    esi,.str_ed
    call   itoa
    mov    byte[edi+1],0

    mov    eax,200 shl 16 + 18
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    lea    esi,.str_ed
    mov    edi,info_screen
    call   write_text
  @@:
  .in_vrr:

    cmp    [inner_vert_ptr],0
    je	   @f

    mov    eax,200 shl 16 + 17*2
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    mov    esi,in_vert_info
    mov    edi,info_screen
    call   write_text

    mov    eax,[inner_vert_number] ; edges collided count
    lea    esi,.str_ed
    call   itoa
    mov    byte[edi+1],0

    mov    eax,200 shl 16 + 17*3
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    lea    esi,.str_ed
    mov    edi,info_screen
    call   write_text
  @@:
    or	    eax,-1
    cmp    [curr_chunk],eax
    je	   @f
    mov    eax,200 shl 16 + 17*4
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    mov    esi, curr_chunk_info
    mov    edi,info_screen
    call   write_text

    mov    eax,[curr_chunk] ; edges collided count
    lea    esi,.str_ed
    call   itoa
    mov    byte[edi+1],0

    mov    eax,200 shl 16 + 17*5
    mov    ebx,font_table + 62
    mov    ecx,INFOX shl 16 + INFOY
    lea    esi,.str_ed
    mov    edi,info_screen
    call   write_text
  @@:

    call   NextMdraw_all

    movzx  eax,[xres_var]
    mov    ebx,MYPRES
    add    ebx,2
    invoke StretchDIBits,[hdc],eax,ebx,INFOX,INFOY,0,0,INFOX,INFOY,info_screen,Ibmi,0,SRCCOPY

    mov  esp,ebp
    pop  ebp
ret

;======================================================
normalize_plane_equation:

  movups  xmm0,[plane_equation]    ;normalize
  movaps  xmm1,xmm0
  andps   xmm0,[zero_hgst_dd]
  mulps   xmm0,xmm0
  haddps  xmm0,xmm0
  haddps  xmm0,xmm0
  rsqrtps xmm0,xmm0
  mulps   xmm1,xmm0	; xmm1 - normalized plane equat.
  movups  [plane_equation],xmm1
ret


;===========================================================
norm_aligned_lv:     ; normalise aligned light vectors
;  in edi -> lights_ptr
;     ecx -> lights count
    @@:
     movaps  xmm0,[edi]
     movaps  xmm1,[edi]
     mulps   xmm1,xmm1
     andps   xmm0,[zero_hgst_dd]
     haddps  xmm1,xmm1
     haddps  xmm1,xmm1
     rsqrtps xmm1,xmm1
     mulps   xmm0,xmm1
     movaps  [edi],xmm0
     add     edi,64
     loop    @b
ret
