    Bx1_axis:
		 dd ?
    By1_axis	 dd ?
    Bz1_axis	 dd ?
    Bx2_axis:
		 dd ?
    By2_axis	 dd ?
    Bz2_axis	 dd ?

    Bbyteswritten  dd ?
    Bfile_handle   dd ?
    Btriangles_count dd ?

    Bx_axis_v:
		 dd ?
    y_axis_v	 dd ?
    z_axis_v	 dd ?
    Bmatrix	 rb 36
    Bsinus	 dd ?
    Bcosinus	 dd ?
    Bfile_size	 dd ?



    Bmove_flag	   dd ?  ; mark if crucial point is moved
    Bcrucial_point dd ?  ;
    include  'b_curve_var_uninit.inc'
    Bcounter	dw ?
    Bbmi      BITMAPINFOHEADER
    align 16
    Bbuffer:
       rd BXRES*BYRES
    Bpoints:	      ; buffer for single bezier curve
       rd 655360
    Bpoints_r:	      ; buffer for whole rotary object
       rd 655360
    Btriangles:
       rd 655360
    Bfile_buffer:
       rd 655360
    Biderives:
       rb 655360

if 0

    Bipx1:
		 dw 0
    Bipy1	 dw 0
    Bipx2	 dw 40
    Bipy2	 dw 320
    Bipx3	 dw 150
    Bipy3	 dw 90
    Bipx4	 dw 170
    Bipy4	 dw 220

    Bix1_axis:
		dw 100
    Biy1_axis	  dw 100
;    iz1_axis	  dw 0
    Bix2_axis:
		dw 30
    Biy2_axis	  dw 30
 ;   iz2_axis	  dw 0
 end if