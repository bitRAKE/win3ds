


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

