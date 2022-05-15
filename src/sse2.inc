macro haddps1 arg1, arg2
{
   push    ebp
   mov     ebp,esp
   sub     esp,40
   and     ebp,-16
   movaps  [ebp-16],arg2
   movaps  arg1,arg2
   shufps  arg1,arg1,11110101b
   addps   arg1,[ebp-16]
   shufps  arg1,arg1,10100000b
   add     esp,40
   pop     ebp
}
macro haddps arg1, arg1
{
   push    ebp
   mov     ebp,esp
   sub     esp,40
   and     ebp,-16
   movaps  [ebp-16],arg1
   shufps  arg1,arg1,10110001b
   addps   arg1,[ebp-16]
   shufps  arg1,arg1,11001100b
   add     esp,40
   pop     ebp
}