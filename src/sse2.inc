macro haddps arg1, arg1
{
   push    ebp
   mov     ebp,esp
   sub     esp,50
   and     ebp,-16
   movaps  [ebp-16],arg1
   shufps  arg1,arg1,10110001b
   addps   arg1,[ebp-16]
   shufps  arg1,arg1,11001100b
   add     esp,50
   pop     ebp
}              