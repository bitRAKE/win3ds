


macro dbg_ptr arg1
{
   push     ebx
   push     ecx
   mov      ebx,arg1
   mov      ecx,3
 @@:
   vmovups  ymm0,[ebx]
   vmovups  ymm1,[ebx+32]
   vmovups  ymm2,[ebx+64]
   vmovups  ymm3,[ebx+96]
   int3
   add      ebx,128
   loop     @b
   pop      ecx
   pop      ebx
}


macro display_buff
{


    mov   [bmi1.biSize],sizeof.BITMAPINFOHEADER
    mov   eax,1000
    mov   [bmi1.biWidth],eax  ;XRES
    mov   edx,1000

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

    invoke StretchDIBits,[hdc],0,30,1000,1000,0,0,1000,1000,.z_buff,bmi1,0,SRCCOPY
    invoke  Sleep,3333
}





