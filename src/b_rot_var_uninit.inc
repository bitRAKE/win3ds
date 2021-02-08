
    include  'b_curve_var_uninit.inc'
    Bbmi      BITMAPINFOHEADER
    align 16
    Bbuffer:
       rd BXRES*BYRES + 655360
;    Bpoints:          ; buffer for single bezier curve
;       rd 655360

