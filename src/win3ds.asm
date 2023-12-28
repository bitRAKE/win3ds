;; Ave Cruce Salus Mea
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; program  : Win3ds39 - 3d files viewer and manipulator                     ;;
;;                                                                           ;;
;; compiler : flat assembler                                                 ;;
;; author:    Maciej Guba aka macgub                                         ;;
;; web      : http://macgub.co.pl - if this site not works, search the web   ;;
;;            for keyword 'macgub'.                                          ;;
;; email    : macgub@macgub.co.pl                                            ;;
;;                                                                           ;;
;; This application don't uses any particular 3d graphic library.            ;;
;; Written from scratch in pure assembler. Thanks to all, who was            ;;
;; helping me to do it.                                                      ;;
;;                                                                           ;;
;; Especially:                                                               ;;
;; Jan Pawel II, Tomasz Grysztar, Madis Kalme, Mikolaj Feliks, Lostcauz,     ;;
;; Brian Paul, Reverend, Pablo Reda, MHajduk, Ica, James Foley,              ;;
;; Andries van Dam, Steven Feiner, John Hughes, Richard Phillips,            ;;
;; tthsqe, J. Burkardt, Morgan McGuire, Pierre Bezier, Przemyslaw Kiciak     ;;
;; and many others...                                                        ;;
;;                                                                           ;;
;; Program needs SSE4 extension, in full mode.                               ;;
;; When only SEE3 is present some functions are disabled.                    ;;
;; To achive SEE2 version uncomment line 59.                                 ;;
;; See readme.txt file to read some user interface description.              ;;
;; Coding style is rather ugly. I will clean it                              ;;
;;                                                                           ;;
;;       General note about implemented operations. - Some of it may run     ;;
;;       teribly slow aspecially on 'large' objects. Maybye some tests on    ;;
;;       low detail objects may prevent your speed disapointing.             ;;
;;       Note that even operations on small objects may be slow, bacause     ;;
;;       way of sloving problems.                                            ;;
;;       Its 32 bit app, so object above ~10 000 000 vertices/faces may      ;;
;;       be to big for 4GB RAM limit - some operations alloc temporaly       ;;
;;       many memory, because using mem greedy pivot lists to speed up       ;;
;;       calculations. Many operation cannot be launched  parallel           ;;
;;       in the same time (ex. editing).                                     ;;
;;                                                                           ;;
;;       First hint to user is - hit space to switch between rendering       ;;
;;       models..                                                            ;;
;;                                                                           ;;
;;       Second hint to user is - be patient after pressing button -         ;;
;;        - give chance to finish operation you select..                     ;;
;;                                                                           ;;
;;       After run program shows dialog to open file.                        ;;
;;       Choose file in 3ds or asc format and ...admire. ;)                  ;;
;;                                                                           ;;
;;                                                                           ;;
;;                                                                           ;;
;;                                 "No work is ever complete,                ;;
;;                                  and this one is no exception."           ;;
;;                                                   Pierre Bezier           ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
format PE GUI 4.0
entry start
sse4 = 0
sse3 = 1
Ext = sse3                   ; I switch off some sse4 lines of code
;include 'sse2.inc'          ; uncomment to achive sse2 version
;include 'sse3.inc'
include './include/win32a.inc'
include 'macr.inc'


;   struct ED_PATCH
;    .derives_x_start: dw ?   ; bezier patch edition
;    .derives_y_start  dw ?
;    .derives_x_end:   dw ?
;    .derives_y_end    dw ?
;    .derive_no        dw ?   ; number
;    .derive_on        db ?   ; 0 - off, 1 - on
;   ends



BXRES           = 400    ; choose window size of next edit area
BYRES           = 400
MXRES           = 400    ; menu window size
MYRES           = 450
TEX_X           = 512    ; texture size
TEX_Y           = 512
TEXTURE_SIZE    = (TEX_X * TEX_Y)-1
TEX_X_3D        = 32
TEXTURE_3D_SIZE = (32 * 32 * 32)-1
TEX_SHIFT       = 9
TEX_3D_SHIFT    = 5
NEXT_CURV_NUMB  = 80   ; must be divisable by 4
                       ; next cuve allow bend operation on /next part/
FONT_FIX        = 170  ; decreased  size of menu
ROUND           equ 8
PROMPTX         = 500
PROMPTY         = 30
INFOX           = MXRES
INFOY           = 140
WM_FINISH       = WM_USER+100h
IN_CNST         = INFOY  + BYRES ;  + MYRES

; some intial macros - just blocks of instructions..
macro stretch_menu
{
    pushad
    pop_abi_regs
    movzx    eax,[xres_var]
    mov      ebx,menu_screen
    mov      ecx,MYRES + IN_CNST
    movzx    edx,[yres_var]
    cmp      ecx,edx
    cmova    ecx,edx
    invoke   StretchDIBits,[hdc],eax,0,MXRES,ecx,0,0,MXRES,ecx,ebx,Mbmi,0,SRCCOPY
    push_abi_regs
    popad
}

macro clrscr
{
     pushad
     pop_abi_regs
     movzx     eax,[whole_xres]
     movzx     ebx,[whole_yres]
     invoke    StretchDIBits,[hdc],0,0,eax,ebx,0,0,2,2,fakebitmap,Wbmi,0,SRCCOPY
     push_abi_regs
     popad

}

macro do_size_vars
{
;    eax - x
;    edx - y
     and     eax,0xfffffffc
     mov     [whole_xres],ax
     sub     eax,MXRES ;+MXPRES+10    ; place for menu and bezier curves area
     and     eax,-4       ; motion blur need that
     mov     ebx,eax
     mov     [xres_var],ax
     shr     eax,1
     mov     [xxaddi],eax
 ;   mov     [tex_x_div2],eax
 ;   mov     [tex_y_div2],eax


     and     edx,0xfffffffc
     mov     [whole_yres],dx
     sub     edx,70
     and     edx,-4
     mov     [yres_var],dx
     mov     ecx,edx
     shr     ecx,1
     mov     [yyaddi],ecx

     movzx    eax,[xres_var]
     movzx    ebx,[yres_var]
     sub      eax,6
     sub      ebx,6

     mov      edi,max_work_x
     mov      [edi],ax
     mov      [edi+2],bx
     cvtdq2ps xmm0,[xxaddi]
     movaps   [xxaddf],xmm0
     dec      eax
     dec      ebx
;     mov      edi,tri_area_x2
;     mov      [edi],eax
;     mov      [edi+4],ebx
;     cvtpi2ps xmm0,[edi]
;     movlps   [edi],xmm0

     cvtsi2ss xmm0,eax
     cvtsi2ss xmm1,ebx
     movss    [tri_area_x2],xmm0  ; init teslate area
     movss    [tri_area_y2],xmm1
}

macro alloc_screen_mem
{
     pop_abi_regs
     movzx   eax,[xres_var]
     movzx   edx,[yres_var]
     imul    edx,eax
     shr     edx,2 ; 2 bit of each position (pixel)
     add     edx,200
     push    edx
     malloc  edx
     mov     [edit_tri_area_ptr],eax  ; teslate area
     pop     edx
     add     edx,65536
     shl     edx,2
     push    edx
     malloc  edx
     mov     [slices_counter_ptr],eax
     pop     edx
     shl     edx,2
     push    edx
     malloc  edx
     mov     [screen_ptr],eax
     pop     edx
     push    edx
     malloc  edx
     mov     [new_tex_ptr],eax
     pop     edx
     push    edx
     malloc  edx
     mov     [slices_ptrs_buff_ptr],eax
     pop     edx
     shl     edx,2   ; in Z buffer , also 4 slices buffer
     add     edx,65535
     push    edx
     malloc  edx
     mov     [Zbuffer_ptr],eax
     pop     edx
     shr     ebx,2
     push    edx
     malloc  edx
     mov     [edit_buf_ptr],eax
     pop     edx
     shr     edx,2   ; maybye on bit ??
     malloc  edx
     mov     [shd_buffer_ptr],eax
     push_abi_regs
}

macro prompt arg1
{
    push   arg1
    call   prompt_proc
}

macro cls
{
    pushad
    pop_abi_regs
    movzx  eax,[xres_var]   ; clear text with render metod
    invoke StretchDIBits,[hdc],0,0,eax,30,0,0,2,2,fakebitmap,Wbmi,0,SRCCOPY
    push_abi_regs
    popad
}

section '.text' code readable executable
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; start and message loop
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
start:
    invoke GetModuleHandle,0
    mov [wc.hInstance],eax
    invoke LoadIcon,0,IDI_APPLICATION
    mov [wc.hIcon],eax
    invoke LoadCursor,0,IDC_ARROW
    mov [wc.hCursor],eax
    push_abi_regs

    mov     eax,1
    cpuid
    ; test bit no 28 of ecx if set - avx on board
    bt      ecx,28
    jnc     @f
    mov     [isAVX],1  ; .avx_present
  @@:
    bt      ecx,20
    jnc     @f
    mov     [isSSE42],1
    jmp     .ns4
  @@:
   ; if     Ext <> SSE3
   ; mov     [maxffd],1    ; switch off sse4 options
   ; end     if
    mov     [max_rpbump],1
    mov     [max_draw],19  ; switch off see4 render models
  .ns4:
    mov     edi,ThreadMaskArray
    xor     eax,eax
    mov     ecx,64
    cld
    rep     stosd
 ;   rdtsc
 ;   mov  [rand_seed],ax
        mov     [rand_seed],10001 ;0xa1f5
        pop_abi_regs
        invoke  GetCurrentProcess
        invoke  GetProcessAffinityMask,eax,ProcessAffinityMask,SystemAffinityMask
        push_abi_regs
        mov     ecx,ThreadMaskArray  ; core count snippet - 32bit version tthsqe's
                                     ; routine, thanks !
        mov     ebx,[ProcessAffinityMask]
        xor     edx,edx
     .loop:
        mov     eax,ebx
        dec     ebx
        and     ebx,eax
        xor     eax,ebx
        add     edx,1
        mov     [ecx],eax
        add     ecx,4
        test    ebx,ebx
        jnz     .loop
        mov     [CoresCount],  edx
     pop_abi_regs
        invoke  GetSystemMetrics,SM_CXSCREEN
     push    eax
        invoke  GetSystemMetrics,SM_CYSCREEN
     push_abi_regs
        mov     edx,eax
        pop     eax
        mov     [initXsize],eax
        mov     [initYsize],edx
        do_size_vars
;    fix font and whole menu
        mov     esi,menu_data
        xor     eax,eax
        mov     ebx,20
        cmp     [yres_var],900
        cmovb   eax,ebx
        cmp     ax,[esi+8]
        jne     .skip_fix
        or      edi,-1
;    mov     ebx,20
     @@:
        movzx   eax,word[esi+8]
        cdq
        div     ebx
        imul    eax,13
        sub     eax,11
        mov     [esi+4],ax
        add     eax,12
        mov     [esi+8],ax
        add     esi,rotary_flag.op   ; size of one menu position
        cmp     [esi],di
        jne     @b
        mov     eax,MXRES * 4 * FONT_FIX
        sub     [bbuffer_ptr],eax
        sub     eax, 40 * MXRES
        sub     [inf_screen_ptr],eax
        sub     [next_var], FONT_FIX

 .skip_fix:

     alloc_screen_mem

     mov     eax,FUR_SIZE*(FUR_SHELLS+1) + 6553
     malloc  eax
    ; fur routines need reedit
     mov     [furs_ptr],eax
     mov      eax,65536*6  ; mem for long pipe size determines with Lp variables
     malloc   eax
     mov      [long_pipe_vert_ptr],eax  ; mem for long pipe vertices

    virtual  at   ecx
    bmiv    BITMAPINFOHEADER
    end     virtual



macro do_bmi

{
    mov   ecx,bmi
    mov   [bmiv.biSize],sizeof.BITMAPINFOHEADER
    movzx eax,[xres_var]
    mov   [bmiv.biWidth],eax  ;XRES
    movzx edx,[yres_var]

;    add   edx,30
    neg   edx
    xor   esi,esi
    mov   [bmiv.biHeight],edx ;-YRES-30
    mov   [bmiv.biPlanes],1
    mov   [bmiv.biBitCount],32
    mov   [bmiv.biCompression],BI_RGB
    mov   [bmiv.biSizeImage],esi
    mov   [bmiv.biXPelsPerMeter],esi
    mov   [bmiv.biYPelsPerMeter],esi
    mov   [bmiv.biClrUsed],esi
    mov   [bmiv.biClrImportant],esi

}
    do_bmi

    virtual  at   ecx
    Wbmiv    BITMAPINFOHEADER
    end     virtual

;fake bitmap bmi
    mov   ecx,Wbmi
    mov   [Wbmiv.biSize],sizeof.BITMAPINFOHEADER
    mov   ebx,2
    mov   [Wbmiv.biWidth],ebx  ;XRES
    neg   ebx
    mov   [Wbmiv.biHeight],ebx ;-YRES-30
    mov   [Wbmiv.biPlanes],1
    mov   [Wbmiv.biBitCount],32
    mov   [Wbmiv.biCompression],BI_RGB
    mov   [Wbmiv.biSizeImage],esi
    mov   [Wbmiv.biXPelsPerMeter],esi
    mov   [Wbmiv.biYPelsPerMeter],esi
    mov   [Wbmiv.biClrUsed],esi
    mov   [Wbmiv.biClrImportant],esi


    virtual  at   ecx
    Mbmiv    BITMAPINFOHEADER
    end      virtual


macro menu_bmi

{
    mov    ecx,Mbmi
    mov    [Mbmiv.biSize],sizeof.BITMAPINFOHEADER
    mov    [Mbmiv.biWidth],MXRES
    mov    ebx,MYRES + IN_CNST
    movzx  eax,[yres_var]
    cmp    ebx,eax
    cmova  ebx,eax
    neg    ebx
    mov    [Mbmiv.biHeight],ebx  ;-(MYRES + IN_CNST ) ;-30 ;-BYRES-30
    mov    [Mbmiv.biPlanes],1
    mov    [Mbmiv.biBitCount],32
    mov    [Mbmiv.biCompression],BI_RGB
    xor    eax,eax
    mov    [Mbmiv.biSizeImage],eax
    mov    [Mbmiv.biXPelsPerMeter],eax
    mov    [Mbmiv.biYPelsPerMeter],eax
    mov    [Mbmiv.biClrUsed],eax
    mov    [Mbmiv.biClrImportant],eax

}

    menu_bmi
    xor      eax,eax
    virtual  at   ecx
    Pbmiv    BITMAPINFOHEADER
    end      virtual

    mov      ecx,Pbmi
    mov      [Pbmiv.biSize],sizeof.BITMAPINFOHEADER
    mov      [Pbmiv.biWidth],PROMPTX
    mov      [Pbmiv.biHeight],-PROMPTY
    mov      [Pbmiv.biPlanes],1
    mov      [Pbmiv.biBitCount],32
    mov      [Pbmiv.biCompression],BI_RGB
    mov      [Pbmiv.biSizeImage],eax
    mov      [Pbmiv.biXPelsPerMeter],eax
    mov      [Pbmiv.biYPelsPerMeter],eax
    mov      [Pbmiv.biClrUsed],eax
    mov      [Pbmiv.biClrImportant],eax



if 0   ;  dib bmi


               mov    [bmiheader.biSize],sizeof.BITMAPINFOHEADER
               movzx  eax,[xres_var]
               mov    [bmiheader.biWidth],eax
               movzx  eax,[yres_var]
               neg    eax
               mov    [bmiheader.biHeight],eax
               mov    [bmiheader.biPlanes],1
               mov    [bmiheader.biBitCount],32
               mov    [bmiheader.biCompression],BI_RGB
               movzx  eax,[xres_var]
               movzx  ebx,[yres_var]
               imul   eax,ebx
               lea    eax,[4*eax+16]
               mov    [bmiheader.biSizeImage],eax
               mov    [bmiheader.biXPelsPerMeter],0
               mov    [bmiheader.biYPelsPerMeter],0
               mov    [bmiheader.biClrUsed],0
               mov    [bmiheader.biClrImportant],0
               invoke CreateDIBSection,0,bmiheader,0,screen_ptr,0,0
end if

    virtual at   ecx
    rectv   RECT
    end     virtual

    mov     ecx,rect
    xor    ebx,ebx
    mov    [rectv.left],ebx
    mov    [rectv.top],ebx
    movzx  eax,[whole_xres]
    mov    [rectv.right],eax
    movzx  edx,[whole_yres]
    mov    [rectv.bottom],edx

    pop_abi_regs
    invoke AdjustWindowRectEx,rect,WS_POPUP or WS_SYSMENU or WS_CAPTION,0

    invoke RegisterClass,wc

    xor    edx,edx
    mov    ecx,[rect.bottom]
    mov    eax,[rect.right]
    sub    ecx,[rect.top]
    sub    eax,[rect.left]
    ; sizable window
    invoke CreateWindowEx, edx,_class, _title, WS_VISIBLE + WS_OVERLAPPEDWINDOW,\
                                edx, edx, eax, ecx, NULL, NULL, [wc.hInstance], NULL

    mov    [hwnd],eax
    invoke GetDC,[hwnd]
    mov    [hdc],eax
    invoke ShowWindow,[hwnd],SW_SHOW
    push_abi_regs

     cld
     lea      esi,[NextMsub]
     lea      edi,[NextMxadd]
     mov      ecx,17
     rep      movsw

    ; fix bezier rect files
     mov      ebx,tspoon_rect
     mov      ecx,16+26+32 + 6 ; spoon + cup + pot + ffd
     shl      ecx,4            ; ffd - free form deformation..
   @@:
     dec      word[ebx]
     add      ebx,2
     loop     @b
  ;   call     do_fog_seeds
     push     dword tspoon_nodes
     push     dword 256
     call     normalize_object1

     push     dword tcup_nodes
     push     dword 251
     call     normalize_object1

     push     dword tpot_nodes
     push     dword 306
     call     normalize_object1

     push     dword ffd_nodes
     push     dword 56
     call     normalize_object1


     mov      eax,ffd_nodes
     mov      ecx,56
     mov      edx,0x80000000
     movd     xmm1,edx
     shufps   xmm1,xmm1,0
   @@:
     movups   xmm0,[eax]
     shufps   xmm0,xmm0,11110110b
     xorps    xmm0,xmm1
     movlps   [eax+4],xmm0
     add      eax,12
     loop     @b

     mov      esi,ffd_nodes
     mov      edi,ffd_nodes_intial
     mov      ecx,56 * 3
     cld
     rep      movsd

  ;   mov      edi,tex3d
  ;   mov      ecx,TEXTURE_3D_SIZE
  ; .bb3:
  ;   rdtsc
; ;    mov      eax,0x000000ff
  ;   push     ecx
  ;   mov      ecx,32*2
  ;   rep      stosd
  ;   mov      ecx,32*2
; ; '   rdtsc
  ;   or       eax,-1
  ;   rep      stosd
  ;   pop      ecx
  ;   sub      ecx,320
  ;   cmp      ecx,330
  ;   jnb      .bb3

            ; fill tex3d with random
 ;    add      eax,$
 ; ;   shr      eax,1
 ;    mov      eax,[eax]
 ;    stosd
 ;    loop     .bb3


     call     long_pipe_init ; init control points of long pipe
                              ; dependent on segments count
     movzx    eax,[yres_var]  ;YRES / 2
     shr      eax,1
     cvtsi2ss xmm0,eax
     movss    [scale],xmm0
     call     normalize_plane_equation
     call     open_file

     mov      eax,'firs'      ;   mem hint -> first allocation
     call     active_object_do

    call   normalize_all_light_vectors

    mov    edi,lights_aligned
    mov    ecx,3
    call   norm_aligned_lv
    call   do_color_buffer
    call   init_envmap2
    mov    edi,bump_map
    call   calc_bumpmap
    call   generate_texture2
    call   init_point_lights

    mov    ecx,FUR_SIZE
    mov    esi,FUR_SHELLS+1
    mov    edi,[furs_ptr]
    call   fur_shell_generator

;  .lll:
;    mov    ecx,256
;    mov    edi,sin_cos_tab256
;    xorps  xmm0,xmm0
;    push   eax eax
;  @@:
;    addss  xmm0,[one_deg]
;    movlps [esp],xmm0
;    call   sin_cos
;    movlps [edi],xmm0
;    add    edi,8
;    loop   @b
;    pop    eax eax
;    mov    eax, $ - .lll


;  .lll2:
    fninit
    fld    [one_deg]
    mov    ecx,256
    mov    edi,sin_cos_tab256
    fldz
  @@:
    fld    st
    fsincos
    fstp   dword[edi]
    fstp   dword[edi+4]
    fadd   [one_deg]
    add    edi,8
    loop   @b
    ffree  st0
;    mov    eax, $ - .lll2

    xor    eax,eax
    call   draw_menu

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;   msgLoop
;;;;;;;;;;;;;;;;;;;;;;;;;7;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
msg_loop:
    cmp     [ray_shd_flag],1
    je      @f
    call    rend_com
    @@:
    cmp     [bezier_flag],0
    jne     @f
    cmp     [edit_flag],0
    jne     @f
    cmp     [speed_flag],1
    je      @f
    cmp     [lpipe_flag],0
    jne     @f
    pop_abi_regs
    invoke  Sleep,8
    push_abi_regs
  @@:

    pop_abi_regs
    invoke  PeekMessage,msg,0,0,0,PM_NOREMOVE
    push_abi_regs
    or      eax,eax
    je      msg_loop
    pop_abi_regs
    invoke  GetMessage,msg,NULL,0,0
    push_abi_regs
    or      eax,eax
    je      end_loop
    pop_abi_regs
    invoke  TranslateMessage,msg
    invoke  DispatchMessage,msg
    push_abi_regs
    jmp     msg_loop

;.error:
;    invoke  MessageBox,NULL,_error,NULL,MB_ICONERROR+MB_OK

end_loop:


    invoke  ReleaseDC,[hwnd],[hdc]
    invoke  DestroyWindow,[hwnd]
    invoke  ExitProcess,[msg.wParam]

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; WindowProc
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
proc WindowProc uses ebx esi edi, hwnd,wmsg,wparam,lparam

locals
     .mxx        rd 40
     .defwindow  rd 1
     .coords     rd 1
     .end_var    rd 1
     .calc_combo rd 1
     .triangles_ptr rd 1
     .points_r_ptr    rd 1
endl
     mov        eax,.defwndproc
     mov        edx,.end
     mov        ecx,calc_combo
     mov        [.defwindow],eax
     mov        [.end_var],edx
     mov        [.calc_combo],ecx
     mov        [.triangles_ptr],triangles_ptr
     mov        [.points_r_ptr],points_r_ptr

;     mov       eax,events
;     mov       esi,events_labels
;     xor       ecx,ecx
;   .looop:
;     mov       edx,[eax]
;     cmp       [wmsg],edx
;     cmove     bx,[esi]
;     add       eax,4
;     add       esi,2
;     inc       ecx
;     cmp       ecx,9
;     jnz       .looop
;     movzx     ebx,bx
;     add       ebx,WindowProc
;     jmp       ebx

     cmp       [wmsg],WM_KEYDOWN
     je        .wmkeydown
     cmp       [wmsg],WM_PAINT
     je        .wmpaint
     cmp       [wmsg],WM_SIZE
     je        .wmsize
     cmp       [wmsg],WM_LBUTTONDOWN
     je        .wmlbuttondown
     cmp       [wmsg],WM_MOUSEMOVE
     je        .wmmousemove
     cmp       [wmsg],WM_LBUTTONUP
     je        .wmlbuttonup
     cmp       [wmsg],WM_RBUTTONDOWN
     je        .wmrbuttondown
     cmp       [wmsg],WM_RBUTTONUP
     je        .wmrbuttonup
     cmp       [wmsg],WM_DESTROY
     je        .wmdestroy
     jmp       [.defwindow]


   .wmsize:
     mov       eax,[lparam]
     mov       edx,eax
     shr       edx,16
     cwde
     add       edx,30

if 0
     cmp       [wmsg],WM_SIZING
     jne       .wmp
     mov       esi,[lparam]
     mov       eax,[esi+8]
     mov       edx,[esi+12]
     add       edx,30
     mov       ecx,[esi]
     mov       ebx,[esi+4]

     mov       [rect.left],ecx
     mov       [rect.top],ebx
;    movzx     eax,[whole_xres]
     mov       [rect.right],eax
;    movzx     edx,[whole_yres]
     add       edx,30
;    neg       edx
     mov       [rect.bottom],edx ;YRES+30
     push      esi
     invoke    AdjustWindowRectEx,rect,WS_POPUP or WS_SYSMENU or WS_CAPTION,0
     pop       esi
     mov       eax,[esi+8]
     mov       edx,[esi+12]

end if


     mov       edi,minWinX
     cmp       eax,[edi]
     cmovb     eax,[edi]
     cmp       edx,[edi+4]
     cmovb     edx,[edi+4]
     xor       ecx,ecx
     mov       ebx,1
     cmp       [initXsize],eax
     cmovg     ecx,ebx
     cmp       [initYsize],edx
     cmovg     ecx,ebx
     push      ecx
     do_size_vars  ;macro
     pop       ecx

;     or        ecx,ecx
;     jz        @f
;     mov       [initXsize],eax
;     mov       [initYsize],edx
; realloc "screen" mem only if size greater than in start
;     call      free_screen_mem
;     alloc_screen_mem  ;macro
   @@:
     do_bmi    ;macro
     menu_bmi
     clrscr    ;macro
     jmp       [.defwindow]



   .wmpaint:
      ; redraw all
     clrscr
     movzx     eax,[xres_var]
     movzx     edx,[yres_var]
     pop_abi_regs
     mov        ebx,[screen_ptr]
;     cmp       [stencil_s_flag],0
;     jne       @f
;     mov       ebx,[stencil_shd_A_light_ptr]
;    @@:
     invoke    StretchDIBits,[hdc],0,30,eax,edx,0,0,eax,edx,ebx,bmi,0,SRCCOPY
     push_abi_regs
     call      write_info
     call      NextMdraw_all
     xor       eax,eax
     call      draw_menu
     jmp       [.defwindow]


     .wmlbuttondown:
        mov     eax,[lparam]
        sub     eax,30 shl 16
        mov     [.coords],eax
        xorps   xmm0,xmm0
        movd    xmm1,eax
        movd    xmm2,[xres_vard]
        pcmpgtw xmm0,xmm1
        pcmpgtw xmm2,xmm1
        xorps    xmm2,xmm0
        movd    ebx,xmm2
        cmp     ebx,-1
        jne     .nxx_edit
        mov     ebx,eax
        shr     ebx,16 ; y
        cwde
        movzx   edx,word[xres_var]
        imul    ebx,edx
        add     ebx,eax
        shl     ebx,2
        add     ebx,[edit_buf_ptr]
        mov     ecx,dword[ebx]
        cmp     ecx,-1
        jz      .nxx_edit
        mov     eax,ecx
        inc     ecx    ; prevent long pipe cause ?  ;
        cmp     [ffd_flag],0
        jne     .f2
        cmp     [bezier_flag],0
        jne     .f2
        mov     [edit_particle_no],ecx ;if vert_edit_no = 0, no vertex selected
        xor     edx,edx
        mov     [curr_chunk],eax
        jmp     .f1
      @@:
      .f2:
        dec     ecx
        mov     [ed_bpatch.derive_no],cx
    .f1:
     movzx    edx,[chunks_o_flag]
     or       edx,edx
     jz       .nxx_edit
     cmp      dl,3
     je       .mirr
     cmp      dl,4
     je       .merg
     cmp      dl,2
     je       .tess
     cmp      dl,1
     je       .inver
     cmp      dl,5
     je       .delet
     jmp      [.defwindow]


  .delet:
     call     delete_chunk
     jmp      .prep_c
  .mirr:
     call     mirror_chunk
     jmp      .prep_c
  .inver:
  ;  eax - ch no
     call     invert_normals_ch     ; 3
     jmp      .prep_c


  .merg:
      push      eax
      movzx     ebx,[tolerancy_flag]
      inc       ebx
      mov       ecx,ebx
      shl       ebx,cl
      cvtsi2ss  xmm0,ebx
      movd      eax,xmm0
      movzx     edx,[disp_fac_flag]
      mov       ecx,edx
      add       ecx,ecx
      shl       edx,cl
      cvtsi2ss  xmm0,edx
      mulps     xmm0,[eps2]           ; 0.000002
      shufps    xmm0,xmm0,11000000b   ; normal vector tolerancy
      mov       ebx,11b
      mov       ecx,111b
      cmp       [Z_care_flag],0
      cmovne    ebx,ecx              ; button to non chck if in teslate are to do!!
      xor       ecx,ecx
      bts       ecx,0                ; check if in teslate area
      bts       ecx,1                ; chck normal vect of vert
      bts       ecx,2                ; one chunk merging - edx chu No
      pop       edx
  ;    xorps     xmm2,xmm2
      call      remove_redundant_vert_ch    ; merge verts
;      call      prepare_object
;      jmp       [.defwindow]

  .prep_c:
      call     remove_non_tri
      mov      eax,[triangles_ptr]
      mov      ebx,[points_r_ptr]
      mov      ecx,[triangles_count_var]
      mov      edx,[points_count_var]
      call     remove_unused_verticesB
      mov      [points_count_var],ecx
      call     [.calc_combo]
      jmp      [.defwindow]
  .tess:
      mov      ebx,'chun'
      mov      ecx,[curr_chunk]
     ; tesselate tris fro selected chunk
      call     triangulize_all_faces
; out:           esi - new triangles ptr
;                edi - new vertices ptr
;                ecx - new vertices count
;                ebx - new tris count
      mov     edx,ecx
      mov     ecx,ebx
      mov     eax,esi
      mov     ebx,edi
      push    esi  ecx
      call    remove_unused_verticesB
      mov     [points_count_var],ecx
      mfree   [triangles_ptr]  ;,0 , MEM_RELEASE
      pop     [triangles_count_var]  [triangles_ptr]

      mov     eax,'notp'   ; not free tp
      call    free_mem_for_tp
      xor     eax,eax      ; no alloc for tp
      call    alloc_mem_for_tp1
      mov     eax,'firs'   ; no mem work
      call    calc_combo

 ;    xor     eax,eax
 ;    call    detect_chunks
 ;    mov     [chunks_ptr],ebx
 ;    mov     [chunks_count],ecx

      mov     ebx,matrix_scaled  ; mx unchanged
      call    rotate_pointsA ;
      call    translate_points
      call    remove_non_tri
  ;   call    sort_chunks
      call    do_edges_list_ch  ; sort and detect chu inside
      jmp     [.defwindow]


  .nxx_edit:


     cmp     [ed_bpatch.derive_on],0
     jne     .no_edit_derives
     mov     ebx,[lparam]
     mov     [ed_bpatch.derives_x_start],ebx
     mov     [ed_bpatch.derives_x_end],ebx
     mov     word[ed_bpatch.derive_on],1
  .no_edit_derives:

     cmp     [NextMed_flag],0   ; next mesh edition routines
     je      .pipe

     mov     eax,[lparam]
     mov     ecx,[next_var]
     shl     ecx,16

     mov     cx,[xres_var]
     mov     edx,BYRES shl 16 + BXRES
     add     edx,ecx
     movd    xmm0,eax
     movd    xmm1,ecx
     movd    xmm2,edx
     pcmpgtw xmm1,xmm0
     pcmpgtw xmm2,xmm0
     xorps    xmm2,xmm1
     movd    edx,xmm2
     cmp     edx,-1
     jne     .pipe

     movd    xmm1,ecx
     psubw   xmm0,xmm1
     movd    ebx,xmm0

     mov     eax,ebx
     mov     edx,BYRES
     cwde
     shr     ebx,16
     imul    ebx,edx
     add     eax,ebx
     shl     eax,2
     add     eax,[bbuffer_ptr] ;Bbuffer
     mov     ebx,[eax]
     shr     ebx,24
     cmp     bl,cl
     jz      .pipe

  ;   cmp     ebx ->  ; 1 - xy, 2 - z, 3 - scale, 4 - rotate, 5- scale xy,
                      ; 6, 7, 8, 9 - bend

     mov     [NextMotion],bx

   .pipe:
     cmp     [lpipe_flag],1     ; try reserve enough mem
     je      .editt
     cmp     [rotary_flag],3
     jne     @f
     mov     eax,[lparam]
     mov     dword[custom_rot_start_x],eax
    @@:
     cmp     [set_tri_area],0
     je      .editt
     cmp     [edit_flag],0
     jne     .editt
     jmp     .no_edit

   .editt:

        movd    xmm1,[lparam]
        mov     ebx,30 shl 16 + 1
        movd    xmm0,ebx
        movaps  xmm4,xmm0
        movd    xmm3,dword[xres_var]
        paddw   xmm3,xmm0
        pcmpgtw xmm0,xmm1
        pcmpgtw xmm3,xmm1
        xorps    xmm3,xmm0
        movd    eax,xmm3
        mov     cx,ax
        shr     eax,16
        and     ax,cx
        or      ax,ax
        jz      .no_edit

        movd    xmm0,[lparam]  ;ebx
        psubw   xmm1,xmm4

        movd    eax,xmm1
        mov     [.coords],eax   ; meu coords
    ;    push    eax
    ;    eax - position of cursor in "screen/work" area
        cmp    [set_tri_area],0
        jne    ..edit_mesh ; teslation area work
        movzx  ebx,ax   ; check if edition triangulize area
        mov    ecx,eax
        shr    ecx,16
        movzx  edx,word[xres_var]
        imul   edx,ecx
        add    ebx,edx
        mov    ecx,ebx
        shr    ebx,2
        and    ecx,11b
        add    ecx,ecx
        inc    ecx
        mov    edi,edit_tri_area
        add    ebx,[edit_tri_area_ptr]
        bt     [ebx],ecx
        jnc    @f
        mov    dword[edi],1
        jmp    .no_edit
      @@:
        inc    ecx
        bt     [ebx],ecx
        jnc    @f
        mov    dword[edi],2
        jmp    .no_edit
    @@:
      ..edit_mesh:
        mov    edi,edit_particle_no
        mov    eax,[.coords]
        cmp    [edit_flag],2
        jne    @f

        cmp    dword[edi],-1 ;[edit_particle_no],-1
        je     @f
        dec    dword[edi]    ;[edit_particle_no]
       @@:
        cld
        mov    edi,edit_start_x
        stosd
        stosd

;        mov    dword[edit_end_x],eax
;        mov    dword[edit_start_x],eax


   .no_edit:

     mov    eax,[lparam]        ; menu work
     movzx  ecx,[xres_var]
     cmp    ax,cx
     jng    .defwndproc
     add    ecx,MXRES
     cmp    ax,cx
     jnl    .defwndproc
     ror    eax,16
     cmp    ax,MYRES
     jnl    .defwndproc
     cmp    [menu_button_number],0
     jne    .defwndproc

     mov    esi,menu_data
     mov    eax,[lparam]
     sub    ax,[whole_xres]
     add    ax,MXRES  ;+MXPRES+10
   @@:
     push   eax
     mov    ecx,[esi+2]
     mov    edx,[esi+6]
     call   xy_in_rect
     pop    eax
     or     ebx,ebx
     jnz    @f
     add    esi,31               ; size of one position in menu
     cmp    [esi],word -1        ; end mark
     jnz    @b
     jmp    .st
  @@:
     mov    ax,[esi+2]
     add    ax,2
     shl    eax,16
     mov    ax,[esi+6]
     sub    ax,2
     mov    bx,[esi+4]
     add    bx,2
     shl    ebx,16
     mov    bx,[esi+8]
     sub    bx,2

     mov    edx,MXRES
     movd   xmm2,edx
     movd   xmm7,edx
     mov    edx,menu_screen

     movd   xmm1,edx
     mov    edx,0x0000ff00
     movd   xmm3,edx
     mov    edi,MYRES
     movd   xmm5,edi
     pslldq xmm5,4
     orps    xmm7,xmm5
     xorps   xmm6,xmm6
     push   esi

;write_frame:
    ; xmm1  -  buffer ptr
    ; xmm2  -  width
    ; xmm3  -  color
    ; eax  -  x2 shl 16 + x1
    ; ebx  -  y2 shl 16 + y1
    ; xmm6 -  min x, min y
    ; xmm7 -  max x, max y

     call   write_frame
     pop    esi
     mov    word[esi],1      ; mark button chosen
     and    eax,-1           ; dont clear menu
     call   draw_menu
   .st:
     stretch_menu
     jmp    [.defwindow]



   .wmmousemove:

    stretch_menu
     cmp     [ed_bpatch.derive_on],1
     jne     .Nexf
     push    [lparam]
     pop     dword[ed_bpatch.derives_x_end]
   @@:
 ;   jmp     [.defwindow]
   .Nexf:


     cmp     [NextMed_flag],0   ; next mesh edition routines
     je      .l_pipe
     movzx   ebx,[NextMotion]
     or      ebx,ebx
  ;   cmp    ebx,0
     jz     .l_pipe
     cmp     ebx,9
     jg     .l_pipe
     mov     eax,[lparam]
     sub     ax,[xres_var]
     ror     eax,16
     sub     ax,[next_varw]
     ror     eax,16
  ;   or     [ed_bpatch_derive_no],-1
  ;     [ed_bpatch_derive_no]
     cmp     ebx,1
     jne     @f
     mov     [NextMxadd],eax
     jmp     .callM
   @@:
     cmp     ebx,2
     jne     @f
     shr     eax,16
     mov     [NextMzadd],ax
     jmp     .callM
   @@:
     cmp     ebx,3
     jne     @f
     shr     eax,16
     mov     [NextScale],ax
     jmp     .callM
    @@:
     cmp     ebx,4
     jne     @f
     mov     [NextRotat],eax
     jmp     .callM
    @@:
     cmp     ebx,5
     jne     @f
     mov     [NextScaleXY],eax
     jmp     .callM
    @@:
     cmp     ebx,10          ; bend
     jg      .l_pipe
     mov     edi,NextBend1
     sub     ebx,6
     shl     ebx,2
     add     edi,ebx
     mov     [edi],eax

   .callM:
     call      write_info
     call      NextMdraw_all
     xor       eax,eax
     call      draw_menu
;     stretch_menu
     jmp       [.defwindow]

   .l_pipe:
     cmp    [lpipe_flag],1
     je     @f
     cmp    [NextMed_flag],0
     jne    @f
     cmp    [rotary_flag],3
     jne    .tri_rect
   @@:

     cmp    [custom_rot_start_x],0
     je     .tri_rect
     movd   xmm0,[lparam]
     movq   xmm1,qword[custom_rot_start_x]
     psubw  xmm0,xmm1
     movd   [custom_obj_angle],xmm0

  .tri_rect:
        cmp       [edit_tri_area],0
        je        @f
        mov       ebx,[lparam]
        movq      xmm3,[min_work_x]
        movq      xmm4,[max_work_x]
        movd      xmm1,ebx
        mov       ebx,30 shl 16 + 1  ; teslate work
        movd      xmm0,ebx
        psubw     xmm1,xmm0
        pmaxsw    xmm1,xmm3
        pminsw    xmm1,xmm4
        movaps    xmm0,xmm1
        xorps      xmm1,xmm1
        punpcklwd xmm0,xmm1
        cvtdq2ps  xmm0,xmm0
        mov       eax,tri_area_x1
        cmp       [edit_tri_area],2
        jnz       @f
        movlps    qword[eax],xmm0
        jmp       .end_tr
       @@:
        cmp       [edit_tri_area],1
        jnz      .end_tr
        movlps    qword[eax+8],xmm0
  .end_tr:

   @@:
     cmp     [tex_button_pres],1
     jne     .tx_dn
     movd    xmm0,[lparam]
     movd    xmm1,[tex_mov_begin_x]
     psubw   xmm1,xmm0
     movd    eax,xmm1
     movd    [tex_mov_begin_x],xmm0
     mov     ebx,eax
     sar     ebx,16
     cwde
     call    move_texture
     jmp     [.defwindow]

  .tx_dn:
     or      eax,-1
     cmp     [edit_particle_no],eax    ;0   last_chg
     jz      .next_one

   @@:

     movd    xmm0,[lparam]
     movq    xmm2,[min_work_x]
     movq    xmm3,[max_work_x]
     mov     eax,30 shl 16 + 0
     movd    xmm1,eax
     psubw   xmm0,xmm1
     pmaxsw  xmm0,xmm2
     pminsw  xmm0,xmm3
     movd    dword[edit_end_x],xmm0

  .next_one:

     jmp        [.defwindow]




  .wmlbuttonup:

  ;   stretch_menu
     xor   eax,eax
     call  draw_menu
     cmp   [ed_bpatch.derive_on],1
     jne   .no_bez_submit
   @@:

     ;   cvtdq2ps xmm3,[xxadd]
        mov      esi,matrix_scaled
        lea      edi,[.mxx]
        call     reverse_mx_3x3
        movzx    eax,[ed_bpatch.derive_no]
        imul     eax,12
        mov      edi,ffd_nodes
        mov      esi,ffd_nodes_rot
     ;   add      esi,eax
     ;   add      edi,eax
        cvtdq2ps xmm3,[xxadd]
        movzx    edx,[ffd_flag]
        cmp      edx,1
        jne      @f
     ;   or       edx,edx
     ;   je       @f
     ;   cmp      edx,2
     ;   je       @f

      ;  cvtdq2ps xmm3,[xxadd]

        movaps   xmm1,[ffd_scale]
        rcpps    xmm1,xmm1
        movups   xmm0,[esi+eax]
        subps    xmm0,xmm3
        subps    xmm0,[ffd_center]
        shufps   xmm1,xmm1,0
        mulps    xmm0,xmm1
        movlps   [edi+eax],xmm0
        movhlps  xmm0,xmm0
        movss    [edi+eax+8],xmm0
        jmp      .ffd1
      @@:
        cmp      [bezier_flag],0    ; edit bezier patch
        cmovne   edi,[derv_nodes_ptr]
  ;      mov      edi,[ffd_nodes_intial_rot]
        add      edi,eax
        add      esi,eax
        movups   xmm0,[esi]
   ;     subps    xmm0,xmm3
    ;    movss    xmm2,[scale]
    ;    shufps   xmm2,xmm2,0
        cvtdq2ps xmm3,[xxadd]
     ;   mulps    xmm3,xmm2
     ;   rcpps    xmm2,xmm2
    ;    movaps   xmm2,[ffd_scale]
   ;     mulps    xmm2,xmm3
     ;   shufps   xmm2,xmm2,0
     ;   mulps    xmm0,xmm2
        subps    xmm0,xmm3
  ;      mulps    xmm0,xmm2
        movlps   [esi],xmm0
        movhlps  xmm0,xmm0
        movss    [esi+8],xmm0
   ;     movlps   [edi],xmm0
   ;     movhlps  xmm0,xmm0
   ;     movss    [edi+8],xmm0

        mov      ecx,1
        lea      ebx,[.mxx]
        call     rotary
    .ffd1:
        xor      eax,eax
        mov      [ed_bpatch.derive_on],al
        mov      [ed_bpatch.derives_x_start],eax
        mov      [ed_bpatch.derives_x_end],eax

   .no_bez_submit:
     xor    eax,eax
     mov    [NextMotion],ax   ; next mesh x y
     cmp    [lpipe_flag],1
     je     @f
     mov    [custom_rot_start_x],ax
   @@:


     mov    [edit_tri_area],al
     cmp    [edit_particle_no],-1    ;0   last_chg
     je     .segment_rot


     cmp    [lpipe_flag],1
     jne    @f
     mov    esi,long_pipe_derv
     mov    edi,long_pipe_derv_rotated
     call   edit_submit

     mov    eax,[tex_scale]
     call   calc_bumpmap_coords  ; bump , tex
     or     eax,-1
     xor    ebx,ebx
     mov    [edit_particle_no],eax
     mov    dword[edit_end_x],ebx
     mov    dword[edit_start_x],ebx
     jmp    .segment_rot
    @@:
     cmp    [ffd_flag],1
     je     @f
     mov    [do_submit],1      ; submit after rendering
    @@:
   .segment_rot:

     ; GUI buttons work


     cmp    [menu_button_number],0
     jne    .defwndproc
     mov    eax,[lparam]     ; check if sth in menu marked
     sub    ax,[whole_xres]
     cmp    ax,-MXRES ;+MXPRES+10)
     jl     .dr_mn
     ror    eax,16
     cmp    ax,MYRES
     jg     .dr_mn
     ror    eax,16
     mov    esi,menu_data
     mov    eax,[lparam]
     sub    ax,[whole_xres]
     add    ax,MXRES ;+MXPRES+10

  @@:
     push   eax
     mov    ecx,[esi+2]
     mov    edx,[esi+6]
     call   xy_in_rect
     pop    eax
     or     ebx,ebx
     jnz    @f
     add    esi,31               ; size of one position in menu
     cmp    [esi],word -1
     jnz    @b
     jmp    .dr_mn
  @@:
     cmp    word[esi],1
     jne    .dr_mn
     ; this button was pressed (pointed in esi)
     xor    eax,eax                   ; update flags
     mov    word[esi],ax      ; mark
     mov    al,byte[esi+22]
     inc    al
     cmp    al,[esi+21]
     jne    @f
     xor    al,al
   @@:
     mov    [esi+22],al
     mov    ax,[esi+27]
     xor    ebx,ebx
     cld
     mov    edi,menu_button_number
     cmp    [edi],bx
     jne    @f
     stosw
;     mov    [menu_button_number],ax
     xor    eax,eax
     call   draw_menu
 ;    mov    eax,buttons
 ;    mov    ecx,1
 ;    xor    edx,edx
 ;    call   call_thread
     call    buttons
     jmp    [.end_var]
   @@:
   .dr_mn:
     xor    eax,eax
     call   draw_menu
     jmp    [.defwindow]


  .wmrbuttondown:

    cmp   [lpipe_flag],1
    jne   @f
    mov   eax,[lparam]
    mov   dword[custom_rot_start_x],eax
  @@:
    mov   [tex_button_pres],1
    mov   eax,[lparam]
    mov   [tex_mov_begin_x],eax
    jmp   [.defwindow]



  .wmrbuttonup:
    xor   eax,eax
    mov   [tex_button_pres],al
    cmp   [lpipe_flag],1
    jne   @f
    mov   [custom_rot_start_x],ax
   @@:

  .defwndproc:
    pop_abi_regs
    invoke  DefWindowProc,[hwnd],[wmsg],[wparam],[lparam]
    push_abi_regs
    jmp     .finish

  .wmkeydown:
    cmp   [wparam],VK_UP
    jne   @f
    xor   eax,eax
    jmp   [.defwindow]
  @@:

    xor    ebx,ebx
    cmp    [menu_button_number],bx
    jne    @f
    mov    eax,[wparam]
    call   update_flags_after_keypress
    call   buttons
  @@:
    cmp    [wparam],0x4d  ;  m
    jne    @f
    call   zero_flags
    mov    al,'m'
    call   open_next_mesh
    mov    [NextPointsCount],eax
    mov    [NextTrianglesCount],ebx
    call   prepare_object
    or     eax,-1
    mov    [curr_chunk],eax
    call   write_info
    call   draw_menu

   @@:

    cmp     [wparam],0x4e  ;  n
    jne     @f
    call    zero_flags
    mov     al,'n'

    call    open_next_mesh
    call    prepare_object
    xor     eax,eax
    mov     [NextPointsCount],eax
    mov     [NextTrianglesCount],eax
    or      eax,-1
    mov     [curr_chunk],eax
    call    write_info
    xor     eax,eax
    call    draw_menu
    jmp     [.defwindow]
   @@:

    cmp     [wparam],0x58 ;  'x'
    jne     @f
    call    open_texture
    mov     esi,[File_tex_ptr]
    mov     ecx,[FileSize]
    or      esi,esi
    jz      @f
    call    read_texture
  @@:

;;;;

    cmp     [wparam],VK_ESCAPE
    jne     .finish



  .wmdestroy:
    pop_abi_regs
    invoke  PostQuitMessage,0
    push_abi_regs
    xor     eax,eax

  .finish:
;    call    buttons
  .end:
    ret
endp



  ;===================================================================
  ;==================================================================
  ;===================================================================
  ;==================================================================
  ;===================================================================
  ;===================================================================
  ;======================== menu GUI buttons==========================
  ;===================================================================
  ;===================================================================

buttons:
  ;===================================================================
  ;==================================================================
  ;===================================================================
  ;==================================================================
  ;===================================================================
  ;===================================================================
  ;======================== menu GUI buttons==========================
  ;===================================================================
  ;===================================================================
    push    ebp
    mov     ebp,esp
    sub     esp,100

    .end_var    equ dword[ebp-4]
    .calc_combo equ dword[ebp-8]


    .points_count_var       equ dword[ebp-48]
    .triangles_count_var    equ dword[ebp-44]
    .points_r_ptr           equ dword[ebp-40]
    .triangles_ptr          equ dword[ebp-36]
    .points_rotated_ptr     equ dword[ebp-32]
    .pnr                    equ dword[ebp-28]
    .edges_ptr              equ dword[ebp-24]

    .write_info              equ dword[ebp-52]
    .remove_unused_verticesB equ dword[ebp-56]
    .remove_non_tri          equ dword[ebp-60]
    .prepare_object          equ dword[ebp-64]
    .calc_bumpmap_coords     equ dword[ebp-68]
    .tex_scale               equ dword[ebp-72]
    .St_size1_v              equ dword[ebp-76]
    .St_size2_buf            equ dword[ebp-80]



    mov     .end_var,.end
    mov     .calc_combo,calc_combo
    mov     .write_info,write_info
    mov     .remove_unused_verticesB,remove_unused_verticesB
    mov     .remove_non_tri,remove_non_tri
    mov     .prepare_object, prepare_object
    mov     .calc_bumpmap_coords,calc_bumpmap_coords
    mov     eax,[tex_scale]
    mov     .tex_scale,eax

    cld
    lea      esi,[points_count_var]
    lea      edi,.points_count_var
    mov      ecx,7
    rep      movsd


    movzx   edx,[menu_button_number]
    or      edx,edx
    jz      .end
    dec     edx
    add     edx,edx
    lea     esi,[menu_jmp_table_ptr]
    movzx   edx,word[esi+edx]
    or      edx,edx
    jz      .end
    add     edx,buttons
    jmp     edx

  .nx65:
  ;  mov      al,'h'
    call     opt_object   ;face_collapse
    call    .remove_non_tri
    mov     eax,[triangles_ptr]
    mov     ebx,.points_r_ptr
    mov     ecx,[triangles_count_var]
    mov     edx,.points_count_var
    call    .remove_unused_verticesB
    mov     [points_count_var],ecx
;    mov     eax,'opt'
    call    do_edges_list_ch    ; sort and detect chu inside
;
    call    .prepare_object

    jmp     .end_var

  .nx42:
     cmp     [stencil_s_flag],0
     jne     .st_alloc
     xor     al,al   ; al = 0 -> mfree
     call    re_alloc_stenc_shadows
     jmp    .end_var
   .st_alloc:
     mov     al,1  ; al = 0 -> malloc
     call    re_alloc_stenc_shadows
     jmp    .end_var

  .nx55:
     call    .remove_non_tri
     mov     eax,.triangles_ptr
     mov     ebx,.points_r_ptr
     mov     ecx,[triangles_count_var]
     mov     edx,.points_count_var
     call    .remove_unused_verticesB
     mov     [points_count_var],ecx
     mov     eax,'opt'
     call    do_edges_list_ch    ; sort and detect chu inside
;     call    sort_chunks
;     call    opt_chunks
     mov     eax,.tex_scale
     call    .calc_bumpmap_coords
     jmp     .end_var

  .nx54:
     call    make_series
     call    .calc_combo
     jmp     .end_var

  .nx53:
     call    fix_normals
     call    .prepare_object
     jmp     .end_var

  .nx52:
     mov     eax,tex_scale
     movss   xmm0,[eax]
     mulss   xmm0,[scale_plus]
     movss   [eax],xmm0
     movd     eax,xmm0
     call    .calc_bumpmap_coords
     jmp    .end_var

  .nx51:
     mov     eax,tex_scale
     movss   xmm0,[eax]
     mulss   xmm0,[scale_minus]
     movss   [eax],xmm0
     movd     eax,xmm0
     call    .calc_bumpmap_coords
     jmp     .end_var

   .nx48:
    ; try to remove cracks
    ; Fix sitution when in the middle of edge ocurr vertex.
    ; This cause arise when invalid we have wrong declaration
    ; of triangles in tris net. In my implementation some numeric
    ; errors could arise :(
    ; To do - not only mid vertex calculation, but every vert along edge.
    ; I tried do above - numerical errors I cannot accept..

    call    zero_flags  ; zero colided edges and chunks count
    call    rem_cracks
    call    .calc_combo
    call    .write_info
    or      eax,-1
    call    draw_menu
    jmp     .end_var

  .nx47:
     call    .remove_non_tri
     mov     eax,.triangles_ptr
     mov     ebx,.points_r_ptr
     mov     ecx,[triangles_count_var]
     mov     edx,.points_count_var
     call    .remove_unused_verticesB
     mov     [points_count_var],ecx
     call    .prepare_object
     call    zero_flags  ; zero colided edges and chunks count
     call    .write_info
     jmp     .end_var

  .nx46:
    cmp     [mark_coll_ed_flag],0
    je      .end
    cmp     [inner_vert_flag],0
    je      .end
    mov     ebx,[edges_intersect_ptr]
    mov     esi,[inner_vert_ptr]
;   delete triangles with inside vertices and without intersecting edges
; in  esi - ptr to inside vertices mask list
;     ebx - ptr to intersecting edges mask list
    call    del_tiv_ie_without
    mov     eax,[triangles_ptr]
    mov     ebx,[points_r_ptr]
    mov     ecx,[triangles_count_var]
    mov     edx,[points_count_var]
    call    .remove_unused_verticesB
    mov     [points_count_var],ecx
    call    .prepare_object
    call    zero_flags  ; zero colided edges and chunks count
    call    .write_info
    jmp     .end_var

 .nx45:
   ; inside vertices
    cmp     [inner_vert_flag],0
    je      .end
    cmp     [inner_vert_ptr],0
    je      @f
    mfree   [inner_vert_ptr]
   @@:
    call    mark_inner_vert
    mov     [inner_vert_number],ecx
   ; if vertex is insde adjacent bit is zeroed
    mov     [inner_vert_ptr],ebx
    call    .write_info
    jmp     .end_var

  .nx44:
; teselate triangles with at last one inner vertex
; and with edge that intersect
; in: esi - ptr to inside vertices mask list
;     ebx - ptr to intersecting edges mask list
;     ecx - colided edges number
;     edx - inner vertices number
    xor     ebx,ebx
    cmp     [inner_vert_ptr],ebx
    je      .end
    cmp     [edges_intersect_ptr],ebx
    je      .end
  ;  mov     esi,[inner_vert_ptr]
  ;  mov     edx,[edges_intersect_ptr]
  ;  mov     ebx,[edges_coll_count]
  ;  mov     ecx,[inner_vert_number]
 ;   xor       eax,eax
 ;   or        eax,100b
    mov     eax,'tiv'
    call    triangulize_all_faces

; out:           esi - new triangles ptr
;                edi - new vertices ptr
;                ecx - new vertices count
;                ebx - new tris count

    mov     edx,ecx
    mov     ecx,ebx
    mov     eax,esi
    mov     ebx,edi
    push    esi ecx
    call    remove_unused_verticesB
    mov     [points_count_var],ecx

    mfree   [triangles_ptr] ;,0 , MEM_RELEASE
    pop     [triangles_count_var]  [triangles_ptr]

    mov     eax,'notp'   ; not free tp
    call    free_mem_for_tp
    xor     eax,eax      ; no alloc for tp
    call    alloc_mem_for_tp1
    mov     eax,'firs'   ; no mem work
    call    calc_combo

    mov     ebx,matrix_scaled  ; mx unchanged
    call    rotate_pointsA     ;
    call    translate_points
    call    remove_non_tri
    call    do_edges_list_ch      ; sort and detect chu inside
;    mov     [edges_count],ecx
    call    rem_cracks
    mov     eax,[triangles_ptr]
    mov     ebx,[points_r_ptr]
    mov     ecx,[triangles_count_var]
    mov     edx,[points_count_var]
    call    .remove_unused_verticesB
    mov     [points_count_var],ecx

;    call    .remove_non_tri
;    call    zero_flags  ; zero colided edges and chunks count
;    call    .write_info
;    call    draw_menu
    jmp     .end_var

  .nx43:
    cmp     [ray_shd_flag],1            ; ray casted shadows
    jne     .end
    movzx   eax,[draw_flag]
    push    eax
    prompt  prompt_ray_sh
    mov     [draw_flag],100
    stdcall g_draw
    pop     eax
    mov     [draw_flag],al
    movzx   eax,[xres_var]
    movzx   edx,[yres_var]
    pop_abi_regs
    invoke  StretchDIBits,[hdc],0,30,eax,ebx,0,0,eax,edx,[screen_ptr] ,bmi,0,SRCCOPY
    push_abi_regs
    cls
    prompt  prompt_ray_shd
    jmp     .end_var

  .nx41:
  ;  crop front faces
    push    .points_rotated_ptr
    push    .points_count_var
    call    normalize_object1
    or      ebx,-1
    mov     edi,[points_rotated_ptr]
    call    rm_inner_faces_th
    mov     eax,[triangles_ptr]
    mov     ebx,[points_r_ptr]
    mov     ecx,[triangles_count_var]
    mov     edx,[points_count_var]
    call    .remove_unused_verticesB
    mov     [points_count_var],ecx
    call    .calc_combo
    jmp     .end_var


   .nx39:
   ;  clip faces
    call    clip_triangles  ;  clipping faces in teslate area

    mov     eax,[triangles_ptr]
    mov     ebx,[points_r_ptr]
    mov     ecx,[triangles_count_var]
    mov     edx,[points_count_var]
    call    .remove_unused_verticesB
    mov     [points_count_var],ecx

    call    .calc_combo
    mov     eax,[triangles_ptr]
    mov     ebx,[points_r_ptr]
    mov     ecx,[triangles_count_var]
    mov     edx,[points_count_var]
    call    .remove_unused_verticesB
    mov     [points_count_var],ecx
    jmp    .end_var

  .nx38:

   ; smooth inside edges
    mov    eax,1   ;   smooth inside edges
    call   mark_colided_edges  ;  try to smooth inside edges
    xor    eax,eax   ;      - edges mark
    call   .prepare_object
    jmp    .end_var

  .nx35:
 ; remove  inner faces
    mov    edi,.points_r_ptr
    call   rm_inner_faces
    mov    eax,[triangles_ptr]
    mov    ebx,[points_r_ptr]
    mov    ecx,[triangles_count_var]
    mov    edx,[points_count_var]
    call   .remove_unused_verticesB
    mov    [points_count_var],ecx
    call   .calc_combo
    jmp    .end_var

  .nx37:


  .nx36:
   ; detect intersecting edges
    cmp     [edges_intersect_ptr],0
    je      @f
    mfree   [edges_intersect_ptr]
   @@:
    cmp     [mark_coll_ed_flag],0
    je      .end
    mov     ebx,[edges_count]
    shr     ebx,3
    add     ebx,32
    malloc  ebx
    mov     [edges_intersect_ptr],eax
    mov     edi,eax
    mov     ecx,ebx
    shr     ecx,2
    cld
    xor     eax,eax
    rep     stosd
    mov     [edges_coll_count],eax

    xor     eax,eax   ; - no smooth inside edges
    call    mark_colided_edges  ; or try to smooth inside edges
    call    .write_info
    jmp    .end_var



   .nx32:
  ; remove  redundant  vertices
      movzx     ebx,[tolerancy_flag]
      inc       ebx
      mov       ecx,ebx
   ;   add       ecx,ecx
      shl       ebx,cl
      cvtsi2ss  xmm0,ebx
      movd      eax,xmm0
      movzx     edx,[disp_fac_flag]
      mov       ecx,edx
      add       ecx,ecx
   ;   inc       edx
      shl       edx,cl
      cvtsi2ss  xmm0,edx
      mulps     xmm0,[eps2]           ; 0.000002
      shufps    xmm0,xmm0,11000000b   ; normal vector tolerancy
      mov       ebx,11b
      mov       ecx,111b
      cmp       [Z_care_flag],0
      cmovne    ebx,ecx         ; button to non chck if in teslate are to do!!
      xor       ecx,ecx
      bts       ecx,0           ; check if in teslate area
      bts       ecx,1           ; chck normal vect of vert
  ;    bts       ecx,2          ; one chunk merging - edx chu No
  ;    xorps     xmm2,xmm2       ; if xmm2 = 0 -> process points_rotated
      call      remove_redundant_vert_ch
      call      .prepare_object
      jmp       .end_var

  .nx26:
  ; remove unused vertices
    mov   eax,.triangles_ptr
    mov   ebx,.points_r_ptr
    mov   ecx,.triangles_count_var
    mov   edx,.points_count_var
    call  .remove_unused_verticesB
    mov   [points_count_var],ecx
    call  .remove_non_tri
    call  .prepare_object
    jmp   .end_var


   .nx31:
   ; edit  next mesh
;    cmp     [NextMed_flag],3
;    jz      @f
;    xor     eax,eax
;    mov     [NextPointsCount],eax
;    mov     [NextTrianglesCount],eax
    call    .write_info
    call    NextMdraw_all
    stretch_menu
    jmp    .end_var

  .nx3:
  ; zoom in
    movss xmm0,[scale]
    mulss xmm0,[scale_plus]
    movss [scale],xmm0
    jmp   .end_var

  .nx4:
  ; zoom out
    movss xmm0,[scale]
    mulss xmm0,[scale_minus]
    movss [scale],xmm0
    jmp   .end_var

  .nx5:
  ; tex map
  ; bump, texture - spherical or planar mapping
    mov   eax,.tex_scale
    call  .calc_bumpmap_coords
    jmp   .end_var

  .nx6:
  ; random directional lights
    call  make_random_lights
    call  normalize_all_light_vectors
    call  init_point_lights
    call  do_color_buffer
    call  init_envmap2
    jmp   .end_var

  .nx30:
 ; long pipe derives
 ; init work, depend segs cnt.
    movzx eax,[lp_quality]
    add   eax,2
    shl   eax,2
    mov   [long_pipe_one_seg_c],eax
    jmp   .end_var

  .nx28:
 ; long pipe derivesv
 ; init work, depend segs cnt.
    call  long_pipe_init
    jmp   .end_var
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
  .nx27:
    mov   al,[lpipe_flag]
    cmp   al,0
    je    .act
    cmp   al,1
    je    @f
    cmp   al,2
    jae   .lp_flg2
;    cmp   al,3
    xor   ebx,ebx
    mov   [NextPointsCount],ebx
    mov   [NextTrianglesCount],ebx
  @@:
    push  dword long_pipe_derv ;[derv_nodes_ptr]
    mov   ecx,[long_pipe_segs_c]
    lea   ecx,[ecx*3+1]
    push  ecx
    call  normalize_object1
    jmp   .end_var


  .lp_flg2:
       call    zero_flags
       mov     eax,'frea'           ; always 50000 elements as minimal
       call    free_mem_for_tp
       mov     [triangles_count_var],20000
       mov     [points_count_var],20000
       mov     eax,'alla'
       call    alloc_mem_for_tp1
       ; calculate long pipe
       mov     esi,[long_pipe_vert_ptr]   ;[points_rotated_ptr]
       mov     ecx,[long_pipe_segs_c]
       cmp     [lpcurve_tp],0   ; bspline or bezier long pipe ?
       je      @f
       lea     ecx,[ecx*3-2]
       jmp     .bspl
      @@:
       dec     ecx
    .bspl:
       ; calc long pipe
       imul     ecx,[long_pipe_one_seg_c]
       mov      eax,9      ; rotary count per one turn
       movzx    edx,[tolerancy_flag]
       imul     edx,6
       cvtsi2ss xmm0,edx   ; radius according approximation tolerancy flag

       mov    ebx,[triangles_ptr]
       mov    edi,[points_r_ptr]
; in:  esi  - ptr to curve vertices - middle points of pipe
;      ecx  - curve vertices count
;      eax  - rotary steps count as integer
;      xmm0 - radius, lowest dword float
;      ebx  - ptr to triangles list
;      edi  - ptr to pipe vertices
; out: ecx  - triangles count
;      ebx  - vertices count

       call   do_long_pipe
       mov    [triangles_count_var],ecx
       mov    [points_count_var],ebx
       mov    eax,'firs'
       call   .calc_combo     ; no mem work  !!
       call   .write_info
       call   draw_menu
       jmp    .end_var
    .act:
   ;   xor     eax,eax
      call    active_object_do
      xor     eax,eax
      call    draw_menu
      jmp     .end_var

;++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
   .nx7:
; displaying models
    cls
    call   do_color_buffer
    jmp   .end_var

  .nx8:
  ; bumps  random/texture dependent
    call   calc_bumpmap
    jmp    .end_var

  .nx9:
  ; bumps  random/texture dependent
    movzx  eax,[tex_flag]
    or     eax,eax
    jne    @f
    call   generate_texture2    ; draw stripes
    jmp    .tex_end
  @@:
    cmp    eax,1
    jne    @f
    call   generate_texture3     ; draw xor
    jmp    .tex_end
  @@:
    cmp    eax,2
    jne    @f
;   mov      eax,tex_scale1
    movss  xmm0,.tex_scale  ;eax
;    call    do_fog
    call   do_mandel_tex
    jmp    .tex_end
  @@:
    call   generate_texture1     ; white area

  .tex_end:
    mov      edi,bump_map
    call     calc_bumpmap
    call     init_point_lights
    jmp      .end_var

   .nx11:   ; process save
;  .nx58:
    ; do counter work

    mov    edi,object_cnt
    mov    esi,save_flag
    movzx  ebx,byte[esi]
    imul   ebx,12
    mov    eax,Bfile_name + 6 ;asc_file_name
    movzx  edx,byte[edi]
    add    eax,ebx
    mov    [eax],dl
    inc    edx
    mov    eax,'A'
    cmp    edx,'Z'
    cmove  edx,eax
    mov    [edi],dl
    movzx  eax,byte[esi]
    shl    eax,2
    add    eax,save_procs
;    or     eax,eax
;    jnz    @f
;    push   [triangles_count_var]    ; pushes prevent crash in
;    push   [points_count_var]       ; above 65535 vertices or tris
;    call   dword[eax]               ; situation
;    pop    [points_count_var]
;    pop    [triangles_count_var]
;    jmp    .end_var
   @@:
    call   dword[eax]
    jmp    .end_var

  .nx13:
  ; do displacement
    pushad
    call   apply_displacement_from_tex
    popad
    call   .prepare_object
    jmp    .end_var

  @@:
  .nx14:
  ; do teslation
    xor    eax,eax
    xor    ebx,ebx
    call   triangulize_all_faces ;triangulize_faces
; out:           esi - new triangles ptr
;                edi - new vertices ptr
;                ecx - new vertices count
;                ebx - new tris count

    cmp     [tes_mod_flag],0      ; check if teslate area ?
    jne     .not_area             ; if zero - not 0 t, 1 - w
    cmp     [td_wp_flag],1        ; positive Z only  ?
    je      .skpp
  .not_area:
    push    esi edi ebx
    mov     [points_count_var],ecx
    mfree   [points_r_ptr]
    mfree   [triangles_ptr]
    pop     [triangles_count_var] [points_r_ptr]  [triangles_ptr]
    call    .calc_combo
    jmp     .end_var

  .skpp:
    push    esi edi ebx
    mov     edx,ecx
    mov     ecx,ebx
    mov     eax,esi
    mov     ebx,edi
;    push    esi edi ecx
    call    .remove_unused_verticesB
    mov     [points_count_var],ecx

    pop     [triangles_count_var] [points_r_ptr]  [triangles_ptr]
    mov     eax,'frea'   ; free all
    call    free_mem_for_tp
  ;  pop     [triangles_count_var] [points_r_ptr]  [triangles_ptr]

    xor     eax,eax      ; no alloc for tp
    call    alloc_mem_for_tp1
    mov     eax,'firs'   ; no mem work
    call    .calc_combo

    call    .remove_non_tri
    call    rem_cracks
    jmp     .end_var

  .nx15:
  ; current object
    call    active_object_do
    jmp     .end_var

  .nx16:
 ; random point light position
 ; and plane equation
    call    random_point_light_position
    call    normalize_plane_equation
    jmp     .end_var

  .nx19:
  ; transparent displacement color
    cmp     [disp_col_flag],0
    jne     @f
    mov     [displ_transparent_col],0x00ffffff
  @@:
    cmp     [disp_col_flag],1
    jne     @f
    xor     eax,eax
    mov     [displ_transparent_col],eax
  @@:
    jmp     .end_var

  .nx56:   ; submit changes
    call      .write_info
    call      NextMdraw_all
    xor       eax,eax
    call      draw_menu
    mov       [do_submit],1
    jmp       .end_var

  .nx21:
 ; ********check if draw bezier surfaces******************************
 ;********************************************************************
     mov     eax,1
     call    zero_flags
     xor     ebx,ebx
     mov     [NextPointsCount],ebx
     mov     [NextTrianglesCount],ebx
     mov     bl,[bezier_flag]
     or      bl,bl
     jz      .act1

     lea     esi,[bez_patch_count]
     lea     edi,[bez_nodes_count]
     lea     eax,[derv_rect_ptr]
     lea     edx,[derv_nodes_ptr]
   .do_bez:
     cmp     bl,1
     jne     @f
     mov     dword[eax],tpot_rect
     mov     dword[edx],tpot_nodes
     mov     word[esi],32
     mov     word[edi],306
     jmp     .forw_bez
   @@:
     cmp     bl,2
     jne     @f
     mov     dword[eax],tcup_rect
     mov     dword[edx],tcup_nodes
     mov     word[esi],26
     mov     word[edi],251
    jmp     .forw_bez
   @@:
     cmp     bl,3
     jne     @f
     mov     dword[eax],tspoon_rect
     mov     dword[edx],tspoon_nodes
     mov     dword[esi],16
     mov     dword[edi],256
     jmp     .forw_bez

   @@:
     cmp     bl,4
     jne     .act1
     mov     dword[eax],ffd_rect
     mov     dword[edx],ffd_nodes
     mov     word[esi],6
     mov     word[edi],56
  .forw_bez:

;   always   50000 elements allocation as minimal !!
     mov       [triangles_count_var],30000
     mov       [points_count_var],30000
     mov       eax,'frea'
     call      free_mem_for_tp
     mov       eax,'alla'
     call      alloc_mem_for_tp1
 ;    call      bezier
     jmp       .end_var


;---------------------------------------------------------------------
;------------------------end bezier surfaces routines-----------------
;---------------------------------------------------------------------

   .act1:

     or    eax,-1
     mov   [edit_particle_no],eax
     mov   [ed_bpatch.derive_no],ax
     call  active_object_do
     jmp   .end_var

  .nx57:

     mov      edi,ffd_nodes
     mov      esi,ffd_nodes_intial
     mov      ecx,56*3
     cld
     rep      movsd
     lea      esi,[NextMsub]
     lea      edi,[NextMxadd]
     mov      ecx,17
     rep      movsw

     call      .write_info
     call      NextMdraw_all
     xor       eax,eax
     call      draw_menu
     jmp       .end_var

   .nx64:

      push    [triangles_ptr]
      call    from_tex
      pop     eax
      cmp     eax,[triangles_ptr]
      je      .end
      xor     ecx,ecx
      mov     ebx,11b
   ;  bts     ecx,0          ; check if in teslate area
      bts     ecx,3          ; from tex mark
      mov     eax,0.0035     ; this value sholud be
                             ; image/object size dependent !!
                             ; Thinka about improve !!
      call    remove_redundant_vert_ch    ; merge verts
      call    remove_non_tri
      call    .calc_combo
      call    .write_info
      or      eax,-1
      call    draw_menu
      jmp     .end_var

  .nx62:
      call    do_deformation_normals_depend
      call    .calc_combo
      call    .write_info
      or      eax,-1
      call    draw_menu
      jmp     .end_var

  .nx61:
     movzx    eax,[rph_bump_flag]
     cvtsi2ss xmm1,eax
     movlps   xmm0,[norm_dev2]
     shufps   xmm1,xmm1,0
     mulps    xmm0,[f3]
     mulps    xmm0,xmm1
     movlps   [norm_dev],xmm0
     jmp      .end_var

  .nx20:
  ; displacement factor
    movzx ecx,[disp_fac_flag]
    inc   ecx
    mov   eax,3400
    shl   eax,cl
    mov   [displac_div],eax
;   jmp   .end
  .end:
    mov   [menu_button_number],0
    mov   esp,ebp
    pop   ebp

ret


;******************************************************
;*****************                      ***************
;*****************  Various procedures  ***************
;*****************                      ***************
;******************************************************
;=======================================================
; some long pipe work
pipe_A:
       ;   push  ebp
       ;   mov   ebp,esp
       ;   sub   esp,10

          call       rotate_long_pipe_derv   ; rotate derives, scale
          or         edx,-1                                   ; and translate on vector
          mov        eax,[edit_particle_no]
          cmp        eax,edx
          je         @f

          movd       xmm0,dword[edit_end_x]
          movd       xmm1,dword[edit_start_x]
          xorps       xmm2,xmm2
          punpcklwd  xmm0,xmm2
          punpcklwd  xmm1,xmm2
          psubd      xmm0,xmm1
          cvtdq2ps   xmm0,xmm0

          dec        eax
          shl        eax,2
          lea        eax,[eax*3]
          add        eax,long_pipe_derv_rotated
          movlps     xmm1,[eax]
          addps      xmm1,xmm0
          movlps     [eax],xmm1

        @@:
          mov    edx,[long_pipe_vert_ptr]
          mov    eax,[long_pipe_one_seg_c]
          mov    ebx,[long_pipe_segs_c]   ;segments count
          cmp    [lpcurve_tp],0
          je     @f
          lea    ebx,[ebx*3]
        @@:
          mov    ecx,long_pipe_derv_rotated
          mov    eax,[long_pipe_one_seg_c]

          push   eax
          push   ebx
          movzx  esi,[lpcurve_tp]
          call   calc_long_curve ;Bsplines or bezier curves
          mov    [lp_lenght],ecx
          pop    ebx
          pop    eax
          imul   eax,ebx

          mov    [points_count_var],eax
          mov    [triangles_count_var],3

             ;  draw_vertices
          mov       esi,[long_pipe_vert_ptr]  ;[points_rotated_ptr]
          mov       ecx,[points_count_var]
          movzx     edx,[xres_var]

          xorps      xmm3,xmm3
          movd      xmm4,[xres_vard]
          punpcklwd xmm4,xmm3
          cmp       [lpcurve_tp],0
          je        @f
          mov       eax,[long_pipe_one_seg_c]
          sub       ecx,eax
          sub       ecx,eax
        @@:
          mov       eax,3
          movd      xmm5,eax
          shufps    xmm5,xmm5,0
          movd      xmm4,[xres_vard]
          xorps      xmm3,xmm3
          punpcklwd xmm4,xmm3
          paddd     xmm3,xmm5
          psubd     xmm4,xmm5
          pcmpeqd   xmm7,xmm7
        .again_vertex:
          movups    xmm0,[esi]
          cvtps2dq  xmm0,xmm0
          movaps    xmm7,xmm0
          movaps    xmm6,xmm0
          pcmpgtd   xmm7,xmm4 ;,xmm0
          pcmpgtd   xmm6,xmm3 ;,xmm0
          xorps      xmm7,xmm6
          pmovmskb  eax,xmm7
          cmp       al,-1
          jne       @f

          sub       esp,8
          movlps    [esp],xmm0
          pop       eax ebx
          imul      ebx,edx
          add       ebx,eax
          shl       ebx,2
          add       ebx,[screen_ptr]
          movlps    [ebx],xmm7
          lea       ebx,[ebx+edx*4]
          movlps    [ebx],xmm7
        @@:                         ;  skip vertex
          add       esi,12
          loop      .again_vertex


          ; in esi - derives vertices, each derive 4 vertices,
          ;         each derive vertex 3xdword float
          ;    ecx - derives count
          ;    edi - screen buffer ptr
          ;    eax - screen width
          ; derives list must be scaled and translated into screen coords
          mov      esi,long_pipe_derv_rotated
          mov      ecx,[long_pipe_segs_c]
          lea      ecx,[ecx*3]
          mov      edi,[screen_ptr]
          movzx    eax,[xres_var]
          call     draw_long_pipe_derv_lines

          movzx    eax,[xres_var]
          movzx    ebx,[yres_var]
          mov      ecx,[long_pipe_segs_c]
          lea      ecx,[ecx*3]
          mov      edx,[screen_ptr]
          mov      esi,long_pipe_derv_rotated
          mov      edi,[edit_buf_ptr]
          call     write_edit_bars_vert  ; write handlers to derives

    ;      mov      esp,ebp
    ;      pop      ebp

ret
;===============================================================
prompt_proc:
; some text info on top bar
    push   ebp
    mov    ebp,esp
    pushad
    push   dword[ebp+8]
    xor    eax,eax          ; clear draw buffer
    mov    edi,prompt_screen
    mov    ecx,PROMPTX * PROMPTY
    cld
    rep    stosd
;   eax - x * 65536 + y -> where to display
;   ebx - pointer to character table
;   ecx - size x * 65536 + size y -> size of scr buffer
;   esi - pointer to ASCIIZ string to display
;   edi - pointer to scr buffer
    mov    eax,5 shl 16 + 5
    mov    ebx,font_table + 62 ;  /fonttab2 + 62
    mov    ecx,PROMPTX shl 16 + PROMPTY
    pop    esi
    mov    edi,prompt_screen
    mov    edx,16   ; / 9
    call   write_text1

    pop_abi_regs
    invoke StretchDIBits,[hdc],1,1,PROMPTX,PROMPTY,0,0,PROMPTX,PROMPTY,prompt_screen,Pbmi,0,SRCCOPY
    push_abi_regs
    popad
    mov    esp,ebp
    pop    ebp
ret 4
;==============================================================
; rendering procedure commands
rend_com:

   push    ebx edi esi
   push    ebp
   mov     ebp,esp
   sub     esp,20

   .scr    equ dword[ebp-4]
   .xres   equ dword[ebp-8]
   .yres   equ dword[ebp-12]
   .nextM  equ dword[ebp-16]



   mov     esi,[screen_ptr]
   mov     edx,xres_var
   movzx   ebx,word[edx]
   movzx   ecx,word[edx+2]
   mov     .scr, esi
   mov     .xres, ebx
   mov     .yres, ecx
   or      eax,-1         ;
   mov     edi,[edit_buf_ptr]
   mov     ecx,.yres
   imul    ecx,.xres
   cld
   rep     stosd

          cmp     [blur_flag],1
          jne     @f
          xor     eax,eax          ; clear draw buffer
          mov     edi,.scr
          mov     ecx,.yres
          imul    ecx,.xres
          cld
          rep     stosd
        @@:

    cmp     [lpipe_flag],1 ;   long pipe cause
    jne     .no_pipe_edit
    call    pipe_A
    jmp     .no_draw

 .no_pipe_edit:

    stdcall g_draw
    call    write_info
 .no_draw:
    cmp     [edit_flag],0  ; edition - vert, face and edge
    je      .skip_ed
    call    write_edit_bars


  .skip_ed:
    movzx    eax,[ccounter_inc]
    ; if custom rotate
    mov      esi,main_rotary
    cmp      [lpipe_flag],1
    je       .custom
    mov      cl,[rotary_flag]
    cmp      cl,3
    je       .custom
    xor      ebx,ebx
    cmp      [edit_flag],0
    cmovne   eax,ebx
    shl      cl,3
    shl      eax,cl
    xorps     xmm6,xmm6
    movd     xmm7,eax
    punpcklbw xmm7,xmm6
    punpcklwd xmm7,xmm6
    jmp       .end_rot_inc


  .custom:       ; custom rotate
    push  [custom_obj_angle]
    pop   eax
    and   eax,0x00ff00ff
    mov   ebx,eax
    shr   ebx,16
    mov   dword[esi],ebx
    mov   dword[esi+4],eax
    xorps  xmm7,xmm7

  @@:
  .end_rot_inc:

    pcmpeqd xmm0,xmm0
    movups  xmm1,[esi]
    paddd   xmm1,xmm7
    psrld   xmm0,24
    andps    xmm1,xmm0
    movhlps xmm2,xmm1
    movlps  [esi],xmm1
    movss   [esi+8],xmm2
; draw image
    mov     eax,.xres
    mov     edx,.yres
    pop_abi_regs
;    cmp       [stencil_s_flag],0
;    je        @f
;    mov       ebx,[stencil_shd_A_light_ptr]
;    mov       .scr,ebx
;   @@:

    invoke  StretchDIBits,[hdc],0,30,eax,edx,0,0,eax,edx,.scr ,bmi,0,SRCCOPY
    push_abi_regs
  ;  invoke  BitBlt,[hdc],0,30,eax,ebx,[screen_ptr],bmi,0,SRCCOPY
    stretch_menu
    movzx   eax,[draw_flag]
    shl     eax,1
    add     eax,shd_model_addr
    movzx   eax,word[eax]
    add     eax,sh_model
    prompt  eax
    mov     esp,ebp
    pop     ebp
    pop     esi edi ebx

ret

;=============================================================================
active_object_do:
    pushad
    push   ebp
    mov    ebp,esp
    .mem_hint equ [ebp-4]

    push   eax
    xor    eax,eax
    call   zero_flags
    mov    [NextPointsCount],eax ; disable next mesh
    mov    [NextTrianglesCount],eax
    call   zero_flags  ; zero colided edges and chunks count
    call   write_info
    xor    eax,eax
    call   draw_menu
    cmp    [hrt_flag],1
    jne    @f
    call   read_hrt
    mov    dword .mem_hint,'firs'   ; mark you dont want mem opertaions
    jmp    .prep
  @@:
    cmp    [hrt_flag],2
    jne    @f
    call   load_tetrahedron
    mov    dword .mem_hint,'firs'   ; mark you dont want mem opertaions
    jmp    .prep
  @@:
    mov    edx,.mem_hint
    mov    eax,'alla'    ; free all, alloc all
    cmp    edx,'firs'    ; - first allocation  ??
    cmove  eax,edx
    cmp    [file_ext_flag],0
    je     @f
    push   eax
    call   read_asc_tp_variables        ; asc
    pop    eax
    call   alloc_mem_for_tp1
    call   read_asc
    jmp    .prep
  @@:
    push   eax
    mov    ebx,[FileSize]
    mov    eax,[File_ptr]
    xor    edx,edx  ; no chunks read
    call   read_tp_variables1        ; 3ds
    mov    [points_count_var],ecx
    mov    [triangles_count_var],ebx
    pop    eax
  ;  mov    eax,'firs'
    call   alloc_mem_for_tp1

; read from 3ds file
;in:  eax - ptr to triangles
;     ebx - ptr to vertices
;     ecx - ptr to file begin
;     edx - ptr to file end
;out: ecx - points (vertices) count
;     edx - triangles count

    mov    eax,[triangles_ptr]
    mov    ebx,[points_r_ptr]
    mov    ecx,[File_ptr]
    call   read_from_file     ; 3ds
    mov    [EndFile],ebx
  .prep:

    mov    eax,.mem_hint  ;  'firs'  ->  no mem work
  ;  mov    eax,'firs'
    call   calc_combo
  .end:
   mov     esp,ebp
   pop     ebp
   popad
ret
;===============================================================
zero_flags:   ; zero some flags
  ;  xor     ebx,ebx
  ;  mov     [NextPointsCount],ebx
  ;  mov     [NextTrianglesCount],ebx
    mfree   [inner_vert_ptr]
    mfree   [edges_intersect_ptr]
    xor     eax,eax
;    invoke  VirtualFree,[inner_vert_ptr] , 0,  MEM_RELEASE
    mov     [inner_vert_ptr],eax
    mov     [inner_vert_flag],al
;    invoke  VirtualFree,[edges_intersect_ptr],0,MEM_RELEASE
    mov     [edges_intersect_ptr],eax
    mov     [mark_coll_ed_flag],al
ret
;======================================================================
long_pipe_init: ; calc long pipes control points
                ; segments count depend
    pushad
    movzx eax,[lpsegs_flag]
    mov   ecx,eax
    mov   ebx,2
    shl   ebx,cl
    xor   edx,edx
    mov   [long_pipe_segs_c],ebx
    mov   esi,long_pipe_derv_init
    mov   edi,long_pipe_derv+12
    mov   ecx,ebx ;[long_pipe_segs_c]
    lea   ecx,[ecx*3]
    add   ecx,4
    call  init_long_pipe_derives
    popad
ret
;=================================================================
prepare_object:
; prep object to display
    push    ebp
    mov     ebp,esp
    sub     esp,20
    .edg    equ dword[ebp-4]
    .tri_ch equ dword[ebp-8]
    .t_ptr  equ dword[ebp-12]

    push   dword [points_r_ptr]
    mov    ecx,[points_count_var]
    push   ecx
    call   normalize_object1
    call   init_triangles_normals
    call   init_point_normals
    xor    eax,eax
    call   do_edges_list_ch    ; sort and detect chu inside
 ;  mov   [edges_count],ecx
    mov    eax,[tex_scale]
    call   calc_bumpmap_coords

    mov   esp,ebp
    pop   ebp
ret

;=====================================================================
update_flags_after_keypress:
  ;   in ax - wparam

     pushad
     mov   esi,menu_data
   @@:
     cmp   [esi+29],al
     je    .updat
     cmp   [esi+30],al
     je    .updat
     add   esi,31
     cmp   word[esi],-1
     jnz   @b
     jmp   .end
  .updat:
     mov   al,byte[esi+22]
     inc   al
     cmp   al,[esi+21]
     jne   @f
     xor   al,al
   @@:
     mov   [esi+22],al
     mov   ax,[esi+27]
     mov   [menu_button_number],ax
     xor    eax,eax
     call   draw_menu
   .end:
     popad
ret
;========================================================
rotate_normals:
   pushad
   push   ebp
   mov    ebp,esp
   sub    esp,124

   .nnx_mx  equ [ebp-36]
   .nnx_rot equ [ebp-44]
   .nsinx   equ [ebp-48]
   .ncosx   equ [ebp-52]
   .nsiny   equ [ebp-56]
   .ncosy   equ [ebp-60]
   .nsinz   equ [ebp-64]
   .ncosz   equ [ebp-68]

    .tn                    equ dword[ebp-124]
    .tnr                   equ dword[ebp-120]
    .pn                    equ dword[ebp-116]
    .pc                    equ dword[ebp-112]
    .tc                    equ dword[ebp-108]
    .points_r_ptr          equ dword[ebp-104]
    .triangles_ptr         equ dword[ebp-100]
    .points_rotated_ptr    equ dword[ebp-96]
    .pnr                   equ dword[ebp-92]
    .edges_ptr             equ dword[ebp-88]
    .nxpc    equ dword[ebp-84]
    .nxtc    equ dword[ebp-80]
    .rotary  equ dword[ebp-76]

    cld
    lea      esi, [triangles_normals_ptr]  ;[points_normals_ptr]  ;[points_count_var]
    lea      edi,.tn
    mov      ecx,10
    rep      movsd
    mov      .rotary,rotary

   mov     ebx,[NextPointsCount]
   mov     eax,[NextTrianglesCount]
   mov     .nxpc,ebx
   mov     .nxtc,eax
   mov     esi,.pn           ; rotate normals
   mov     edi,.pnr
   mov     ecx,.pc  ;[points_count_var]
   lea     ebx,[matrix]
   call    .rotary

   mov     esi,.tn   ;[triangles_normals_ptr]           ; rotate normals
   mov     edi,.tnr  ;[triangles_normals_rotated_ptr]
   mov     ecx,.tc   ;[triangles_count_var]
   lea     ebx,[matrix]
   call    .rotary

    xor      eax,eax
    cmp      .nxpc,eax   ;.nxpc    ; Next mesh custom scale
    je       .nno_next

    xorps      xmm3,xmm3
    mov       eax,[NextRotat]
    sub       eax,dword  [NextRotatZero]
    movd      xmm7,eax
    punpcklwd xmm7,xmm3
    movq      .nnx_rot,xmm7

    cld
    lea    esi,.nnx_rot
    lodsd
    mov    ebx,eax
    lodsd
    xor    edx,edx
    lea    edi,.nnx_mx
    call   make_matrixx

    mov    eax,.tc
    mov    ecx,.nxtc
    sub    eax,ecx   ;.nxpc
    lea    eax,[eax*3]
    shl    eax,2
         ; rotate tris normals
    mov    edi,.tnr  ;[triangles_normals_rotated_ptr]
    add    edi,eax
    mov    esi,edi
    lea    ebx,.nnx_mx
    call   .rotary
    ; next points normals
    ; next p. nr. rotated
    mov     edi,.pnr  ;[points_normals_rotated_ptr]
    mov     ecx,.nxpc
    mov     eax,.pc
    sub     eax,.nxpc
    lea     eax,[eax*3]
    shl     eax,2
    add     edi,eax
    mov     esi,edi
    lea     ebx,.nnx_mx
    call    .rotary
  .end:
 .nno_next:
   mov    esp,ebp
   pop    ebp
   popad

ret

;=====================================

;=====================================

bezier:

        .ver_ffd_cnt  equ dword[ebp-4]
        .tri_ffd_cnt  equ dword[ebp-8]
        .cur_nodes    equ dword[ebp-12]
        .mx_ptr       equ dword[ebp-16]
        .bez_cnt      equ dword[ebp-20]

    push        ebp
    mov         ebp,esp
    sub         esp,20

    movzx     ecx,[bez_nodes_count]      ;*************************************
    mov       esi,[derv_nodes_ptr]       ;*************************************
    mov       edi,ffd_nodes_rot          ;***Bezier patches work
    mov       ebx,matrix_scaled          ;*************************************
    call      rotary                     ;*************************************
    cvtdq2ps  xmm3,[xxadd]
    andps     xmm3,[zero_hgst]
    movzx     ecx,[bez_nodes_count]
    mov       ebx,ffd_nodes_rot
  @@:
    movups    xmm1,[ebx]
    addps     xmm1,xmm3
    movups    [ebx],xmm1
    add       ebx,12
    loop      @b
  .no_tr:

   ; bezier patches verts (and tris)

     movzx   ecx,[bez_patch_count]
     mov     .cur_nodes,ffd_nodes_rot
     mov     edi,[points_rotated_ptr]
     mov     ebx,[triangles_ptr]
     mov     esi,[derv_rect_ptr]
     xor     edx,edx
     mov    .ver_ffd_cnt,edx    ; counters
     mov    .tri_ffd_cnt,edx

     mov    .bez_cnt,ecx
     xor     ecx,ecx
  .Loop_ffd: ;  bezier patches
     push    ecx
     mov     ecx,16
     movd    xmm0,edi
     mov     edi,ffd_nodes_unpck
     cld
   @@:
     xor     eax,eax
     lodsw
     imul    eax,12
     add     eax,.cur_nodes ;ffd_nodes_rot
     xchg    esi,eax
     movsd
     movsd
     movsd
     xchg    eax,esi
     loop    @b
     push    esi

     mov     esi,ffd_nodes_unpck
     mov     edi,nodes_aligned
     mov     ecx,3
   .alig:
     push    ecx
     push    esi
     mov     ecx,16
   @@:
     movsd
     lodsd
     lodsd     ;  add  esi,8
     loop    @b
     pop     esi
     pop     ecx
     lodsd     ;  esi + 4
     loop    .alig

     push    ebx
     mov     esi,nodes_aligned
     movd    edi,xmm0
     mov     edx, 8 shl 16 + 8
     call    bezier_surface   ; one patch

     add    .ver_ffd_cnt,ecx ;72  ; ecx  ; renew vert cnt
     add    .tri_ffd_cnt,edx ;120  ; 105 - tri count pre one patch



     pop     ebx
     mov     eax,edx
     imul    eax,12
     add     ebx,eax  ;120*12  ;120*12


     pop     esi     ; rect ptr
     mov     eax,ecx
     pop     ecx

     push    ebx

 ;    mov     eax,72
     imul    eax,ecx   ; .bez_cnt
 ;    mov     edx,120*3   ; eax
     lea      edx,[edx*3]
   @@:
     add     [ebx],eax
     sub     ebx,4
     dec     edx
     jnz     @b

     pop     ebx

    ; esi - derives
     inc     ecx
     cmp     ecx,.bez_cnt
     jnz     .Loop_ffd         ; last !!

     push    .ver_ffd_cnt
     pop     [points_count_var]
     push    .tri_ffd_cnt
     pop     [triangles_count_var]

     mov       esi,[points_rotated_ptr]
     mov       edi,[points_r_ptr]
     mov       eax,200.0
     movd      xmm0,eax
     shufps    xmm0,xmm0,11001111b
     mov       ecx,[points_count_var]
  @@:
     movups    xmm1,[esi]
     addps     xmm1,xmm0
     movups    [esi],xmm1
     movups    [edi],xmm1
     add       edi,12
     add       esi,12
     loop      @b

   .no_bz:

  ;    mov       eax,0.0001
  ;    mov       edx,0.03
  ;    movd      xmm0,edx
  ;    shufps    xmm0,xmm0,11000000b   ; normal vector tolerancy
      call      init_triangles_normals
      call      init_point_normals
      mov       ebx,11b
;      xorps     xmm2,xmm2
;      mov       ecx,111b
;      cmp       [Z_care_flag],0
;      cmovne    ebx,ecx              ; button to non chck if in teslate are to do!!
      xor       ecx,ecx
  ;    bts       ecx,0                ; check if in teslate area
  ;    bts       ecx,1                ; chck normal vect of vert
  ;    bts       ecx,2                ; one chunk merging - edx chu No
     call      remove_redundant_vert_ch
     call      init_triangles_normals
     call      init_point_normals
     xor       eax,eax
     call      do_edges_list_ch    ; sort and detect chu inside
     mov       eax,[tex_scale]
     call      calc_bumpmap_coords
     mov        esp,ebp
     pop        ebp
ret
;=================================================================
rotate_pointsA:
   ;in  ebx - scaled rotary matrix ptr
   push   ebp
   mov    ebp,esp
   and    ebp,-16
   sub    ebp,160
   sub    esp,320


    .points_count_var      equ dword[ebp-48]
    .triangles_count_var   equ dword[ebp-44]
    .points_r_ptr          equ dword[ebp-40]
    .triangles_ptr         equ dword[ebp-36]
    .points_rotated_ptr    equ dword[ebp-32]
    .pnr                   equ dword[ebp-28]
    .edges_ptr             equ dword[ebp-24]

    .area_counter          equ dword[ebp-8]
    .tri_no                equ dword[ebp-4]

    .mid_vert    equ [ebp-64]
    .mx_ptr      equ dword[ebp-68]
    .ptr         equ dword[ebp-72]
    .NxBendDerv  equ dword[ebp-76]
    .bez_cnt     equ dword[ebp-80]
    .scale3      equ [ebp-96]
    .zer_h       equ [ebp-112]
;    .rotary      equ dword[ebp-116]
    .scale_brd   equ [ebp]
    .NxCrCns     equ [ebp+16]
    .scale_ben   equ [ebp+32]
    .vert_cnt    equ [ebp+48]
    .vert_offs   equ dword[ebp+52]
    .nnx_rot     equ qword[ebp+56]
    .onedtwo     equ [ebp+64]
    .chu_ptr     equ dword[ebp+104]
    .curr_indexes  equ dword[ebp+108]  ;    .ver_ffd_cnt
    .next_flag     equ byte[ebp+112]
    .derv_vertNx   equ dword[ebp+116]  ; 48 bytes
    .nnx_mx        equ [ebp+120]
    .rotary        equ dword[ebp-116]
    .from_area_ptr equ dword[ebp-120]
    .area_indexes  equ dword[ebp-124]

    cld
    lea      esi,[points_count_var]
    lea      edi,.points_count_var
    mov      ecx,7
    rep      movsd

;    mov    .rotary,rotary


    mov      .mx_ptr,ebx              ; init some locals
    movaps   xmm2,[zero_hgst]
    movaps   .zer_h,xmm2
    xorps    xmm1,xmm1
    movss    xmm0,[scale]
    mov      eax,3
    cvtsi2ss xmm2,eax
    movlps   xmm1,[NextCurvConst]
    shufps   xmm0,xmm0,11000000b
    shufps   xmm2,xmm2,11110011b
    cvtdq2ps xmm1,xmm1
    mov      al,[NextMed_flag]
    movaps   .scale_brd,xmm0
    movlps   .NxCrCns,xmm1
    mov      .NxBendDerv,NextBendDerv
    movaps   .scale_ben,xmm2
    mov      .next_flag,al

    cmp     [bezier_flag],0
    je      .no_bz
    call    bezier
    jmp     .end

                    ;****************************
                    ;end Bezier patches fragment
.no_bz:             ;****************************

     mov       ebx,.mx_ptr  ;[matrix_scaled]
     mov       ecx,.points_count_var
     mov       esi,.points_r_ptr
     mov       edi,.points_rotated_ptr
     call      rotary

     movzx     eax,[NextScale]
     movzx     ebx,[NextScaleZero]
     sub       eax,ebx
     movd      xmm1,[NextScaleXY]
     movd      xmm2,[NextScaleXYZero]
     xorps      xmm0,xmm0
     punpcklwd xmm1,xmm0
     punpcklwd xmm2,xmm0
     psubd     xmm1,xmm2
     cvtdq2ps  xmm1,xmm1

  ;   xor       eax,eax
     cmp       .next_flag,0
     jne       @f
     cmp       [ffd_flag],0
     je        @f
    ; xm0, xm3 - mid vert         ; whole ffd
    ; xm6   - scale
     movss     xmm6,[scale]
     xorps     xmm0,xmm0
     xorps     xmm3,xmm3
     shufps    xmm6,xmm6,0
     mov       eax,.points_rotated_ptr
     mov       ecx,.points_count_var
     call      ffd
    @@:


       mov        ecx,200
       cvtsi2ss   xmm3,ecx
       rcpss      xmm3,xmm3
       shufps     xmm3,xmm3,11000000b
       shufps     xmm4,xmm4,11000000b

       cvtsi2ss   xmm2,eax
       shufps     xmm2,xmm2,11000000b
       addps      xmm2,xmm1
       mulps      xmm2,xmm3
       addps      xmm2,[the_one]
       movaps     .scale3,xmm2

       mov       eax,[NextRotat]
       sub       eax,dword [NextRotatZero]
       movd      xmm7,eax
       xorps      xmm6,xmm6
       punpcklwd xmm7,xmm6
       movq      .nnx_rot,xmm7

       cld
       lea     esi,.nnx_rot
       lodsd
       xchg    ebx,eax
       lodsd
       xor     edx,edx
       lea     edi,.nnx_mx
       call    make_matrixx
     @@:

 ;---------------------------------
 ;------------ /next/ edition work
 ;---------------------------------

    or       ebx,-1
    mov      .tri_no,ebx
    mov      al,.next_flag
    cmp      al,1
    je       .next
    cmp      al,3
    je       .whole
    cmp      al,4
    je       .from_area
    cmp      al,2
    jne      .end
    mov      eax,[curr_chunk]
    cmp      eax,ebx
    je       .end
    or       eax,eax
    jz       .end
    cmp      [chunks_count],1
    je       .end
    mov      esi,[chunks_desc_ptr]
    cmp      esi,ebx
    je       .end
    jmp      .chunk


 .from_area:
    xor      edi,edi             ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
 .write_area_list:               ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
    push     edi                 ;Next edit - from tess area ;
    cvtdq2ps xmm3,[xxadd]        ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
    movups   xmm0,[tri_area_x1]  ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
    movlhps  xmm3,xmm3
    mov      esi,.points_rotated_ptr
    subps    xmm0,xmm3
    mov      ecx,.points_count_var
    xor      edx,edx
    movhlps  xmm1,xmm0
    mov      .area_counter,edx
    mov      ebx,.from_area_ptr
    cld
  .count:
    movups   xmm2,[esi]
    movaps   xmm3,xmm2
    movaps   xmm4,xmm2
    cmpltps  xmm2,xmm0
    cmpltps  xmm3,xmm1
    xorps    xmm2,xmm3
    movmskps eax,xmm2
    and      al,11b
    cmp      al,11b
    jne      .no_in_a
    inc      edx
    or       edi,edi
    jz       .no_in_a
    movups   [ebx],xmm4
    add      ebx,12
    push     edi
    mov      edi,.curr_indexes
    mov      eax,.area_counter
    stosd
    mov      .curr_indexes,edi
    pop      edi
  .no_in_a:
    inc      .area_counter
    add      esi,12
    loop     .count
    pop      edi
    inc      edi
    cmp      edi,1
    jne      .skip_malloc

    or       edx,edx
    jz       .end
    mov      ebx,edx
    add      ebx,20
    shl      ebx,2
    malloc   ebx
    mov      .area_indexes,eax
    mov      .curr_indexes,eax
    shl      ebx,2
    malloc   ebx
    mov      .from_area_ptr,eax  ; area verts
    jmp      .write_area_list

  .skip_malloc:
    mov      .vert_cnt,edx
    mov      edi,edx                 ; - vert_count
    mov      edx,.from_area_ptr      ; - offset / address
;    cmp      [wrinkle_flag],1
;    je       .wrinkles
    jmp      .m_val

; bend
;     mov         eax,NextBend1        attempt for more precise
;     lea         edi,.derv_vertNx
;     xorps        xmm1,xmm1
;     mov         ecx,4
;   @@:
;     movd        xmm0,[eax]
;     punpcklwd   xmm0,xmm1
;     cvtdq2ps    xmm0,xmm0
;     movups      [edi],xmm0   ; x, y, z = 0
;     add         edi,12
;     add         eax,4
;     loop        @b

;     mov        eax,NEXT_CURV_NUMB
;     mov        ebx,1
;     lea        ecx,.derv_vertNx
;     mov        edx,NextBendDerv
;     xor        esi,esi
;     call       calc_long_curve

  .chunk:
    mov      eax,[curr_chunk]
    shl      eax,4
    add      eax,[chunks_desc_ptr]
    cmp      dword[eax+4],0
    jne      @f


     push    eax
     call    remove_non_tri
     mov     eax,.triangles_ptr
     mov     ebx,.points_r_ptr
     mov     ecx,[triangles_count_var]
     mov     edx,.points_count_var
     call    remove_unused_verticesB
     mov     [points_count_var],ecx
     mov     eax,'opt'
     call    do_edges_list_ch    ; sort and detect chu inside
     mov     eax,[tex_scale]
     call    calc_bumpmap_coords
     pop      eax

   @@:
                           ; mov eax,[chunks_desc_ptr]
    mov      ecx,[eax]     ; [eax]    - tri  count
    mov      edi,[eax+4]   ; [eax+4]  = edi - vert count in curr chun
                           ; [eax+8]  - vert offset
                           ; [eax+12] - tri offset
    mov      edx,dword[eax+8]
    imul     edx,12
    add      edx,.points_rotated_ptr
    jmp      .m_val
   .next:
    cmp     al,1
    jne     .whole
    mov     edi,[NextPointsCount]
    or      edi,edi
    jz      .end
    mov     edx,.points_count_var
    sub     edx,edi
    imul    edx,12
    add     edx,.points_rotated_ptr
    jmp     .m_val    ; make values

   .whole:
    cmp      al,3     ; whole object
    jne      @f
    mov      edx,.points_rotated_ptr
    mov      edi,.points_count_var
    mov      ecx,.triangles_count_var
  .m_val:
  @@:
    mov      .vert_offs,edx
    mov      .vert_cnt,edi


    push     edx  ;.vert_offs
    push     edi  ;.vert_cnt
    mov      eax,'ocen'      ;  only center translate - find max min also !!
    call     normalize_object1
   ;xm0, xm3 - mid vert
   ;xm6      - scale
    andps    xmm0,.zer_h
    movaps   .mid_vert,xmm0
    xor       eax,eax
    cmp       [ffd_flag],al
    je        @f
    movaps    xmm3,xmm0    ; mid
;   xmm6 - scale
;   xmm3 - center
    mov       eax,.vert_offs
    mov       ecx,.vert_cnt
    call      ffd
   @@:
    mov      ecx,.vert_cnt
    mov      edi,.vert_offs
    mov      esi,edi
    lea      ebx,.nnx_mx
    call     rotary
    mov      edi,.vert_offs
    xor      ecx,ecx
    mov      ecx,.vert_cnt
    rcpps    xmm7,.scale_brd
    mov      eax,[NextCurvConst]
    lea      eax,[eax*2-1]
    cvtsi2ss xmm6,eax
;    xor      ebx,ebx
;    or       edx,-1
;    cmp      [wrinkle_flag],1
;    cmove    ebx,edx                ;  ebx == marker
        ; xmm7 - brosdcasted scale  reciprocal
  @@:
    movups   xmm0,[edi]
    mulps    xmm0,xmm7
    movaps   xmm2,xmm0
    mulps    xmm2,.NxCrCns
    addps    xmm2,.NxCrCns
    minps    xmm2,xmm6
    xorps    xmm3,xmm3
    cvtps2dq xmm2,xmm2
    movd     eax,xmm2
    imul     eax,12
    add      eax,.NxBendDerv
    movlps   xmm3,[eax]
    mulps    xmm3,.scale_ben
    addps    xmm0,xmm3
    mulps    xmm0,.scale_brd
    mulps    xmm0,.scale3
    addps    xmm0,.mid_vert
    movlps   [edi],xmm0
    movhlps  xmm0,xmm0
    movss    [edi+8],xmm0
    add      edi,12
    loop     @b
  .chA:
    cmp      .next_flag,4
    jne      .end

    mov      ebx,.from_area_ptr
    mov      esi,.area_indexes
    mov      ecx,.vert_cnt
    cld
  .re_actual:
    lodsd
    imul     eax,12
    add      eax,.points_rotated_ptr
    xchg     esi,ebx
    mov      edi,eax
    movsd
    movsd
    movsd
    xchg     esi,ebx
    loop     .re_actual

    mfree    .from_area_ptr
    mfree    .area_indexes


 .end:

   add    esp,320
   pop    ebp

ret


;=======================================================================
ffd:
     ;*****************************
     ;*****************************
     ;Free form deformation ...
     ;*****************************
     ;*****************************
     ;*****************************
    push        ebp
    mov         ebp,esp
    sub         esp,115
    and         ebp,-16

;in:
;       eax -  start vertices list =
;                = vertex start offset
;       ecx -  vertices count to deform

;       xmm6 - scale
;       xmm3 - center

    .scale_brd      equ  [ebp-16]
    .onedtwo        equ  [ebp-32]
    .start_vert     equ  [ebp-36]
    .vert_cnt       equ  [ebp-40]
    .proc_call      equ  dword[ebp-44]
    .ffd_flag       equ  byte[ebp-47]
    .marker         equ  byte[ebp-48]
    .dest_vert      equ  [ebp-64]
    .ffd_center     equ  [ebp-80]
    .dest_vert_inti equ  [ebp-96]


    mov      .start_vert,eax
    mov      .vert_cnt,ecx
    lea      ebx,[ffd_scale]
    movaps   .scale_brd,xmm6
    movaps   [ebx],xmm6
    movaps   [ebx+16],xmm3
    movaps   .ffd_center,xmm3

    movzx    ecx,[ffd_flag]
    mov     .ffd_flag,cl
    mov      ecx,56
    mov      esi,ffd_nodes
    mov      edi,ffd_nodes_rot
    mov      ebx,matrix
    cmp      .ffd_flag,2
    jne      @f
    call     rotary
    mov      ecx,56
    mov      esi,ffd_nodes_intial
    mov      edi,ffd_nodes_intial_rot
    mov      ebx,matrix
    call     rotary
    mov      esi,ffd_nodes_rot
    mov      edi,esi

   @@:
  .ff2:

    movaps   xmm2,.scale_brd
    xor      eax,eax   ; - > MARKER
;   mov      eax,ffd_nodes_rot
    ;ffd_nodes_rot -> 1st dest -  ffd pralellpiped destination
    ;ffd_nodes_intial_rot -> sec destination
    movaps   xmm3,.ffd_center
    movaps   xmm4,[zero_hgst]
    andps    xmm3,xmm4
    andps    xmm2,xmm4
;    movaps   xmm7,[ffd_scale]
    orps     xmm2,[one_hgst_dd]

  .ag1:
    mov      ecx,56
  @@:
    movups   xmm0,[esi]
    mulps    xmm0,xmm2
 ;   mulps    xmm0,xmm7
    addps    xmm0,xmm3
    movups   [edi],xmm0
    add      esi,12
    add      edi,12
    loop     @b
    mov      esi,ffd_nodes_intial_rot
    mov      edi,esi
    inc      eax
    cmp      eax,1
    je       .ag1


     mov    eax,64
     mov    ecx,16
     cmp    .ffd_flag,2
     cmove  ecx,eax
     xor    edx,edx       ; marker
     mov    .marker,dl
     mov    edx,ffd_nodes_rot
     mov    esi,ffd_rect
     mov    edi,ffd_nodes_unpck
     cld
   @@:
     xor    eax,eax
     lodsw
     imul   eax,12
     add    eax,edx
     xchg   esi,eax
     movsd
     movsd
     movsd
     xchg   eax,esi
     loop   @b
     mov    esi,ffd_rect
     mov    edi,ffd_nodes_unpck_inti
     mov    edx,ffd_nodes_intial_rot
     mov    ecx,64
     inc    .marker
     cmp    .marker,1
     je      @b


     mov    ebx,4
     cmp    .ffd_flag,1
     mov    edx,1
     cmove  ebx,edx
     xor    eax,eax
     mov    .marker,al

     mov    esi,ffd_nodes_unpck
     mov    edi,nodes_aligned    ; minimum 16*16*3 bytes - in Bezier ffd volume cause
   .alig22:
     mov    ecx,3
   .alig2:
     push   ecx
     push   esi
     mov    ecx,16
     imul   ecx,ebx
   @@:
     movsd
     lodsd
     lodsd     ;  add  esi,8
     loop   @b
     pop    esi
     pop    ecx
     lodsd     ;  esi + 4
     loop   .alig2


     mov    esi,ffd_nodes_unpck_inti
     mov    edi,nodes_aligned_inti    ; minimum 16*16*3 byt
     inc    .marker
     cmp    .marker,1
     je     .alig22

     mov     ebx,1
     mov     eax,bezier_surface
     mov     ebx,bezier_volume
     cmp     .ffd_flag,2
     cmove   eax,ebx
     mov     .proc_call,eax

   mov       ebx,.start_vert  ;[points_rotated_ptr]
   mov       ecx,.vert_cnt    ;[points_count_var]
   mov       eax,2
   cvtsi2ss  xmm1,eax
   shufps    xmm1,xmm1,0
   rcpps     xmm1,xmm1
   movaps    .onedtwo,xmm1

 .llopA:                    ; free form modifier
   push      ecx
   movups    xmm0,[ebx]
   divps     xmm0,.scale_brd
   mulps     xmm0,.onedtwo
   addps     xmm0,.onedtwo
   ;xm0 0.0 - 1.0
   movaps    .dest_vert,xmm0
   movaps    xmm1,xmm0
   movhlps   xmm2,xmm0
   shufps    xmm1,xmm1,11111101b

    push      ebx
    cmp       .ffd_flag,2
    jne       @f
    mov       esi,nodes_aligned_inti    ; ffd_verts_rot
    lea       edi,.dest_vert_inti
    call      .proc_call  ;bezier_surface
  @@:
   movaps    xmm0,.dest_vert
   movaps    xmm1,xmm0
   movhlps   xmm2,xmm0
   shufps    xmm1,xmm1,11111101b
   mov       esi,nodes_aligned    ; ffd_verts_rot
   mov       eax,'offd'           ; only one vert
   lea       edi,.dest_vert
   call      .proc_call  ;bezier_surface
   movaps    xmm0,.dest_vert
   pop       ebx
   cmp       .ffd_flag,2
   je        @f
   subps     xmm0,.ffd_center
   movlps    [ebx],xmm0
   jmp       .ff1
  @@:
   movaps    xmm1,.dest_vert_inti
   subps     xmm0,xmm1
   movups    xmm3,[ebx]
   addps     xmm3,xmm0
   movlps    [ebx],xmm3
   movhlps   xmm3,xmm3
   movss     [ebx+8],xmm3
  .ff1:
  @@:

   add       ebx,12
   pop       ecx
   loop      .llopA

 .no_ffd_modify:

   add  esp,115
   pop  ebp
ret
;=======================================================
;==========================================
peel:
   pushad
   push  ebp
   mov   ebp,esp
   sub   esp,128+80
   and   ebp,-16
   sub   ebp,64


    .x_max                 equ dword [ebp-4]
    .x_min                 equ dword [ebp-8]
    .y_max                 equ dword [ebp-12]
    .y_min                 equ       [ebp-16]
    .th_no                 equ dword [ebp-20]
    .rplc                  equ dword [ebp-24]      ;  real_phg_line_col
    .bilf                  equ dword [ebp-28]      ;  r_phg_bf_line_z
    .glas                  equ dword [ebp-32]      ;  glass_line
    .gltl                  equ       [ebp-36]      ;  glass_tex_line
    .gtsl                  equ       [ebp-40]      ;  glass_tex_line_sl
    .gtsv                  equ       [ebp-44]      ;  glass_tex_line_sl_var
    .furl                  equ       [ebp-48]      ;  fur_real_phong_line_z
    .shdl                  equ dword [ebp-52]      ;  ray_shd_l
    .sli_var               equ dword [ebp-56]      ;  st_sl_var_line

    .coord3                equ [ebp-84]
    .coord2                equ [ebp-88]
    .coord1                equ [ebp-92]
    .esi_pee_call          equ dword[ebp-96]
    .line_call             equ dword[ebp-100]
    .dr_fl                 equ byte [ebp-101]

    .points_count_var      equ dword[ebp]
    .triangles_count_var   equ dword[ebp+4]
    .points_r_ptr          equ dword[ebp+8]
    .triangles_ptr         equ dword[ebp+12]
    .points_rot            equ dword[ebp+16]
    .pnr                   equ dword[ebp+20]
    .edges_ptr             equ dword[ebp+24]
    .edges_count           equ dword[ebp+28]
    .edge_s_d_ptr          equ dword[ebp+32]
    .screen_ptr            equ dword[ebp+36]
    .Zbuffer_ptr           equ dword[ebp+40]
    .slices_counter_ptr    equ dword[ebp+44]
    .slices_ptrs_buff_ptr  equ dword[ebp+48]
    .tex_points_f_ptr      equ dword[ebp+52]
    .zer_h                 equ [ebp+64]


    cld
    lea      esi,[sli_var]    ; copying some constans -
    lea      edi,.sli_var     ; horiontal line adresses
    mov      ecx,9            ; rendering procs
    rep      movsd

    lea      esi,[points_count_var]
    lea      edi,.points_count_var
    mov      ecx,14
    rep      movsd

    mov     .th_no,ebx
    mov     edx,.slices_ptrs_buff_ptr

    mov     eax,.gtsv
    mov     esi,edx
    movzx   ebx,[draw_flag]
    mov     .dr_fl,bl
    cmp     bl,19
    jne     @f
    mov     eax,.gtsl
    mov     esi,.Zbuffer_ptr
  @@:
    cmp     bl,18
    cmove   eax,.gltl
    cmp     ebx,17
    cmove   eax,.glas
    mov     .line_call,eax
    cmp     ebx,16
    jne     @f
    mov     eax,.bilf
    mov     esi,.Zbuffer_ptr
  @@:
    cmp     ebx,15
    cmove   eax,.rplc
    cmp     ebx,21
    jne     @f
    mov     eax,.furl
    mov     esi,.Zbuffer_ptr
  @@:
    cmp     ebx,100
    jne     @f
    mov     eax,.shdl
    mov     esi,.slices_ptrs_buff_ptr
  @@:
    mov     .line_call,eax
    mov     .esi_pee_call,esi ; zbuff / slices ptr buff

    movaps  xmm0,[zero_hgst]
    movaps  .zer_h,xmm0
    movzx   ebx,[yres_var]
    mov     eax,ebx
    shr     ebx,1
    movzx   edx,[xres_var]
    movzx   ecx,dx
    shr     edx,1
    xor     esi,esi

    cmp    .th_no,esi
    jne    @f
    mov    .y_min,esi
    mov    .x_min,esi
    mov    .y_max,ebx
    mov    .x_max,edx
    jmp    .skip_div
   @@:
    cmp    .th_no,1
    jne    @f
    mov    .y_min,esi
    mov    .x_min,edx
    mov    .x_max,ecx
    mov    .y_max,ebx
    jmp    .skip_div
   @@:
    cmp    .th_no,2
    jne    @f
    mov    .y_max,eax
    mov    .y_min,ebx
    mov    .x_min,esi
    mov    .x_max,edx
    jmp    .skip_div
  @@:
    cmp    .th_no,3
    jne    @f

    mov    .y_max,eax
    mov    .y_min,ebx
    mov    .x_min,edx
    mov    .x_max,ecx
 ;   jmp    .skip_shd
  @@:
  .skip_div:
    cmp       [shadow_flag],1
    jne       @f
    movups    xmm1,.y_min
    call      do_shadow
  .skip_shd:
  @@:
    cmp      .dr_fl,20
    jne      .pee
    movups    xmm5,.y_min
    mov       eax,'peel'
    mov       esi,.slices_ptrs_buff_ptr
    mov       edi,.sli_var
    call      do_stencil     ;  do peel buff - depth of every voxel
  .pee:
    cld
    mov      esi,.triangles_ptr
    xor      ecx,ecx
    mov      edi,.screen_ptr
    cld
  .again_peel_tri:
    push     ecx
    movd     mm7,ecx
    add      ecx,ecx
    add      ecx,[chunks_ptr] ; random color
    movzx    ecx,word[ecx]
    add      ecx,[ecx+.pee]
    rol      ecx,4
    xchg     cl,ch
 ;   imul     ecx,10001
    movd     mm0,ecx
    push     edi

    lodsd
    mov      ecx,eax
    lodsd
    mov      edx,eax
    lodsd
    xchg     ecx,eax
    push     eax
    push     edx
    push     ecx
    imul     eax,12
    imul     edx,12
    imul     ecx,12

    mov      ebx,.pnr
    movups   xmm7,.zer_h
    movups   xmm0,[eax+ebx]
    movups   xmm1,[edx+ebx]
    movups   xmm2,[ecx+ebx]
    andps    xmm0,xmm7
    andps    xmm1,xmm7
    andps    xmm2,xmm7
    mov      ebx,.points_rot  ;.points_rot
    movlps   xmm4,[eax+ebx]
    movhps   xmm4,[edx+ebx]
    movups   xmm6,[ecx+ebx]

    movhlps  xmm7,xmm6
    cvtps2dq xmm4,xmm4
    cvtps2dq xmm6,xmm6
    packssdw xmm4,xmm4
    packssdw xmm6,xmm6
    movlhps  xmm4,xmm6

    movups   .coord1,xmm4
    movlps   xmm4,[eax+ebx+8]
    movhps   xmm4,[edx+ebx+8]
    shufps   xmm4,xmm4,11111000b  ; z coord work
    movlhps  xmm4,xmm7
    movups   xmm5,.y_min
    pop      ecx
    pop      edx
    pop      eax
    shl      eax,3
    shl      edx,3
    shl      ecx,3
    mov      ebx,.tex_points_f_ptr
    movlps   xmm6,[eax+ebx]
    movhps   xmm6,[edx+ebx]
    movlps   xmm3,[ecx+ebx]

    push     esi
 ;   mov      eax,0x00aa3333
  ;  movd     mm0,eax     ; r phg col
    mov      eax,.coord1
    mov      ebx,.coord2
    mov      ecx,.coord3
    ror      eax,16
    ror      ebx,16
    ror      ecx,16

    mov      edx,texmap
    mov      esi,.esi_pee_call  ;.slc_ptrs
    cmp      .dr_fl,17
    cmove    edx,esi

    movd     xmm7,.line_call
;    push     ebp           ; my core duo xp needs this push to properly work..
    call     glass_tex_tri
;    pop      ebp
    pop      esi
    pop      edi
    pop      ecx
    inc      ecx
    cmp      ecx,.triangles_count_var
    jne      .again_peel_tri
 .end:
    add      esp,128+80
    pop      ebp
    popad
ret
;=======================================================
include '3glass_tex.inc'
include '2bump_tex.inc'
include '2r_phg_col_stencil.inc'
include '2glass.inc'
include '2glass_tex_slices.inc'
include '2glass_tex_slices_var.inc'
include '2fur.inc'
include '2ray_shd.inc'
include '2grd_tex.inc'
include '2bi_fil.inc'
include 'draw_thrd.inc'
include 'grd_line.inc'
include '2flat.inc'
include '2shd.inc'
include '3stencil.inc'
include '2stencil_slices.inc'
include '2stencil_slices_var.inc'
;=================================================================
;=============================================================
do_stencil:
; in::
;
; xmm5 - max / main values pack
;
; if eax = 'peel' -> peeling buff cause
;    than
;       esi = buffer address, edi = horizontal line proc address
;
; if eax = 'in'    -> inner faces cause
;    than
;       edx = rot points address, ebx, ecx = translate factors addresses
;       xmm1 = pack with variables
;          =  x_var, y_var as words, line_hor proc address(edi), project_buff, z_buff(esi}
;
; if ax = 'iv'     -> inner vertices cause
;       like inner faces cause, except ebx and ecx factors - not importand
        push         ebp
        mov          ebp,esp
        sub          esp,54

       .translateB   equ [ebp-4]
       .points_rot   equ [ebp-8]
       .xmax         equ [ebp-16]
       .xmin         equ [ebp-20]
       .ymax         equ [ebp-24]
       .ymin         equ [ebp-28]
       .marker       equ word[ebp-32]
       .translateA   equ [ebp-36]

       .stencil_esi  equ dword [ebp-40]   ; buffer
       .project_buff equ       [ebp-44]
       .stencil_hor  equ dword [ebp-48]   ; horizontal_line proc address
       .y_res        equ       [ebp-50]
       .x_res        equ       [ebp-52]

    movups   .ymin,xmm5
    mov      .marker,ax
    mov      .translateA,ebx  ; A = scale
    mov      .translateB,ecx  ; B = translate
    movups   .x_res,xmm1

    cmp      ax,'in'         ; - inner faces remove cause
    je       .do_vars2
    cmp      ax,'iv'
    je       .do_vars2
    cmp      eax,'peel'
    je       .do_vars
    mov      al,[draw_flag]
    mov      esi,[slices_ptrs_buff_ptr]  ;.sl_ptrs_b_ptr
    mov      edi,[shll]
    cmp      al,20
    jne      @f
    mov      esi,[slices_counter_ptr]  ;.slc_cnt_ptr
    mov      edi,[cssl]
   @@:
    cmp      al,19
    jne      @f
    mov      esi,[Zbuffer_ptr]
    mov      edi,[sshl]
   @@:
    cmp      al,100
    cmove    esi,[slices_ptrs_buff_ptr]
  .do_vars:
    mov      ebx,[xres_vard]
    mov      .x_res,ebx
    mov      edx,[points_rotated_ptr]
    mov      .stencil_esi,esi
    mov      .stencil_hor,edi      ; horizontal line ptr
  .do_vars2:
  ;  int3
    mov      .points_rot,edx
    mov      esi,[triangles_ptr]
    xor      ecx,ecx
  .again_stencil_tri:
    push     edx
    push     ecx
    movd     xmm7,ecx
    lodsd
    xchg     eax,ecx
    lodsd
    xchg     ebx,eax
    lodsd
    xchg     eax,ecx
    push     esi
    imul     eax,12
    imul     ebx,12
    imul     ecx,12
;    push     eax dword[edx+ecx+8] dword[edx+ebx+8] dword[edx+eax+8]
;    movups   xmm3,[esp] ; xmm3 - z float pack
;    add      esp,16
    movups   xmm0,[eax+edx]
    movups   xmm1,[ebx+edx]
    movups   xmm2,[ecx+edx]
    cmp      .marker,word 'in'
    jne      @f
    mov      eax,.translateA  ; scale
    mov      ebx,.translateB
    mulps    xmm0,[eax] ; .f490x3
    mulps    xmm1,[eax] ; .f490x3
    mulps    xmm2,[eax] ; .f490x3
    addps    xmm0,[ebx] ; .f500x3
    addps    xmm1,[ebx] ; .f500x3
    addps    xmm2,[ebx] ; .f500x3
  @@:
    movhlps  xmm3,xmm0
    movhlps  xmm4,xmm1
    movhlps  xmm5,xmm2
    movd     ecx,xmm3
    movd     ebx,xmm4
    movd     eax,xmm5
    push     eax
    push     ebx
    push     ecx
    cvtps2dq xmm0,xmm0
    cvtps2dq xmm1,xmm1
    cvtps2dq xmm2,xmm2
    packssdw xmm0,xmm0
    packssdw xmm1,xmm1
    packssdw xmm2,xmm2
    movd     eax,xmm0
    movd     ebx,xmm1
    movd     ecx,xmm2
    ror      eax,16
    ror      ebx,16
    ror      ecx,16
    movups   xmm0,[esp]

    add      esp,12
    movups   xmm1,.ymin
    mov      edx,.x_res
    ror      edx,16
    mov      edi,.project_buff
    mov      esi,.stencil_esi
    movd     xmm5,.stencil_hor
    call     stencil_tri

    pop      esi
    pop      ecx
    pop      edx
    inc      ecx
    cmp      ecx,[triangles_count_var]
    jnz      .again_stencil_tri

    mov      esp,ebp
    pop      ebp
ret
;=================================================================
translate_points:
    pushad
    push     ebp
    mov      ebp,esp
    sub      esp,60

    .points_count_var      equ dword[ebp-52]
    .triangles_count_var   equ dword[ebp-48]
    .points_r_ptr          equ dword[ebp-44]
    .triangles_ptr         equ dword[ebp-40]
    .points_rotated_ptr    equ dword[ebp-36]
    .pnr                   equ dword[ebp-32]
    .edges_ptr             equ dword[ebp-28]
    .edges_count           equ dword[ebp-24]
    .edge_s_d_ptr          equ dword[ebp-20]
    .screen_ptr            equ dword[ebp-16]
    .Zbuffer_ptr           equ dword[ebp-12]
    .ptr                   equ [ebp-4]

    cld
    lea      esi,[points_count_var]
    lea      edi,.points_count_var
    mov      ecx,11
    rep      movsd


    cmp      [bezier_flag],0
    jne       .end2


    xor      esi,esi
    cvtdq2ps xmm3,[xxadd]
    mov      ebx,.points_rotated_ptr
    mov      ecx,.points_count_var
    sub      ecx,[NextPointsCount]
    andps    xmm3,[zero_hgst]
  .add1:
    movups   xmm1,[ebx]
    addps    xmm1,xmm3
    movups   [ebx],xmm1
    add      ebx,12
    loop     .add1

    cmp      [ffd_flag],0
    je       .no_ffd

    cmp      esi,0
    cmove    edi,ebx
;    cmp      [ffd_flag],1
;    jne      @f
    mov      ebx,ffd_nodes_rot
    mov      ecx,56
    inc      esi
    cmp      esi,2
    jne      .add1

;    inc      esi
;    mov      ebx,ffd_verts_rot
;    mov      ecx,[ffd_vert_cnt]  ;56 ;.ver_ffd_cnt
;    mov      eax,ffd_nodes_rot
;    mov      edx,56
;    cmp      esi,2
;    cmove    ebx,eax   ;ffd_verts_rot
;    cmove    ecx,edx  ;.ver_ffd_cnt
;    cmp      esi,3
;    jne      .add1
    xchg      ebx,edi
;  @@:
  .no_ffd:
    movq      xmm7,[NextMxadd]
    movq      xmm5,[NextMsub]
    xorps      xmm6,xmm6
    punpcklwd xmm7,xmm6
    punpcklwd xmm5,xmm6
    psubd     xmm7,xmm5
    pslld     xmm7,1
    cvtdq2ps  xmm7,xmm7
    mov       ecx,[NextPointsCount]
    jecxz     .end_nx
    addps     xmm3,xmm7
    andps     xmm3,[zero_hgst]
  @@:
    movups   xmm1,[ebx]
    addps    xmm1,xmm3
    movups   [ebx],xmm1
    add      ebx,12
    loop     @b
    jmp      .end2

   .end_nx:
    cmp      [NextMed_flag],2
    jne      .end2
    cmp      [curr_chunk],-1
    je       .end2
    andps    xmm7,[zero_hgst]

    mov      esi,[long_pipe_vert_ptr]
    mov      ecx,4
  @@:
    movups   xmm0,[esi]
    addps    xmm0,xmm3
    movups   [esi],xmm0
    add      esi,12
    loop     @b

    mov      ebx,.triangles_count_var
    add      ebx,200
    malloc   ebx
    mov      .ptr,eax

    mov      edi,eax
    cld
    xor      eax,eax
    mov      ecx,ebx
    sub      ecx,10
    shr      ecx,2
    rep      stosd

    mov       ebx,.triangles_ptr
    mov       ecx,.triangles_count_var
    mov       esi,[chunks_ptr]
    cld
    mov       edx,[curr_chunk]
    andps     xmm7,[zero_hgst]

   .lab1:
    push      ecx
    lodsw
    xor       ecx,ecx
   .lab2:
    push      eax
    cmp       ax,dx
    jne       @f
    mov       eax,[ebx+ecx*4]
    mov       edi,eax
    add       edi,.ptr
    cmp       byte[edi],1
    je        @f
    imul      eax,12
    add       eax,.points_rotated_ptr
    movups    xmm1,[eax]
    addps     xmm1,xmm7
    movups    [eax],xmm1
    mov       byte[edi],1
   @@:
    pop       eax
    inc       ecx
    cmp       ecx,3
    jnz       .lab2
    pop       ecx
    add       ebx,12
    loop      .lab1

    mfree     .ptr
   .end2:
;    call      calc_shd_verts
    mov       esp,ebp
    pop       ebp
    popad
ret

;==============================================================
if 0
calc_shd_verts:
       push      ebx esi edi
       push      ebp
       mov       ebp,esp
       sub       esp,200
       and       ebp,-16
       sub       ebp,112
       .p_light_vec  equ [ebp]        ; one light directional vector
       .shd_mx       equ [ebp+32]
       .counter      equ [ebp+100]
       .shd_vertices equ [ebp-48]
       .zer_h        equ [ebp-64]

        lea     ebx,.shd_mx            ; 64 bytes
        lea     esi,[lights_aligned]   ;.p_light_vec       ; +eax
        call    calc_shadow            ; calculate 4x4 shadow matrix

     .next_shd_vert:
        mov     esi,[points_rotated_ptr]
        mov     ecx,[points_count_var]
        lea     ebx,.shd_mx
        lea     edi,[shadow_vertices_ptr]  ; 16  bytes per one vertex
        add     edi,eax
        call    mul_matrix4x4

        ; thats all ??

        add     esp,200
        mov     ebp,esp
        pop     ebp
        pop     edi esi ebx
ret
end if
;============================================================================
;============================================================================
do_shadow:
; in:       xmm1 -> ymin ymax xmin xmax
       pushad
       push      ebp
       mov       ebp,esp
       sub       esp,250
       and       ebp,-16
       sub       ebp,128

       .p_light_vec  equ [ebp]
       .shd_mx       equ [ebp+32]
       .counter      equ [ebp+100]
       .shd_vertices equ [ebp-48]
       .zer_h        equ [ebp-64]
       .xmax         equ [ebp-68]
       .xmin         equ [ebp-72]
       .ymax         equ [ebp-76]
       .ymin         equ [ebp-80]
       .ptsr          equ dword[ebp-84]
       .pl_coords     equ dword[ebp-88]
       .mul_matrix4x4 equ dword[ebp-92]
       .calc_shadow   equ dword[ebp-96]
       .scr           equ dword[ebp-100]
       .shd_buffer    equ dword[ebp-104]

        push    [shd_buffer_ptr]
        push    [screen_ptr]
        pop     .scr
        pop     .shd_buffer
        push    [points_rotated_ptr]
        pop     .ptsr
        mov     .pl_coords,point_light_coords
        mov     .mul_matrix4x4,mul_matrix4x4
        mov     .calc_shadow,calc_shadow
        movaps  xmm0,[zero_hgst_dd]
        movaps  .ymin,xmm1
        movaps  .zer_h,xmm0   ; some definitions to decrease loop size...

        mov     ecx,[triangles_count_var]
        mov     esi,[triangles_ptr]
   .again_shd_tri:
        push    esi
        push    ecx
        xor     ecx,ecx
     .next_shd_vert:
        push    esi
        mov     .counter,ecx
        mov     eax,ecx
        shl     eax,2
        mov     edx,dword[eax+esi]
        imul    edx,12
        add     edx,.ptsr   ; [edx] - cur vertex
        movups  xmm0,[edx]
        push    edx
        mov     eax,.pl_coords
        andps   xmm0,.zer_h
        subps   xmm0,[eax]
        movaps  xmm1,xmm0
        mulps   xmm1,xmm1
        haddps  xmm1,xmm1
        haddps  xmm1,xmm1
        andps   xmm1,.zer_h
        rsqrtps xmm1,xmm1
        mulps   xmm0,xmm1          ; xmm0 - normalized light vector
        andps   xmm0,.zer_h
        movups  .p_light_vec,xmm0  ;+eax

        lea     ebx,.shd_mx            ; 64 bytes
        lea     esi,.p_light_vec       ; +eax
        call    .calc_shadow            ; calculate 4x4 shadow matrix

        pop     esi
        mov     ecx,1
        mov     eax,.counter
        shl     eax,4
        lea     ebx,.shd_mx
        lea     edi,.shd_vertices  ; 16  bytes per one vertex
        add     edi,eax
        call    .mul_matrix4x4

        pop     esi
        mov     ecx,.counter
        inc     ecx
        cmp     ecx,3
        jnz     .next_shd_vert

        lea      ebx,.shd_vertices
        movlps   xmm0,[ebx]
        movhps   xmm0,[ebx+16]
        movups   xmm1,[ebx+32]
        cvtps2dq xmm0,xmm0
        cvtps2dq xmm1,xmm1
        movaps   xmm3,xmm0
        movhlps  xmm4,xmm0
        movaps   xmm5,xmm1
        movaps   xmm6,.ymin
        shufps   xmm6,xmm6,01110010b ; l->h xmin, ymin, xmax, ymax
        movlhps  xmm3,xmm3
        movlhps  xmm4,xmm4
        movlhps  xmm5,xmm5

        pcmpgtd  xmm3,xmm6
        pcmpgtd  xmm4,xmm6
        pcmpgtd  xmm5,xmm6

        movhlps  xmm6,xmm3
        xorps     xmm3,xmm6
        movhlps  xmm6,xmm4
        xorps     xmm4,xmm6
        movhlps  xmm6,xmm5
        xorps     xmm6,xmm5

        orps      xmm3,xmm4
        orps      xmm3,xmm6
        pmovmskb eax,xmm3
        or       al,al
        jz       .again
        packssdw xmm0,xmm0       ; xm0  lo -> 2 words
        packssdw xmm1,xmm1       ; xm2  lo -> 4 words
        movlhps  xmm0,xmm1
        sub      esp,16
        movups   [esp],xmm0
        pop      ecx ebx eax edx
        ror      eax,16
        ror      ebx,16
        ror      ecx,16
        mov      edx,[xres_vard]
        ror      edx,16
        mov      edi,.scr
        mov      esi,.shd_buffer
        movaps   xmm1,.ymin
        movd     xmm5,[shal]  ; shadow line
        call     stencil_tri  ; triangle_shd
     .again:
        pop       ecx
        pop       esi
        add       esi,12
        dec       ecx
        jnz      .again_shd_tri
        add      esp,250
        pop      ebp
        popad
ret

;==============================
do_lights_shadow_stencil_th:
; 3 stecils shddows buffers according to lights vectors
; ebx - th no
    push        ebp
    mov         ebp,esp
    sub         esp,156
    and         ebp,-16

    .v1         equ [ebp-4]
    .v2         equ [ebp-8]
    .v4         equ [ebp-12]
    .vecZ       equ [ebp-16]
    .one        equ [ebp-8]

    .crs        equ [ebp-32]
    .cosinus    equ [ebp-36]
    .sinus      equ [ebp-40]
    .light_v_ptr       equ  [ebp-44]
    .light_st_buf_ptr  equ  [ebp-48]
    .light_mx_ptr      equ  [ebp-52]
    .light_alig        equ  [ebp-56]
    .mone              equ  [ebp-60]

    .translateA        equ  [ebp-96]
    .scaleB            equ  [ebp-112]
    .stencil_esi       equ dword [ebp-116]   ; buffer
    .project_buff      equ  [ebp-120]
    .stencil_hor       equ dword [ebp-124]   ; horizontal_line proc address
    .y_res             equ  [ebp-126]
    .x_res             equ  [ebp-128]
    .th_no             equ  [ebp-132]

    mov        .th_no,ebx
    mov        eax,ebx
    shl        eax,6
    add        eax,lights_aligned
    mov        .light_alig,eax
    imul       ebx,44
    add        ebx,shd_stencil_verts_A_ptr
    mov        eax,[ebx]
    mov        .light_v_ptr,eax
    mov        eax,[ebx+4]
    mov        .light_st_buf_ptr,eax
    add        ebx,8
    mov        .light_mx_ptr,ebx

    mov        .stencil_hor,stencil_line
    xor        eax,eax      ; vecZ
    mov        ebx,1.0
    mov        .v1,eax
    mov        .v2,eax
    mov        .v4,eax
    mov        .mone,dword -1.0
    mov        .one,ebx
    lea        eax,.scaleB     ; scale vector
    mov        [eax],ebx
    mov        [eax+4],ebx
    mov        [eax+8],ebx
    mov        [eax+12],ebx

    mov        eax,xres_var
    movzx      ebx,word[eax+2]
    movzx      eax,word[eax]
    mov        .x_res,ax
    mov        .y_res,bx

    imul       eax,ebx
    mov        ecx,eax
    cld
    mov        edi,.light_st_buf_ptr
    mov        eax,60000.1
    rep        stosd
    cvtdq2ps   xmm0,[xxadd]
    movups     .translateA,xmm0  ; translate values

    mov        eax,.light_alig
    movups     xmm0,[eax]
    movups     xmm1,.vecZ
    call       cross_reg
    movups     .crs,xmm0
;    lea        edi,.crs
;    call       normalize_vector
    movaps     xmm3,xmm0
    ; rotate around .crs vect
    mov        eax,sign_mask  ; see data.inc
    andps      xmm0,[eax+16]  ; [zero_hgst]
    movaps     xmm2,xmm0
    haddps     xmm2,xmm2
    mulps      xmm0,xmm0
    haddps     xmm2,xmm2
    haddps     xmm0,xmm0
    andps      xmm2,[eax]     ; get sign
    haddps     xmm0,xmm0
    sqrtps     xmm0,xmm0

    orps        xmm0,xmm2
    movlps     .sinus,xmm0
    rcpps      xmm0,xmm0
    mulps      xmm3,xmm0      ; xm3 = normalized axis vect
    movaps     .crs,xmm3
;    lea        edi,.crs
;    call       normalize_vector
    ; rotate around vector .crs
    ; dot product is angle cos
    mov        esi,.light_alig
    lea        edi,.vecZ
    call       dot_product1
    movss      .cosinus,xmm0
    movaps     xmm2,xmm0

    lea        esi,.sinus
    lea        ebx,.crs
    mov        edi,.light_mx_ptr
    call       make_arbitrary_mx

    mov        esi,[points_rotated_ptr]  ;  only rotated and scaled
    mov        edi,.light_v_ptr
    mov        ecx,[points_count_var]
    mov        ebx,.light_mx_ptr
    call       rotary  ; destroys -> xm's 0, 1, 2, 4, 5, 6

    mov        eax,.light_st_buf_ptr
    mov        .stencil_esi,eax
    mov        edx,.light_v_ptr
    lea        ecx,.translateA
    lea        ebx,.scaleB
    movups     xmm1,.x_res
    mov        ax,'in'
    call       do_stencil
    ; inner faces cause, but scale = 1.0, seems be ok
  .end:
    add        esp,156
    pop        ebp
ret

;==================================================================
;==================================================================
;==================================================================
;==================BEGIN MAIN RENDERING PROC=========================
;==================================================================
;==================================================================
;==================================================================

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; g_draw - draw to screen buffer; main program proc
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
g_draw:
    push        ebx esi edi
    push        ebp
    mov         ebp,esp
    sub         esp,200
    sub         ebp,64


    .xres_var       equ word  [ebp-4]
    .yres_var       equ word  [ebp-2]
    .xres_vard      equ dword [ebp-4]
    .scr            equ dword [ebp-8]       ;  \
    .zbuff          equ dword [ebp-12]      ;  |  > dont changr
    .tex_ptr        equ dword [ebp-16]      ;  |    order !!
    .width          equ       [ebp-20]           ; /
    .dr_fl          equ  byte [ebp-24 ]
    .mx             equ       [ebp-70]
    .ffd_verts_rot  equ dword [ebp-74]
    .inner_vert_ptr equ dword [ebp-78]
    .stencil_hor    equ       [ebp-82]
    .stencil_esi    equ       [ebp-86]
    .matrix_scaled  equ dword [ebp-90]
    .col            equ dword [ebp-94]
    .x_max          equ dword [ebp-96]
    .x_min          equ dword [ebp-100]
    .y_max          equ dword [ebp-104]
    .y_min          equ       [ebp-108]


    .points_count_var      equ dword[ebp]
    .triangles_count_var   equ dword[ebp+4]
    .points_r_ptr          equ dword[ebp+8]
    .triangles_ptr         equ dword[ebp+12]
    .points_rotated_ptr    equ dword[ebp+16]
    .pnr                   equ dword[ebp+20]
    .edges_ptr             equ dword[ebp+24]
    .edges_count           equ dword[ebp+28]
    .edge_s_d_ptr          equ dword[ebp+32]
    .screen_ptr            equ dword[ebp+36]
    .Zbuffer_ptr           equ dword[ebp+40]
    .slc_cnt_ptr           equ dword[ebp+44]
    .sl_ptrs_b_ptr         equ dword[ebp+48]
    .tex_points_f_ptr      equ dword[ebp+52]


    lea      esi,[points_count_var]
    lea      edi,.points_count_var
    mov      ecx,14
    rep      movsd

  @@:
    mov      eax,[xres_vard]
    mov     .xres_vard,eax
    mov      esi,eax
    cwde
    shr      esi,16

    mov    .x_max,eax
    mov    .y_max,esi
    mov    .width,eax
    xor    eax,eax
    mov    .x_min,eax
    mov    .y_min,eax

    movzx  eax,.xres_var
    mov    .width,eax
    push   .screen_ptr
    pop    .scr
    mov    al,[draw_flag]
    mov    .dr_fl,al
    push   .Zbuffer_ptr
    pop    .zbuff
    push   [inner_vert_ptr]
    pop    .inner_vert_ptr
    mov    .matrix_scaled,matrix_scaled
    cmp    [blur_flag],1
    jne    .bl

    xor    eax,eax
    cmp    .dr_fl,21
    jl     @f
    or     eax,-1          ; clear draw buffer
  @@:
    mov    edi,.scr
    movzx  ebx,.xres_var
    movzx  ecx,.yres_var
    imul   ecx,ebx
    cld
    rep    stosd
    jmp    .no_blur
  @@:
  .bl:
    mov    ecx,1
    call   blur_screen
  .no_blur:
    mov    al,.dr_fl
    mov    eax,60000.1
  .m_back:
    mov    edi,.zbuff
    movzx  ecx,.xres_var
    movzx  ebx,.yres_var
    imul   ecx,ebx
    cmp    .dr_fl,19
    jne    @f
    shl    ecx,2  ; slices need more memory
   @@:
    cld
    rep    stosd
    cmp    .dr_fl,15
    ; all real phong models
    jl     .rotate
  @@:
    mov    eax,60000.1
    mov    edi,.sl_ptrs_b_ptr
 ;  ; i use temporaly this buff as stencil buff
    movzx  ecx,.xres_var
    movzx  ebx,.yres_var
    imul   ecx,ebx
    cld
    rep    stosd

  .rotate:
    mov    esi,main_rotary
    mov    eax,[esi+8]
    mov    ebx,[esi]
    mov    edx,[esi+4]
    mov    edi,matrix
    mov    esi,one_deg
    call   make_matrixx

    mov    esi,matrix
    mov    edi,matrix_scaled
    mov    ecx,36/4
    cld
    rep    movsd
    mov    esi,matrix_scaled  ;esi - pointer to 3x3 matrix
    mov    ebx,scale           ;ebx - ptr to scale

    call   add_scale_to_matrix
    mov    ebx,.matrix_scaled
    pop_abi_regs
    invoke CreateThread,NULL,NULL,rotate_pointsA,\
           ebx,NORMAL_PRIORITY_CLASS,\
           [ThreadID0]

    mov    [hthread0],eax
    invoke SetThreadPriority,hthread0,NORMAL_PRIORITY_CLASS
    invoke SetThreadAffinityMask,[hthread0],1

    invoke CreateThread,NULL,NULL,rotate_normals,\
           NULL,NORMAL_PRIORITY_CLASS,\
           [ThreadID1]
    mov    [hthread1],eax
    invoke SetThreadPriority,hthread1,NORMAL_PRIORITY_CLASS
    invoke SetThreadAffinityMask,[hthread1],2

    invoke ResumeThread,[hthread0]
    invoke ResumeThread,[hthread1]

    invoke WaitForMultipleObjectsEx,2,hthread0,1,-1,0
    invoke CloseHandle,[hthread0]
    invoke CloseHandle,[hthread1]
    push_abi_regs

    cmp    [stencil_s_flag],0
    je     .n_stenc
     mov    eax, do_lights_shadow_stencil_th       ; all 4 threaded render modles
     xor    edx,edx
     mov    ecx,3
; in eax  - proc-th adress
;    edx -  param bitewise 'and' with param passed to proc_th
     call   call_thread
    .n_stenc:
   @@:
      ;make background in shd buff
        movzx eax,.xres_var
        movzx ecx,.yres_var
        mul   ecx
        mov   ecx,eax
        shr   ecx,2
        inc   ecx
        xor   eax,eax
        mov   edi,[shd_buffer_ptr]   ; 1 byte
        cld
        rep   stosd

        cmp  [shadow_flag],1
        jne  .no_shadow

    ;  draw background image
        movzx     eax,[tex_flag]
        mov       ebx,TEX_X
        cmp       al,2
        jne       @f
        movzx     ebx,.xres_var
      @@:

        cld
        mov       edi,.scr
        mov       esi,texmap
        xor       ecx,ecx
     .agg:
        push      ecx
        xor       edx,edx
     .agg2:
        push      edx
        cmp       al,2
        je        @f
        and       edx,TEX_X - 1  ;0x1ff
        and       ecx,TEX_Y - 1
      @@:
        push      ecx
   ;     shl       ecx,TEX_SHIFT
        imul      ecx,ebx
        add       ecx,edx
        shl       ecx,2
        mov       esi,texmap
        cmp       [tex_flag],2
        cmove     esi,[new_tex_ptr]
        add       esi,ecx
;        lea       esi,[ecx+texmap]
        movsd
        pop       ecx
        pop       edx
        inc       edx
        cmp       dx,.xres_var
        jnz       .agg2

        pop       ecx
        inc       ecx
        cmp       cx,.yres_var
        jnz       .agg
  ;      cmp       .dr_fl,15
  ;      jge        @f

  ;      movups     xmm1,.y_min
  ;      cvtdq2ps   xmm2,[xxadd]
  ;      call       do_shadow
  ;     @@:
  .no_shadow:
    or         ebx,-1
    mov        eax,[edit_particle_no]
    cmp        eax,ebx
    je         .no_editt
    movd       xmm0,dword[edit_end_x]
    movd       xmm1,dword[edit_start_x]
    xorps       xmm2,xmm2
    punpcklwd  xmm0,xmm2
    punpcklwd  xmm1,xmm2
    psubd      xmm0,xmm1
    cvtdq2ps   xmm0,xmm0
;    mov        eax,[edit_particle_no]
    movzx      ebx,[edit_flag]
    cmp        ebx,1
    jne        @f
    dec        eax
    imul       eax,12
    add        eax,.points_rotated_ptr
    movlps     xmm1,[eax]
    addps      xmm1,xmm0
    movlps     [eax],xmm1
    jmp        .no_editt
  @@:     ; face temporaly edition routines
    cmp        ebx,2
    jnz        @f
    imul       eax,12
    add        eax,.triangles_ptr
    mov        ebx,dword[eax+4]
    mov        ecx,dword[eax+8]
    mov        eax,dword[eax]
    imul       eax,12
    imul       ebx,12
    imul       ecx,12
    add        eax,.points_rotated_ptr
    add        ebx,.points_rotated_ptr
    add        ecx,.points_rotated_ptr
    movlps     xmm1,[eax]
    movlps     xmm2,[ebx]
    movlps     xmm3,[ecx]
    addps      xmm1,xmm0
    addps      xmm2,xmm0
    addps      xmm3,xmm0
    movlps     [eax],xmm1
    movlps     [ebx],xmm2
    movlps     [ecx],xmm3
    jmp        .no_editt
  @@:
    cmp        ebx,3  ;  dword[edit_edge_no],-1
    jne        @f
    dec        eax
    shl        eax,3
    add        eax,.edges_ptr
    mov        ebx,[eax+4]
    mov        eax,[eax]
    imul       eax,12
    imul       ebx,12
    add        eax,.points_rotated_ptr
    add        ebx,.points_rotated_ptr
    movlps     xmm1,[eax]
    movlps     xmm2,[ebx]
    addps      xmm1,xmm0
    addps      xmm2,xmm0
    movlps     [eax],xmm1
    movlps     [ebx],xmm2
  .no_editt:
  @@:                     ; translate vertices into 2d
    call     translate_points
    cmp      .dr_fl,15
    jnge     .no_peel
    xor      eax,eax          ; clear  buffer
    mov      edi,.slc_cnt_ptr
    movzx    ebx,.xres_var
    movzx    ecx,.yres_var
    imul     ecx,ebx
    shr      ecx,2
    cld
    rep      stosd
    cmp      .dr_fl,15
    jnge     .pee
    movups   xmm5,.y_min
    call     do_stencil
    cmp      .dr_fl,20
    jne      .pee
    movzx    eax,.xres_var
    movzx    ebx,.yres_var
    mov      edi,.slc_cnt_ptr
    call     count_transparent_voxels
;    mov      [transparent_voxels_count],ecx
    push     ecx
    shl      ecx,2
    malloc   ecx
    mov      [voxels_depth_ptr],eax

; make background in slices history buff
    cld
    mov      eax,60000.1          ; clear draw buffer
    mov      edi,[voxels_depth_ptr]
    pop      ecx
    rep      stosd

; fill pointers buff
    mov      eax,[voxels_depth_ptr]
    mov      esi,.slc_cnt_ptr
    mov      edi,.sl_ptrs_b_ptr
    movzx    edx,.xres_var
    movzx    ecx,.yres_var
    imul     ecx,edx
    call     do_variable_slices_ptr_buff  ; file procs_b.inc

  .pee:
    mov      eax,peel     ; all 4 threaded render modles
    xor      edx,edx
    mov      ecx,4
; in eax  -  proc-th adress
;    edx -   param bitewise 'and' with param passed to proc_th
    call     call_thread
    jmp     .skip_dr

  .no_peel:
    movzx    ebx,.dr_fl
 ;   cmp    ebx,14
 ;   je      .one_th

    add    ebx,ebx
    add    ebx,render_optss + 1
    cmp    byte[ebx],1
    je     .one_th

  .two_th:

     mov    eax,draw_thread
     xor    edx,edx
     mov    ecx,2  ; ecx = thread count
; in eax  - proc-th adress
;    edx -  param bitewise 'and' with param passed to proc_th
     call   call_thread
     jmp    .norm_vect

  .one_th:
     xor    eax,eax
     call   draw_thread
     jmp    .norm_vect
 .skip_dr:
     mfree  [voxels_depth_ptr]
  .norm_vect:
    xor    ecx,ecx
    mov    eax,'vert'
    mov    bl,[normals_flag]
    or     bl,bl
    jz     .no_nr
    cmp    bl,1
    cmove  eax,ecx
    call   draw_triangles_normals
  .no_nr:
    cmp    [submit_flag],1
    je     @f
    cmp    [do_submit],1
    jne    .no_submit
    @@:
       mov      esi,.matrix_scaled
       lea      edi,.mx
       call     reverse_mx_3x3
       mov      esi,.points_rotated_ptr
       mov      edi,.points_r_ptr
       mov      ecx,.points_count_var
       lea      ecx,[ecx*3]
       cld
       rep      movsd
       cvtdq2ps xmm3,[xxadd]
       mov      ebx,.points_r_ptr
       mov      ecx,.points_count_var
     @@:
       movlps   xmm0,[ebx]
       subps    xmm0,xmm3
       movlps   [ebx],xmm0
       add      ebx,12
       loop     @b

       mov      esi,.points_r_ptr
       mov      edi,esi ;[edit_particle_no]
       lea      ebx,.mx
       mov      ecx,.points_count_var
       call     rotary
       or       eax,-1
       xor      ebx,ebx
       mov      [edit_particle_no],eax
       mov      dword[edit_end_x],ebx
       mov      dword[edit_start_x],ebx
       mov      [do_submit],bl
       cmp      [submit_flag],1
       jne      .no_submit
       mov      [submit_flag],bl
       lea      esi,[NextMsub]
       lea      edi,[NextMxadd]
       mov      ecx,17
       rep      movsw
       mov      edi,ffd_nodes         ; zero ffd
       mov      esi,ffd_nodes_intial
       mov      ecx,16*6*3
       cld
       rep      movsd
       call     write_info
       call     NextMdraw_all
       xor      eax,eax
       call     draw_menu
     @@:
  .no_submit:
    cmp        [ffd_flag],0
    jne        @f
    cmp        [bezier_flag],0
    je         .no_bezA
    cmp        [derive_flag],0
    je         .no_bezA
  @@:
    mov        edi,[edit_buf_ptr]
    movzx      ecx,.xres_var
    movzx      eax,.yres_var
    imul       ecx,eax
    or         eax,-1
    cld
    rep        stosd
    mov        esi,ffd_nodes_rot  ;derv_nodes_rot
    mov        eax,ffd_nodes_rot
    cmp        [bezier_flag],0
    cmove      esi,eax
    cmp        [ed_bpatch.derive_on],0
    je         @f
    movzx      eax,[ed_bpatch.derive_no]
    cmp        ax,0xffff
    je         @f
    imul       eax,12
    add        esi,eax
    xorps      xmm2,xmm2
    movd       xmm0,[ed_bpatch.derives_x_start]
    movd       xmm1,[ed_bpatch.derives_x_end]
    punpcklwd  xmm0,xmm2
    punpcklwd  xmm1,xmm2
    psubd      xmm1,xmm0
    cvtdq2ps   xmm1,xmm1
    rcpss      xmm2,[scale]
    shufps     xmm2,xmm2,11110000b
    mulps      xmm2,xmm1
    movups     xmm0,[esi]
    addps      xmm0,xmm1
    movlps     [esi],xmm0
  @@:
  .ffd_derv:

    mov     ebx,ffd_rect     ;[derv_rect_ptr]    ;ffd_rect;_d
    cmp     [ffd_flag],2
    jne     @f
    mov     ecx,4
    jmp     ..do
  @@:
    cmp     [ffd_flag],1
    jne     @f
    mov     ecx,1
    jmp     ..do
  @@:
    cmp     [bezier_flag],0
    je      .no_bezA
    movzx   ecx,[bez_patch_count]
    mov     ebx,[derv_rect_ptr]
  ..do:
  @@:
    push    ecx
    push    ebx
    mov     edi,.screen_ptr
    mov     esi,ffd_nodes_rot
    call    draw_bezier_derives1  ; only for sigle patch
    pop     ebx
    add     ebx,16*2
    pop     ecx
    loop    @b
    movzx   eax,[bez_patch_count]
    mov     esi,ffd_nodes_rot
    mov     ebx,ffd_rect
    mov     ecx,1  ;6
    cmp     [ffd_flag],2
    jne     @f
    mov     ecx,4
  @@:
    cmp     [bezier_flag],0
    je      @f
    mov     ecx,eax  ;[bez_patch_count]
    mov     ebx,[derv_rect_ptr]
  @@:
; in:
;  esi - ptr to derives vertices list
;  ebx - ptr to derives indexes (16 pro one rectangle)
;  ecx - number of surfaces
;  globals - screen_ptr, i12, ..

    call    draw_bezier_bars
  .no_bezA:
            ;*******************draw edges that intersects
     mov       .tex_ptr,0x0000ff00
     xor       edx,edx
     cmp       [valencEd_flag],1
     jne       .chck_inter
     mov       edx,.edge_s_d_ptr
   .intersect_valence:
     xor       ecx,ecx
     mov       edi,.edges_ptr
    .checkit:
     push      edx
     push      ecx
     push      edi
     mov       eax,ecx
     mov       ebx,ecx
     shr       eax,3
     and       ebx,111b
     add       eax,edx
     bt        dword[eax],ebx
     jnc       .intersect_loop
     mov       eax,[edi]
     mov       ebx,[edi+4]
     imul      eax,12
     imul      ebx,12
     add       eax,.points_rotated_ptr
     add       ebx,.points_rotated_ptr
     movlps    xmm5,[eax]
     movhps    xmm5,[ebx]
     xorps      xmm6,xmm6
     movd      xmm7,.xres_vard
     punpcklwd xmm7,xmm6
     movlhps   xmm7,xmm7
     movd      edx,xmm7
     cvtps2dq  xmm5,xmm5
     xor       eax,eax
     sub       esp,16
     movups    [esp],xmm5
     pop       eax ebx ecx edx
     movups    xmm5,.width
     mov       edi,plain_horizontal
     call      line_grd_tex
   .intersect_loop:
     pop       edi
     add       edi,8
     pop       ecx
     pop       edx
     inc       ecx
 ;    loop      .checkit
     cmp       ecx,.edges_count
     jnz       .checkit

   .chck_inter:
     mov       ebx,[edges_intersect_ptr]
     xor       eax,eax
     cmp       ebx,eax
     je        .no_inter
     cmp       [mark_coll_ed_flag],al
     je        .no_inter
     cmp       edx,ebx
     je        .no_inter
     mov       edx,ebx
     jmp       .intersect_valence


   .no_inter:
     ; *******************write chunk marks
     xor       eax,eax
     cmp       [show_ch_flag],1
     jne       .no_chunk
     cmp       [chunks_count],eax
     je        .no_chunk
     cmp       [chunks_ptr],eax
     je        .no_chunk
     push      [rand_seed]
     or        eax,-1         ;
     mov       edi,[edit_buf_ptr]
     movzx     ebx,.xres_var
     movzx     ecx,.yres_var
     imul      ecx,ebx
     cld
     rep       stosd
     xor       ecx,ecx
     mov       esi,.triangles_ptr
   .nx_chunk:
     push      ecx
     mov       eax,ecx
     shl       eax,1
     add       eax,[chunks_ptr]
     mov       cx,[eax]
     movzx     ecx,cx
     movd      xmm7,ecx
     ror       cx,2
     mov       edx,ecx
     neg       dx
     ror       dx,3
     mov       [rand_seed],ecx
;     mov       ecx,34
;     mov       edx,65535
     call      random
     push      eax
     mov       ecx,[rand_seed]
     xchg      cl,ch
 ;    mov       ecx,2
     mov       edx,255
     call      random
     pop       ecx
     shl       ecx,8
     mov       cl,al
     and       ecx,0x00ffffff
     mov       .col,ecx
     cld
     lodsd
     xchg      eax,edi
     lodsd
     xchg      eax,ebx
     lodsd
     xchg      eax,edi
     imul      eax,12
     imul      ebx,12
     imul      edi,12
     push      esi
     add       eax,.points_rotated_ptr
     add       ebx,.points_rotated_ptr
     add       edi,.points_rotated_ptr
     movlps    xmm6,[eax]
     movhps    xmm6,[ebx]
     movlps    xmm0,[edi]
     movhlps   xmm5,xmm6
     addps     xmm0,xmm5
     addps     xmm0,xmm6
     mulps     xmm0,[constrecip3]
     movd      ecx,xmm7
     mov       eax,.col
     movzx     esi,.yres_var
     movzx     edx,.xres_var
     sub       esi,4
     sub       edx,4
      ;  ecx - edge index; signature
      ;  xmm0 - coordinates
      ;  eax - color
      ;  edx  - xresm4
      ;  esi  - yresm4

     call      bar_edge

if 0
     movzx      eax,.yres_var
     movzx      edx,.xres_var
     mov        ecx,4
     sub        eax,ecx ;4
     sub        edx,ecx ;4
  ;   push       ecx
  ;   push       ecx
     push       eax
     push       edx
     push       ecx
     push       ecx
     movups     xmm5,[esp]
     add        esp,16
     movd       xmm2,edx
     movd       xmm3,.col

     movups     xmm4,[esp]
     pop        eax
     pop        ebx
     pop        ecx
     pop        edx
     movd       xmm1,.scr

     call       linea
end if

   .skip:

     pop       esi
     pop       ecx
     inc       ecx
     cmp       ecx,.triangles_count_var
     jnz       .nx_chunk
     pop      [rand_seed]
  .no_chunk:

     ; *******************write inner vertices marks
     xor       eax,eax
     cmp       [inner_vert_flag],al
     je        .no_in_vert
     xorps      xmm6,xmm6
     movd      xmm7,.xres_vard
     punpcklwd xmm7,xmm6
     cvtdq2ps  xmm7,xmm7
     movaps    xmm4,[const4]
     subps     xmm7,xmm4
     movzx     edx,.xres_var
     shl       edx,2
     mov       esi,edx
     sub       edx,12
     mov       ecx,.points_count_var
     cld
    .nx_in_vert:
     push      ecx
     mov       edi,ecx
     mov       eax,ecx
     shr       eax,3
     and       ecx,111b
     add       eax,.inner_vert_ptr
     xor       ebx,ebx
     bt        [eax],ecx   ; if bit is set vertex is not inside
  ; attempt for avoid multiple jumps
     adc       ebx,0
     shl       ebx,6

     imul      edi,12
     add       edi,.points_rotated_ptr
     movlps    xmm0,[edi]
     movaps    xmm1,xmm0
     movaps    xmm2,xmm0
     cmpltps   xmm1,xmm4 ;[const4]
     cmpltps   xmm2,xmm7
     xorps     xmm2,xmm1
     movmskps  eax,xmm2
     and       eax,11b
     add       eax,ebx
     cmp       eax,11b
     jne       .end_in_vrtl

     cvtps2dq  xmm0,xmm0
     sub       esp,8
     movlps    [esp],xmm0
     pop       eax edi
     dec       eax
     dec       edi
     shl       eax,2
     imul      edi,esi
     add       edi,eax
     add       edi,.scr
     mov       eax,0x000fffff    ; col
     stosd
     stosd
     stosd
     add       edi,edx
     stosd
     stosd
     stosd
     add       edi,edx
     stosd
     stosd
     stosd
   .end_in_vrtl:

     pop       ecx
     loop      .nx_in_vert

  .no_in_vert:

    ; ******************triangulize area/rect
    cmp      [set_tri_area],0
    jne      @f                       ;
    call     draw_triangulize_rect
  @@:
    call     write_info
    call     NextMdraw_all
    stretch_menu

    add      esp,200
    pop      ebp
    pop      edi esi ebx
ret

;==================================================================
;==================================================================
;==================================================================
;==================END MAIN RENDERING PROC=========================
;==================================================================
;==================================================================
;==================================================================

include '2normal.inc'
re_alloc_stenc_shadows:
; in: al - flag
;     al = 0 -> free
;     al = 1 -> alloc
;     al = 2 -> realloc
; malloc / dealloc / realloc
; memory describing shadow stencil buffers
     push   ebp
     mov    ebp,esp
     sub    esp,10
     .St_size1_v   equ [ebp-4]
     .St_size2_buf equ [ebp-8]
     .mark         equ byte[ebp-9]

     mov    .mark,al
     cmp    al,1
     je     .st_alloc
     mov    eax,shd_stencil_verts_A_ptr
     mov    ecx,3
   @@:
     push   ecx
     push   eax
     mfree  [eax]
     mov    eax,[esp]
     xor    edx,edx
     mov    [eax],edx
     add    eax,4
     mfree  [eax]
     pop    eax
     xor    edx,edx
     mov    [eax+4],edx
     add    eax,44
     pop    ecx
     loop   @b
     cmp    .mark,2
     jne   .end

   .st_alloc:


     mov     eax,[points_count_var]
     add     eax,20
     imul    eax,12
     mov     .St_size1_v,eax

     mov     eax,xres_var
     movzx   ebx,word[eax]
     movzx   eax,word[eax+2]
     imul    eax,ebx
     add     eax,40
     shl     eax,2
     mov     .St_size2_buf,eax
     mov     ebx,shd_stencil_verts_A_ptr
     mov     ecx,3
   @@:
     push    ecx
     push    ebx
     malloc  .St_size1_v
     mov     ebx,[esp]
     mov     [ebx],eax
     malloc  .St_size2_buf
     pop     ebx
     add     ebx,4
     mov     [ebx],eax
     add     ebx,40     ; mx
     pop     ecx
     loop    @b
   .end:
     mov     esp,ebp
     pop     ebp

ret
;=================================================================
normalize_all_light_vectors:
        mov     edi,lights
     @@:
        call    normalize_vector           ;       3dmath.inc
        add     edi,LIGHT_SIZE
        cmp     edi,lightsend
        jl      @b
ret
;=============================================================
;=============================================================
read_hrt:
     ; partly generated 3d object
     push       ebp
     mov        ebp,esp
     sub        esp,50

     .valhr       equ dword[ebp-4]
     .val2hr      equ dword[ebp-8]
     .val3hr      equ dword[ebp-12]
     .val4hr      equ dword[ebp-16]
     .triangles_normals_ptr          equ dword[ebp-20]    ; \
     .triangles_normals_rotated_ptr  equ dword[ebp-24]    ;  \
     .points_normals_ptr             equ dword[ebp-28]    ;  |
     .pcv                            equ dword[ebp-32]    ;  | > dont change order
     .tcv                            equ dword[ebp-36]    ;  |
     .points_r_ptr                   equ dword[ebp-40]    ;  /
     .triangles_ptr                  equ dword[ebp-44]    ; /

     lea        eax,[triangles_normals_ptr]
     lea        ebx,.triangles_normals_ptr
     mov        ecx,7
    .bb2:
     mov        [ebx],eax
     sub        ebx,4
     add        eax,4
     loop       .bb2

   ..factorhr  = 2

     mov    esi,long_pipe_derv_init
     mov    edi,long_pipe_derv+12
     mov    ecx,32 * ..factorhr
     lea    ecx,[ecx*3 + 8]
     or     edx,-1
     call   init_long_pipe_derives
   ; push   dword long_pipe_derv
   ; push   dword 16 * 16 * ..factorhr  + 8
   ; call   normalize_object1

       mov     edx,[long_pipe_vert_ptr]
       mov     eax,(2 + 3) shl 2             ; one segment
       mov     ebx,32 * 3 * ..factorhr + 8   ; segments count
       mov     ecx,long_pipe_derv
       mov     esi,1  ; bspl [lpcurve_tp]
       call    calc_long_curve
       call    zero_flags
       ; memory work
    ;  50000 element as  minimal
       xor     eax,'frea'
       call    free_mem_for_tp
       mov     eax,.tcv
       mov     ebx,.pcv
       mov     edx,49000
       mov     [eax],edx   ;dword 49000
       mov     [ebx],edx  ;dword 49000
       mov     eax,'alla'
       call    alloc_mem_for_tp1
       mov     esi,[long_pipe_vert_ptr]
       mov     ecx,32 * 3 * ..factorhr * (2 + 3 shl 2) ; whole pipe verts count
       ; calc long pipe
       mov     eax,8       ; rotary count per one turn
       mov     edx,0.019   ; radius
       movd    xmm0,edx
       mov     ebx,.triangles_ptr
       mov     edi,.points_r_ptr
       mov     ebx,[ebx]
       mov     edi,[edi]

; in:  esi  - ptr to curve vertices - middle points of pipe
;      ecx  - curve vertices count
;      eax  - rotary steps count as integer
;      xmm0 - radius, lowest dword float
;      ebx  - ptr to triangles list
;      edi  - ptr to p ipe vertices
; out: ecx  - triangles count
;      ebx  - vertices count

       call     do_long_pipe
       mov      eax,.tcv
       mov      edi,.pcv
       mov      [eax],ecx
       mov      [edi],ebx

;       mov     eax,ebx
;       imul    eax,12
       xchg     ecx,ebx
       mov      edi,.points_r_ptr
       add      eax,[edi]
       mov      edi,[edi]
     .l:
       mov      eax,[edi+8]
       mov      edx,[edi+4]
       mov      [edi+4],eax
       mov      [edi+8],edx
       add      edi,12
       loop    .l


        push    edi  ; end
        mov     eax,.points_r_ptr
        push    dword[eax]
        push    ebx
        call    normalize_object1

        mov     .valhr,1.43
        mov     .val2hr,0.12
        mov     .val3hr,0.6
        mov     edx,.points_r_ptr
        mov     ecx,.pcv
        mov     edx,[edx]
        mov     ecx,[ecx]
        fninit
      .fix:
        fld     dword[edx]
        fld     st
        fmul    .valhr
        fstp    dword[edx]
        fld     dword[edx+4]
        fadd    .val2hr
        fstp    dword[edx+4]
        fcos
        fmul    .val3hr
        fmul    dword[edx+8]
        fstp    dword[edx+8]
        add     edx,12
        loop    .fix

        mov     edx,.triangles_ptr       ; sense 'z' coof of nr vec fix
        mov     ecx,.tcv
        mov     edx,[edx]                ; sense 'z' coof of nr vec fix
        mov     ecx,[ecx]
      .b:
        mov     eax,[edx]
        push    dword[edx+4]
        pop     dword[edx]
        mov     [edx+4],eax
        add     edx,12
        loop    .b
        mov     eax,.pcv
        pop     edi
        push    dword [eax]
        mov     esi,hrt_points
        mov     ecx,hrt_points_count
        push    edi   ; first param of norm_ob
        push    ecx   ; sec param
        xorps    xmm0,xmm0

      .bb:
        xorps      xmm2,xmm2
        movq      xmm1,[esi]
        punpcklwd xmm1,xmm0
        pcmpgtw   xmm2,xmm1
        pslldq    xmm2,2
        orps       xmm1,xmm2
        cvtdq2ps  xmm1,xmm1
        movups    [edi],xmm1
        inc       dword [eax]
        add       edi,12
        add       esi,6
        loop      .bb
        call      normalize_object1
        call      init_triangles_normals
        call      init_point_normals
        xorps     xmm0,xmm0
        mov       eax,0.07
        movd      xmm0,eax
        shufps    xmm0,xmm0,11000000b

        mov       eax,.points_normals_ptr
        mov       esi,.points_r_ptr
        mov       ecx,.pcv
        mov       eax,[eax]
        mov       esi,[esi]
        mov       ecx,[ecx]
        imul      ecx,12
        add       ecx,esi  ;[points_r_ptr]
      .bb3:
        push      eax ecx
        mov       ecx,30
        mov       edx,64
        call      random
        mov       edx,eax
        imul      edx,12
        pop       ecx eax
        movups    xmm1,[eax]
        mulps     xmm1,xmm0
        movups    xmm2,[esi]
        addps     xmm2,xmm1
        movups    [esi],xmm2
        add       eax,edx
        add       esi,edx
        cmp       esi,ecx
        jb        .bb3

        mov       edi,.triangles_ptr
        mov       eax,.tcv
        mov       edi,[edi]
        mov       ebx,[eax]
        imul      ebx,12
        add       edi,ebx
        pop       edx
        mov       esi,hrt_triangles
        mov       ecx,hrt_triangles_count
        add       [eax],ecx
        cld
        lea       ecx,[ecx*3]
     .b3:
        xor       eax,eax
        lodsb
        add       eax,edx
        stosd
        loop      .b3
        mov       esp,ebp
        pop       ebp

ret


;=============================================================
alloc_mem_for_tp1:

;; in eax=1 - free all mem , full alloc
;;    eax=0 - not free mem, alloc all but [triangles_ptr], and [points_r_ptr]
;;    eax = 100 - alloc only for triangles_ptr and points_r_ptr not free at all
;;    eax=2 - not free mem full alloc


     push     ebp
     mov      ebp,esp

    .mark   equ dword[ebp-4]
    .pcv    equ dword[ebp-8]
    .tcv    equ dword[ebp-12]

     push     eax
     mov      edx,[points_count_var]
     mov      ebx,[triangles_count_var]

     mov      ecx,50000
     cmp      edx,ecx          ; set minimum
     cmovb    edx,ecx
     cmp      ebx,ecx
     cmovb    ebx,ecx
     mov      eax,.mark
     push     edx
     push     ebx
     cmp      eax,'firs'      ; first allocation
     je       .l1

     mov      eax,.mark
     cmp      eax,'alla'      ; whole allocation
     je       .l1
     cmp      eax,'tpon'      ; tpon only for tri and vert
     je       .l1
     or       eax,eax
     jz       .no_tp
     cmp      eax,2
     je       .l1
     cmp      eax,100
     je       .l1
     call     free_mem_for_tp
;     jmp     .no_tp
  .l1:
     mov      eax,.pcv
     imul     eax,12
     add      eax,40
     malloc   eax
     mov      [points_r_ptr],eax
     mov      eax,.tcv
     imul     eax,12
     add      eax,65536
     malloc   eax
     mov      [triangles_ptr],eax
     cmp      .mark,'tpon'
     je       .end
     cmp      .mark,100
     je       .end
 .no_tp:
 .n_ch:
     cmp      [stencil_s_flag],1
     jne      @f
     mov      al,2
     call     re_alloc_stenc_shadows
    @@:
     mov      eax,.tcv
     imul     eax,24
     add      eax,65536
     malloc   eax
     mov      [edges_ptr],eax

   ;  mov       eax,.pcv
   ;  imul     eax,12
   ;  add      eax,20
   ;  malloc   eax
   ;  mov      [shadow_vertices_ptr],eax

     mov      eax,.tcv
     imul     eax,12
     add      eax,65536
     push     eax
     malloc   eax
     mov      [triangles_normals_ptr],eax
     pop      eax
     malloc   eax
     mov      [triangles_normals_rotated_ptr],eax
     mov      ebx,.pcv
     imul     ebx,12
     add      ebx,65536
     malloc   ebx
     mov      [points_normals_ptr],eax
     malloc   ebx
     mov      [points_normals_rotated_ptr],eax
     malloc   ebx
     mov      [points_rotated_ptr],eax
     mov      ebx,.pcv
     shl      ebx,2
     add      ebx,20
     malloc   eax
     mov      [tex_points_ptr],eax
     shl      ebx,1
     malloc   ebx
     mov      [tex_points_f_ptr],eax
   .end:
     mov      esp,ebp
     pop      ebp
ret
;==================================================================
free_mem_for_tp:
;    eax = 33 -> not free for tris and verts
   push    ebp
   mov     ebp,esp
   sub     esp,64

    .triangles_normals_ptr         equ dword[ebp-64]
    .triangles_normals_rotated_ptr equ dword[ebp-60]
    .points_normals_ptr            equ dword[ebp-56]
    .points_count_var              equ dword[ebp-52]
    .triangles_count_var           equ dword[ebp-48]
    .points_r_ptr                  equ dword[ebp-44]
    .triangles_ptr                 equ dword[ebp-40]
    .points_rotated_ptr            equ dword[ebp-36]
    .points_normals_rotated_ptr    equ dword[ebp-32]
    .edges_ptr                     equ dword[ebp-28]
    .edges_count                   equ dword[ebp-24]
;   .edge_s_d_ptr                  equ dword[ebp-20]
;   .screen_ptr                    equ dword[ebp-16]
;   .Zbuffer_ptr                   equ dword[ebp-12]
;   .ptr                   equ [ebp-4]


    cld
    lea      esi,[triangles_normals_ptr]
    lea      edi,.triangles_normals_ptr
    mov      ecx,11
    rep      movsd
    cmp      eax,'frea' ; free all
    je       .freeall
    cmp      eax,'notp'
    je       .no_tp
    cmp      eax,33
    je       .no_tp
  .freeall:
    mfree   .points_r_ptr
    mfree   .triangles_ptr
  .no_tp:

   mfree    .edges_ptr
;  ; invoke  VirtualFree,[shadow_vertices_ptr] , 0, ebx
   mfree    .triangles_normals_ptr
   mfree    .triangles_normals_rotated_ptr
   mfree    .points_normals_ptr
   mfree    .points_normals_rotated_ptr
   mfree    .points_rotated_ptr
   mfree    [tex_points_ptr]
   mfree    [tex_points_f_ptr]
   mfree    [chunks_ptr]
 .end:
   mov      esp,ebp
   pop      ebp
ret
;===================================================================
read_tp_variables1:            ; read [triangles_count_var] and ...
                                ; ..[points_count_var]
; in:   eax -> ptr to 3ds file
;       ebx -> file size
;       edx = 1 -> read chunks count
; out:  ecx -> points count
;       ebx -> triangles count
;       edx -> chunks number
        push ebp
        mov  ebp,esp
        sub  esp,32
        .tri_count  equ [ebp-4]
        .vert_count equ [ebp-8]
        .FileSize   equ [ebp-12]
        .EndFile    equ [ebp-16]
        .fe         equ [ebp-16]
        .chunks_c   equ dword[ebp-20]
        .rch        equ dword[ebp-24]
        .fem2       equ dword[ebp-28]
        .fem1       equ dword[ebp-32]

        xor      esi,esi
        mov     .rch,edx
        mov     .chunks_c,esi
        mov     .FileSize,ebx
        xor     ebx,ebx
        mov     .vert_count,ebx
        mov     .tri_count,ebx
        mov     esi,eax  ;[File_ptr]

        cmp     [esi],word 4D4Dh
        je      @f ;Must be legal .3DS file
        xor     eax,eax
        ret
    @@:
        mov     eax,dword[esi+2]
        cmp     eax,.FileSize ;This must tell the length
        je      @f
        xor     eax,eax
        ret
     @@:
        add     eax,esi
        mov     .EndFile,eax
        dec     eax
        mov     .fem1,eax
        dec     eax
        mov     .fem2,eax
        xor     eax,eax
        add     esi,6
      @@:
        cmp     [esi],word 3D3Dh
        je      @f
        cmp     esi,.fem2 ;.EndFile
        ja      .ex1
        add     esi,[esi+2]
        jmp     @b
      @@:
        add     esi,6
      .find4k:
        cmp     [esi],word 4000h
        je      @f
        cmp     esi,.fem2
        ja     .ex1

        add     esi,[esi+2]
        cmp     esi,.fe  ;.FileSize
        jc      .find4k
        jmp     .exit
      @@:
        add     esi,6
      @@:
        cmp     esi,.fe
        ja      .ex1
        cmp     [esi],byte 0
        je      @f
        inc     esi
        jmp     @b
      @@:
        inc     esi
      @@:
        cmp     esi,.fe ;m2
        ja      .ex1
        cmp     [esi],word 4100h
        je      @f
        cmp     esi,.fem2
        ja     .ex1          ; some 3ds files needs thise check

        add     esi,[esi+2]
        jmp     @b
      @@:
        add     esi,6
      @@:
        cmp     esi,.fe ;m2
        ja      .ex1
        cmp     [esi],word 4110h
        je      @f
        cmp     esi,.fem2
        ja      .ex1
        cmp     dword[esi+2],eax
        je      .find4k

        add     esi,[esi+2]
        jmp     @b
      @@:
        movzx   ecx,word[esi+6]
        add     .vert_count,ecx
        mov     edx,ecx
        add     esi,8
        imul    ecx,6
        jc      .ex1

        add     ebx,ecx
        jc      .ex1
        add     ecx,ecx
        add     esi,ecx
        jc      .ex1
      @@:
        cmp     esi,.fe
        jae     .ex1
        cmp     [esi],word 4120h
        je      @f
        cmp     esi,.fem2        ; some 3ds files needs thise check
        ja      .ex1
        add     esi,[esi+2]
        jmp     @b
      @@:
        movzx   ecx,word[esi+6]
        inc     .chunks_c
        add     .tri_count,ecx
        add     esi,8
        shl     ecx,3
        add     esi,ecx
        jmp     .find4k
    ;    mov     eax,-1 ;<---mark if OK
     .ex1:
     .exit:
        mov     ecx,dword .vert_count
        mov     ebx,dword .tri_count
        xor     edx,edx
        cmp     .rch,1
        jne     @f
        mov     edx,.chunks_c
      @@:
        mov     esp,ebp
        pop     ebp
ret

;free_screen_mem:
;  not used
; params - some globals
;     invoke   VirtualFree ,[edit_tri_area_ptr],0 , MEM_RELEASE
;     invoke   VirtualFree ,[slices_counter_ptr],0 , MEM_RELEASE
;     invoke   VirtualFree ,[screen_ptr],0 , MEM_RELEASE
;     invoke   VirtualFree ,[Zbuffer_ptr],0 , MEM_RELEASE
;     invoke   VirtualFree ,[edit_buf_ptr],0 , MEM_RELEASE
;     invoke   VirtualFree ,[shd_buffer_ptr],0 , MEM_RELEASE
;
;ret

; read from 3ds file
;in:  eax - ptr to triangles
;     ebx - ptr to vertices
;     ecx - ptr to file begin
;     edx - ptr to file end
;out: ecx - points (vertices) count
;     edx - triangles count
read_from_file:
;; this procedure coded orginally by Madis Kalme
;; Thanks a lot Madis!!!
;; I extend it to work with objects above 65536 vertices
        push         ebp
        mov          ebp,esp
        sub          esp,44
        .triangles_p equ [ebp-4]
        .vert_p      equ [ebp-8]
        .file        equ [ebp-12]
        .file_end    equ [ebp-16]
        .fe          equ [ebp-16]    ; alias
        .vert_cnt    equ [ebp-20]
        .tri_cnt     equ [ebp-24]
        .cur_ch      equ dword[ebp-28]
        .cur_chp     equ dword[ebp-32]
        .cccnt       equ dword[ebp-36]
        .fem2        equ dword[ebp-40]
        .fem1        equ dword[ebp-44]

        mov     .triangles_p,eax
        mov     .vert_p,ebx
        mov     .file,ecx
        mov     edi,eax  ;[triangles_ptr]
        xor     ebx,ebx
        mov     dword .vert_cnt,ebx
        mov     dword .tri_cnt,ebx
        mov     esi,ecx
        cmp     [esi],word 4D4Dh
        jne     .exit ;Must be legal .3DS file
;        cmp     dword[esi+2],EndFile-SourceFile
;        jne     .exit ;This must tell the length
        mov     eax,dword[esi+2]
  ;      cmp     eax,[fsize]
  ;      jne     .exit
        add     eax,esi
        mov     .file_end,eax
        dec     eax
        mov     .fem1,eax
        dec     eax
        mov     .fem2,eax
        xor     eax,eax
        mov     .cccnt,eax
        add     esi,6
      @@:
        cmp     [esi],word 3D3Dh
        je      @f
        cmp     esi,.fem2       ; some 3ds files needs thise check
        ja      .ex1
        add     esi,[esi+2]
        jmp     @b
      @@:
        add     esi,6
      .find4k:
        cmp     [esi],word 4000h
        je      @f
        cmp     esi,.fem2
        ja     .ex1
        add     esi,[esi+2]
        cmp     esi,.file_end
        jc      .find4k
        jmp     .exit
      @@:
        add     esi,6
      @@:
        cmp     [esi],byte 0
        je      @f
        cmp     esi,.fem1
        ja     .ex1
        inc     esi
        jmp     @b
      @@:
        inc     esi
      @@:
        cmp     esi,.fe
        ja      .ex1
        cmp     [esi],word 4100h
        je      @f
        cmp     esi,.fem2
        ja     .ex1          ; some 3ds files needs thise check

        add     esi,[esi+2]
        jmp     @b
      @@:
        add     esi,6
      @@:
        cmp     esi,.fe  ;m2
        ja      .ex1
        cmp     [esi],word 4110h
        je      @f

        cmp     dword[esi+2],0
        je      .find4k

        add     esi,[esi+2]
        jmp     @b
      @@:
        movzx    ecx,word[esi+6]       ; word
        add      .vert_cnt,ecx
        mov      edx,ecx
        add      esi,8
        push     edi
        mov      edi,.vert_p
        or       ecx,ecx
        jz       .done
     @@:
        cld
        lea      ecx,[ecx*3]
        rep      movsd
        mov      .vert_p,edi
     .done:
        pop      edi
      @@:
        cmp     [esi],word 4120h
        je      @f
        add     esi,[esi+2]
        jmp     @b
      @@:
        movzx   ecx,word[esi+6]
        add     .tri_cnt,ecx
        add     esi,8
        movd    xmm1,.cccnt  ;eax
        shufps  xmm1,xmm1,0
        movd    xmm5,.cur_ch
        pshuflw xmm5,xmm5,01000100b
        shufps  xmm5,xmm5,0
     @@:
     .two:
        xorps      xmm3,xmm3
        movq      xmm0,[esi]
        punpcklwd xmm0,xmm3 ;[the_zero]
        paddd     xmm0,xmm1
        movq      [edi],xmm0
        shufps    xmm0,xmm0,00000010b
        movd      [edi+8],xmm0
        add       edi,12
        add       esi,8

       @@:
        loop      .two
        inc       .cur_ch
        add       .cccnt,edx
        jmp       .find4k
      .ex1:
        or         eax,-1 ;<---mark if OK
      .exit:
        mov        ecx,dword .vert_cnt
        mov        edx,dword .tri_cnt
        mov        ebx,.file_end
        mov        esp,ebp
        pop        ebp
ret

;====================================================================
init_triangles_normals:  ; orginally by Mikolaj Feliks
                         ; some changes by macgub

         ; in:
         ;    if al == 'r'  than ebx == points to calculate
         ;

        push     ebp
        mov      ebp,esp
        sub      esp,20

        .pts_ptr equ dword[ebp-4]
        .vec     equ dword[ebp-20]
        prompt   prompt_norm
        mov      edx,[points_r_ptr]
        cmp      al,'r'
        cmovne   ebx,edx
        push     ebx
        pop      .pts_ptr
        mov      ecx,[triangles_count_var]
        mov      edi,[triangles_normals_ptr]
        mov      esi,[triangles_ptr]
        cld
     @@:
        lodsd
        xchg     eax,ebx
        lodsd
        xchg     edx,eax
        lodsd

        imul     eax,12
        imul     ebx,12
        imul     edx,12
        add      eax,.pts_ptr
        add      ebx,.pts_ptr
        add      edx,.pts_ptr
        push     edi
        movups   xmm0,[eax]
        movups   xmm1,[ebx]
        movups   xmm2,[edx]
        subps    xmm0,xmm1
        subps    xmm2,xmm1
        movaps   xmm1,xmm2
        call     cross_reg
        lea      edi,.vec
        movups   [edi],xmm0
        call     normalize_vector
        movups   xmm0,[edi]
        pop      edi
        movups   [edi],xmm0
        add      edi,12
        loop     @b

        cls
        mov     esp,ebp
        pop     ebp
ret
;=====================================================================
init_point_normals:

    .end_ptr   equ dword[ebp-4]
    .t_ptr     equ dword[ebp-8]
    .ptr2      equ dword[ebp-12]

    push     ebp
    mov      ebp,esp
    sub      esp,12

    mov     ebx,[triangles_count_var]
    push    ebx
    imul    ebx,24
    mov     .end_ptr,ebx
    add     ebx,1000
    malloc  ebx
    mov     .t_ptr,eax
    add     .end_ptr,eax
    malloc  ebx
    mov     .ptr2,eax

    mov     edi,.t_ptr
    xor     eax,eax
    mov     esi,[triangles_ptr]
    pop     ecx

    cld
  @@:
    movsd          ; first - vert index, sec tri index
    stosd
    movsd
    stosd
    movsd
    stosd
    inc      eax
    loop     @b


    mov      esi,.t_ptr
    mov      edi,.ptr2
    mov      ecx,[triangles_count_var]
    lea      ecx,[ecx*3]
    call     sort_hybrid1

    mov      esi,.t_ptr
    mov      edi,[points_normals_ptr]
  .ag1:
    cmp      esi,.end_ptr
    jae      .enn
    lodsd
    mov      edx,eax
    xorps     xmm1,xmm1
   @@:
    cmp      esi,.end_ptr
    jae      .enn
    lodsd
    imul     eax,12
    add      eax,[triangles_normals_ptr]
    movups   xmm0,[eax]
    addps    xmm1,xmm0        ;                  vv
    lodsd
    cmp      eax,edx
    je       @b
    sub      esi,4
    movups   [edi],xmm1
    call     normalize_vector
    add      edi,12
    jmp      .ag1
  .enn:
    mfree    .t_ptr
    mfree    .ptr2


    mov      esp,ebp
    pop      ebp

ret
;===================================================================
draw_menu:
;    in:
;       eax <> 0 - skip clear monu screen buffer
    or     eax,eax
    jnz    .ffa

    mov    edi,menu_screen
    mov    ecx,MXRES*MYRES   ;+ IN_CNST)
    xor    eax,eax
    cld
    rep    stosd

  .ffa:

    mov    esi,menu_data
  .lab:
    cld
    push   esi
    mov    ax,[esi+2]
    shl    eax,16
    mov    ax,[esi+6]
    mov    bx,[esi+4]
    shl    ebx,16
    mov    bx,[esi+8]
    push   esi
    mov    esi,MXRES
    movd   xmm2,esi
    movd   xmm7,esi
    mov    esi,menu_screen
    movd   xmm1,esi
    mov    esi,0x0000ff00
    movd   xmm3,esi
    mov    esi,MYRES
    movd   xmm5,esi
    shufps xmm5,xmm5,10010011b
    orps    xmm7,xmm5
    xorps   xmm6,xmm6
    call   write_frame
    pop    esi
    mov    eax,[esi+2]      ; write button desc
    ror    eax,16
    add    eax,0x00030000
    mov    ebx,font_table + 62 ; /   font_tab2 + 62
    mov    ecx,MXRES shl 16 + MYRES
    add    esi,10
    mov    edi,menu_screen
    mov    edx,16 ; / 9
    call   write_text1
    add    eax,90 shl 16 + 0      ; write flag of button
    or     ebx,-1
    cmp    dword[esi+13],ebx
    je     @f
    movzx  edi,byte[esi+12]
    imul   edi,5  ;[i5]
    mov    ebx,font_table + 62 ; /   font_tab2 + 62
    mov    esi,[esi+13]
    add    esi,edi
    mov    edi,menu_screen
    mov    edx,16 ; / 9
    call   write_text1
   @@:
    pop    esi
    add    esi, 31
    or     ebx,-1
    cmp    word[esi],bx
    jne    .lab

    stretch_menu

ret
;=================================================================
random_point_light_position:

;  rdtsc
;  mov      [rand_seed],ax
  xor      ebx,ebx
 @@:
  push     ebx
  mov      ecx, -1000
  mov      edx, 1000
  call     random
  cvtsi2ss xmm0,eax
  pop      ebx
  movss    [point_light_coords+ebx],xmm0
  add      ebx,4
  cmp      ebx,8
  jnz      @b

  xor      ebx,ebx
  mov      eax,255
  cvtsi2ss xmm1,eax   ;[i255d]  ;eax
 @@:
  push     ebx
  xor      ecx,ecx
  mov      edx,255
  call     random
  cvtsi2ss xmm0,eax
  divss    xmm0,xmm1
  pop      ebx
  movss    [plane_equation+ebx],xmm0
  add      ebx,4
  cmp      ebx,8
  jnz      @b
ret
;===========================================================
malloc_proc:
  pop_abi_regs
  invoke   VirtualAlloc,NULL,eax,MEM_COMMIT+MEM_RESERVE,PAGE_EXECUTE_READWRITE
  or       eax,eax
  jnz      .malloc_flag
  call     mem_error
;  invoke   MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
 .malloc_flag:
  malloc_proc_end:
  push_abi_regs
ret

mfree_proc:
    pop_abi_regs
    invoke  VirtualFree ,eax ,0 , MEM_RELEASE
    push_abi_regs
ret
;===============================================================
mem_error:
  invoke  MessageBox,NULL,_error_mem,NULL,MB_ICONERROR+MB_OK
  invoke  Sleep,500
;  invoke  ReleaseDC,[hwnd],[hdc]
;  invoke  DestroyWindow,[hwnd]
;  invoke  ExitProcess,[msg.wParam]
ret

include 'tesselate.inc'
include '3dmath.inc'
include 'procs_a.inc'
include 'procs_b.inc'
include 'procs_c.inc'
include 'sort.inc'
include 'chunks.inc'
include 'arbitrary_vector.inc'
include 'asc.inc'
include 'asc_header.inc'
include 'menu.inc'
include 'edit.inc'
include 'bezier_surface.inc'
include 'long_pipe.inc'
include 'normals.inc'
include 'file.inc'
include 'write_files.inc'

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; data
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; data
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
section '.data' data readable writeable
   _class       TCHAR      'Win3ds',0
   _title       TCHAR      'Ave Cruce Salus Mea',0
   _error       TCHAR      'Startup failed.',0
   _error_mem   TCHAR      'Memory fail.',0
   fakebitmap:  dd 10 dup     20
   include     'data.inc'

section     '.idata' import data readable writeable

    library kernel32,'KERNEL32',user32,'USER32',gdi32,'GDI32',winmm,'WINMM' , comdlg32,'COMDLG32'    ;   timing,'timing.dll'
    include '.\include\api\kernel32.inc'
    include '.\include\api\user32.inc'
    include '.\include\api\gdi32.inc'
    include '.\include\api\comdlg32.inc'



;  dd 0,0,0,RVA kernel_name,RVA kernel_table
;  dd 0,0,0,RVA user_name,RVA user_table
;  dd 0,0,0,0,0

;  kernel_table:
;    ExitProcess dq RVA _ExitProcess
;    dq 0
;  user_table:
;    MessageBoxA dq RVA _MessageBoxA
;    dq 0

;  kernel_name db 'KERNEL32.DLL',0
;  user_name db 'USER32.DLL',0
;
;  section '.reloc' fixups data readable discardable      ; needed for Win32s
