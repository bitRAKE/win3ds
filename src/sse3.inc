




macro dpps arg1,arg2,arg3

{

  if arg3 = 01110111b

       push     ebp
       mov      ebp,esp
       sub      esp,50
       and      ebp,-16
       mulps    arg1,arg2
       movaps   [ebp-16],arg1
       shufps   arg1,arg1,11001001b
       movaps   [ebp-32],arg1
       shufps   arg1,arg1,11001001b
       addps    arg1,[ebp-16]
       addps    arg1,[ebp-32]
       movaps   [ebp-16],arg1
       movss    arg1,[ebp-16]
       shufps   arg1,arg1,11000000b
       add      esp,50
       pop      ebp

  end if

  if  arg3 = 0xff
       push     ebp
       mov      ebp,esp
       sub      esp,70
       and      ebp,-16
       mulps    arg1,arg2
       movaps   [ebp-16],arg1
       shufps   arg1,arg1,00111001b
       movaps   [ebp-32],arg1
       shufps   arg1,arg1,00111001b
       movaps   [ebp-48],arg1
       shufps   arg1,arg1,00111001b
       addps    arg1,[ebp-16]
       addps    arg1,[ebp-32]
       addps    arg1,[ebp-48]
       shufps   arg1,arg1,0
;       movaps   [ebp-16],arg1
;       movss    arg1,[ebp-16]
;       shufps   arg1,arg1,11000000b
       add      esp,70
       pop      ebp

  end if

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


