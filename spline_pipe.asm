


init_sp_derives:    ; fill spline pipes derives coords. with rand. dd float numbers
  movss     xmm1,65536.0
  xor	    ebx,ebx
  mov	    ecx,SP_DERIV_COUNT*3
@@:
  push	    ecx
  push	    ebx
  xor	    ecx,ecx
  mov	    edx,65536
  call random
  cvtsi2ss  xmm0,eax
  divss     xmm0,xmm1
  pop	    ebx
  movss     [sp_derives+ebx],xmm0
  add	    ebx,4
  pop	    ecx
  loop	    @b
ret