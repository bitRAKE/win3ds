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
macro haddps arg1, arg2
{
   push    ebp
   mov     ebp,esp
   sub     esp,40
   and     ebp,-16
   movaps  [ebp-16],arg2
   shufps  arg1,arg1,10110001b
   addps   arg1,[ebp-16]
   shufps  arg1,arg1,11001100b
   add     esp,40
   pop     ebp
}

macro hsubps arg1,arg2
{
   push    ebp
   mov     ebp,esp
   sub     esp,48
   and     ebp,-16
   movaps  [ebp-16],arg2
   shufps  arg1,arg1,10110001b
   subps   arg1,[ebp-16]
   movaps  [ebp-32],arg1
   movaps  arg2,[ebp-16]
   movaps  arg1,[ebp-32]

;   subps   arg2,arg1
;   movaps  arg1,arg2
;   subps   arg1,[ebp-16]
   shufps  arg1,arg1,11011101b
   add     esp,48
   pop     ebp
}



macro addsubps arg1, arg2
{
   push    ebp
   mov     ebp,esp
   sub     esp,56
   and     ebp,-16
   movaps  [ebp-16],arg2
   movaps  [ebp-32],arg1
   addps   arg1,arg2
   
   shufps  arg1,arg1,00001101b  ; lowest - add  
   movlps  [ebp-48],arg1
   movaps  arg1,[ebp-32]
   subps   arg1,[ebp-16]
   shufps  arg1,arg1,10000000b  ; hst - sub  
   movaps  arg2,[ebp-16]
   movlps  arg1,[ebp-48]
   shufps  arg1,arg1,01110010b
   add     esp,56
   pop     ebp
}

macro popcnt   arg1,arg2
{

    push        dword 32
    push        arg2
    push        dword 0
  @@:
    shr         dword [esp+4],1
    adc         dword [esp],0
    dec         dword [esp+8]
    jnz         @b
    pop         arg1
    add         esp,8
  ;  pop         arg1
  ;  pop         arg1
  ;  pop         arg1
}

