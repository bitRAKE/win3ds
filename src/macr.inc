
macro malloc  arg1
{
      mov     eax,arg1
      call    malloc_proc
}

macro mfree arg1
{

 ;   push    eax
 ;   mov     eax,arg1
 ;   call    mfree_proc
 ;   pop     eax
 ;   push     eax
    mov      eax,arg1
    call     mfree_proc
 ;   pop      eax
  ;  pop_abi_regs
  ;  invoke  VirtualFree ,arg1 ,0 , MEM_RELEASE
  ;  push_abi_regs
}

macro pop_abi_regs
{

; push	  esi esi edi ebx
;  movups  xmm0,[esp]
;  movups  [ABI_regs],xmm0
;  add	   esp,16
}

macro push_abi_regs
{
;  movups  xmm0,[ABI_regs]
;  sub	   esp,16
;  movups  [esp],xmm0
;  pop	   ebx edi esi esi

}

macro dbg_ptr arg1
{
   push     ebx
   push     ecx
   mov	    ebx,arg1
   mov	    ecx,3
 @@:
   vmovups  ymm0,[ebx]
   vmovups  ymm1,[ebx+32]
   vmovups  ymm2,[ebx+64]
   vmovups  ymm3,[ebx+96]
   int3
   add	    ebx,128
   loop     @b
   pop	    ecx
   pop	    ebx
}

macro dbg_ptr_lea arg1
{
   push     ebx
   push     ecx
   lea	    ebx,arg1
   mov	    ecx,3
 @@:
   vmovups  ymm0,[ebx]
   vmovups  ymm1,[ebx+32]
   vmovups  ymm2,[ebx+64]
   vmovups  ymm3,[ebx+96]
   int3
   add	    ebx,128
   loop     @b
   pop	    ecx
   pop	    ebx
}


macro display_buff wid, hei, buff
{


    mov   [bmi1.biSize],sizeof.BITMAPINFOHEADER
    mov   eax,wid
    mov   [bmi1.biWidth],eax  ;XRES
    mov   edx,hei

;    add   edx,30
    neg   edx

    mov [bmi1.biHeight],edx ;-YRES-30
    mov [bmi1.biPlanes],1
    mov [bmi1.biBitCount],32
    mov [bmi1.biCompression],BI_RGB

    mov [bmi1.biSizeImage],0
    mov [bmi1.biXPelsPerMeter],0
    mov [bmi1.biYPelsPerMeter],0
    mov [bmi1.biClrUsed],0
    mov [bmi1.biClrImportant],0

    invoke  StretchDIBits,[hdc],0,30,wid,hei,0,0,wid,hei,buff,bmi1,0,SRCCOPY
    invoke  Sleep,3333
}





