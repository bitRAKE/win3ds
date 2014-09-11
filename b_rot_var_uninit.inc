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
    Bbuffer:
       rd BXRES*BYRES
    Bpoints:	      ; buffer for single bezier curve
       rd 65536
    Bpoints_r:	      ; buffer for whole rotary object
       rd 65536
    Btriangles:
       rd 65536
    Bfile_buffer:
       rd 65536