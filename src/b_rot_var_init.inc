   Bfile_name	 db 'object.3ds',0
   Brotary_steps  dd BROTARY_STEPS
   Bcurve_pointer db 0
;   Bsave_flag     db 0
   Bscreen_width_var dd BXRES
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
end if
    Bix1_axis:
		dw 15
    Biy1_axis	  dw 15
;    iz1_axis     dw 0
    Bix2_axis:
		dw 30
    Biy2_axis	  dw 30
 ;   iz2_axis     dw 0

 include 'b_curve_var_init.inc'