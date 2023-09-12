; files routines
; asc: read/save, stl: save, ply: save


;======================================================================

;=======================================================================
if 0   ;       not compatible with MeshLab - it was intended to write sth compatible
write_off:

   ; .counter    equ  dword[ebp-4]
    .file_buff  equ  dword[ebp-8]
        push  ebp
        mov   ebp,esp
        sub   esp,8


     mov     eax,[points_count_var]       ;   -
     imul    eax,24                       ;   Calc
     mov     ebx,[triangles_count_var]    ;   aproximate
     shl     eax,5                        ;   size of                ;   asc file
     add     eax,ebx                      ;   buffer.
     add     eax,65536                    ;   -
     malloc  eax
     mov     .file_buff,eax



        fninit
        cld
        mov   edi,eax
        mov   eax,'OFF'   ; header
        stosd
        dec     edi

        mov   ax,0x0a0d
        stosw

        mov    eax,[points_count_var];[triangles_count_var]
        mov    esi,edi
;     in   eax - variable
;          esi - Pointer to ascii string
;   out    esi - desired ascii string
;          edi - end of ascii string  - ptr to memory

        call   itoa              ; unsigned dword integer to ascii procedure
        cld
        dec    edi
        mov    al,' '
        stosb

        mov    eax,[triangles_count_var]
        mov    esi,edi
        call   itoa
        cld
        dec     edi
        mov     al,' '
        stosb
        mov     al,'0'
        stosb

        mov     ax,0x0a0d
        stosw

;=============================================================
;================vertex list parser===========================
;=============================================================

       xor    ecx,ecx
       mov    esi,[points_r_ptr]
     .again_vertex:
       push   ecx
       mov    ecx,3
     @@:
       push   ecx  esi
       mov    ecx,5  ; max digits in fractional part
       cld
   ;    movups   xmm0,[esi]
   ;    mov      eax,2
   ;    cvtsi2ss xmm1,eax
   ;    shufps   xmm1,xmm1,0
   ;    addps    xmm0,xmm1
   ;    movlps   [esi],xmm0
   ;    movhlps  xmm0,xmm0
   ;    movss    [esi+8],xmm0
       call   ftoa
       cld
       pop    esi ecx
       mov    al,' '
       stosb
       add    esi,4
       loop   @b
       dec    edi

       mov    ax,0x0a0d
       stosw
       pop    ecx
       inc    ecx
       cmp    ecx,[points_count_var]
       jne    .again_vertex


           ;=====================================
           ; ==============face list parser======
           ;=====================================
       xor   ecx,ecx
       cld
     .ag_fac:
       push  ecx
       shl   ecx,2
       add   ecx,[triangles_ptr]
       mov   ax,'3 '
       stosw
       mov   ebx,ecx
       mov   ecx,3

    @@:
       push  ebx ecx
       cld

       mov   eax,[ebx]
       mov   esi,edi
       call  itoa
       cld
       dec   edi
       mov   al,' '
       stosb
       pop   ecx ebx
       add   ebx,4
       loop  @b
       dec   edi
       mov   ax,0x0a0d
       stosw
       pop   ecx
       inc   ecx
       cmp   ecx,[triangles_count_var]
       jne   .ag_fac



        ; write file
    sub     edi,.file_buff
    mov     [FileSize],edi

    invoke  CreateFile,off_file_name, GENERIC_WRITE, 0, 0,CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
    mov     [hfile],eax
    invoke  WriteFile,eax,.file_buff,[FileSize], byteswritten, 0
    invoke  CloseHandle,[hfile]

    invoke  VirtualFree, .file_buff , 0,  MEM_RELEASE


    mov  esp,ebp
    pop  ebp
ret

end if
;================================================================
write_stl:

   ; .counter    equ  dword[ebp-4]
    .file_buff  equ  dword[ebp-8]
        push  ebp
        mov   ebp,esp
        sub   esp,8


        mov     ebx,[triangles_count_var]   ;
        imul    ebx,50
        add     ebx,2000
        malloc  ebx
        mov     .file_buff,eax

        mov         edi,eax
        mov         eax,3
        cvtsi2ss    xmm2,eax
        shufps      xmm2,xmm2,0
        cld

        mov         eax,'mac '
        stosd
        add         edi,76

        mov         ecx,[triangles_count_var]
        mov         eax,ecx
        stosd
        mov         ebx,[triangles_normals_ptr]
        mov         esi,[triangles_ptr]

      .lab_off:
        push        ecx
        xchg        esi,ebx
        movsd
        movsd
        movsd
        xchg        esi,ebx
        mov         ecx,3
      .bbb:
        lodsd
        imul        eax,12
        add         eax,[points_r_ptr]
        movups      xmm0,[eax]
        addps       xmm0,xmm2
        movups      [edi],xmm0
        add         edi,12
        loop        .bbb
        add         edi,2
        pop         ecx
        loop        .lab_off


        ; write file
        sub     edi,.file_buff
        mov     ecx,edi
        mov     eax,stl_file_name
        mov     edx,.file_buff
        call    save_fileA
        mfree   .file_buff



        mov    esp,ebp
        pop    ebp
ret
;================================================================
write_ply:

 ;   .pppl        equ  dword[ebp-4]
    .file_buff  equ  dword[ebp-8]
    .tcv        equ  dword[ebp-12]
    .pccv       equ  dword[ebp-16]
        push  ebp
        mov   ebp,esp
        sub   esp,16




       mov     ebx,[triangles_count_var]
       add     edx,[points_count_var]
       mov     .tcv,ebx
       mov     .pccv,edx
       imul    ebx,13
       add     ebx,600
       imul    edx,12
       add     ebx,edx
       malloc  ebx
       mov     .file_buff,eax



       cld
       mov     esi,ply_header
       mov     edi,.file_buff
      @@:
       lodsb
       cmp     al,'#'
       je      @f
       stosb
       jmp     @b
     @@:
       mov     eax,.pccv ;[points_count_var]
       push    esi
       mov     esi,edi
       call    itoa
    ;   mov    esi,edi
       dec     edi
       pop     esi
       cld
     @@:
       lodsb
       cmp     al,'#'
       je      @f
       stosb
       jmp     @b
     @@:
       mov     eax,.tcv  ;[triangles_count_var]
       push    esi
       mov     esi,edi
       call    itoa
       dec     edi
    ;   mov    esi,edi
       pop     esi

       cld
     @@:
       lodsb
       cmp     al,'#'
       je      @f
       stosb
       jmp     @b
     @@:



       mov     esi,[points_r_ptr]
       mov     ecx,.pccv ;[points_count_var]
       lea     ecx,[ecx*3]
       cld
       rep     movsd

       mov     esi,[triangles_ptr]
       mov     ecx,.tcv  ;[triangles_count_var]
       mov     al,3
      @@:
       stosb
       movsd
       movsd
       movsd
       loop    @b

        mov    edx,.file_buff
        sub    edi,edx
        mov    eax,ply_file_name
        mov    ecx,edi
        call   save_fileA
        mfree  .file_buff



    mov  esp,ebp
    pop  ebp
ret
;=================================================================================
write_asc:

    .counter    equ  dword[ebp-4]
    .file_buff  equ  dword[ebp-8]
    .pccv       equ  dword[ebp-12]
    .tccv       equ  dword[ebp-16]


        push  ebp
        mov   ebp,esp
        sub   esp,64
     mov     eax,[points_count_var]      ;   -
     mov     .pccv,eax
     shl     eax,6                       ;   Calc
     mov     ebx,[triangles_count_var]   ;   aproximate
     mov     .tccv,ebx
     shl     ebx,5                       ;   size of
     lea     ebx,[ebx*3]                 ;   asc file
     add     eax,ebx                     ;   buffer.
     add     eax,65536
     malloc  eax  ;   -
     mov     .file_buff,eax

        fninit
        mov   edi,eax  ;.file_buff;asc_file_buffer
        mov   esi,asc_main_header
        cld
      @@:
        lodsb
        cmp   al,1
        jz    @f
        stosb
        jmp   @b
      @@:

        mov   esi,asc_info_header
      @@:
        lodsb
        cmp   al,1
        jz    @f
        stosb
        jmp   @b
     @@:
        push   esi  ; -> position in header info
        mov    eax,.pccv  ;[points_count_var]
        mov    esi,edi
        call   itoa              ; unsigned dword integer to ascii procedure
        pop   esi
        inc   esi
      @@:
        lodsb
        cmp   al,1
        jz    @f
        stosb
        jmp   @b
      @@:
        push  esi
        mov   eax,.tccv   ;[triangles_count_var]
        mov   esi,edi
        call  itoa
        pop   esi
        inc   esi
      @@:
        lodsb
        cmp   al,1
        jz    @f
        stosb
        jmp   @b
      @@:
;=============================================================
;================vertex list parser===========================
;=============================================================

       xor   ecx,ecx
     .again_vertex:
       push  ecx
       mov   esi,asc_one_vertex_formula
     @@:
       lodsb
       cmp   al,1
       jz    @f
       stosb
       jmp   @b
     @@:
       mov   eax,ecx
 ;      push  ecx
       push  esi
       mov   esi,edi
       call  itoa
       pop   esi
;       pop   ecx
       inc   esi
       xor   ebx,ebx
    .next_vertex_coef:
       push  ebx
     @@:
       lodsb
       cmp   al,1
       jz    @f
       stosb
       jmp   @b
     @@:
       push  esi ecx
       lea   esi,[ecx*3]
       shl   esi,2
       add   esi,[points_rotated_ptr]
       add   esi,ebx
       mov   ecx,7
       call  ftoa

       pop   ecx esi
       pop   ebx
       add   ebx,4
       cmp   ebx,12
       jnz   .next_vertex_coef
     @@:
       lodsb
       cmp   al,1
       jz    @f
       stosb
       jmp   @b
     @@:
       pop   ecx
       inc   ecx
       cmp   ecx,.pccv  ;[points_count_var]
       jnz   .again_vertex



       mov  esi,asc_face_list_header
      @@:
        lodsb
        cmp   al,1      ; all face header
        jz    @f
        stosb
        jmp   @b
      @@:
           ;=====================================
           ; ==============face list parser======
           ;=====================================
       xor   ecx,ecx
     .again_face:
       push  ecx
       mov   .counter,ecx
       mov   esi,asc_one_face_formula
     @@:
       lodsb
       cmp   al,1
       jz    @f
       stosb
       jmp   @b
     @@:
       mov   eax,ecx
       push  esi
       mov   esi,edi
       call  itoa
       pop   esi
       inc   esi
     @@:
       lodsb
       cmp   al,1
       jz    @f
       stosb
       jmp   @b
     @@:

       xor    ebx,ebx
      .next_face_index:
        push   ebx
        mov    ecx,.counter
        lea    ecx,[ecx*3]
        shl    ecx,2
        mov    eax,[triangles_ptr]
        add    eax,ecx
        mov    eax,dword[eax+ebx]
        push   esi
        mov    esi,edi
        call   itoa
        pop    esi
       @@:
        lodsb
        cmp   al,1
        jz    @f
        stosb
        jmp   @b
      @@:
        pop    ebx
        add    ebx,4
        cmp    ebx,12
        jnz    .next_face_index

        pop    ecx
        inc    ecx
        cmp    ecx,.tccv   ;[triangles_count_var]
        jnz    .again_face

          ; write file
        sub     edi,.file_buff
        mov     ecx,edi
        mov     eax,asc_file_name
        mov     edx,.file_buff
        call    save_fileA

        mfree   .file_buff



    mov  esp,ebp
    pop  ebp
ret





