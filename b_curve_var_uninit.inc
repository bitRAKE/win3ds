    global_points_counter dd ?
    step       dd ?
    ipx        dw ?
    ipy        dw ?
 ;   counter    dw ?
align 16
 step8:
 step4:
    rd 4
    rd 4
    rd 4
    rd 4
align 16
    maxx:
      rd 4
    maxy:
      rd 4

align 32
 Bpx1:	   dd ?
    Bpx2   dd ?
    Bpx3   dd ?
    Bpx4   dd ?
 px5:
    rd	  4
 Bpy1:	   dd ?
    Bpy2   dd ?
    Bpy3   dd ?
    Bpy4   dd ?
 py5:
    rd	  4
 Bpz1:	   dd ?
    Bpz2   dd ?
    Bpz3   dd ?
    Bpz4   dd ?
 pz5:
    rd	  4
 t1:	 dd ?
    t2	 dd ?
    t3	 dd ?
    t4	 dd ?
    t5	 dd ?
    t6	 dd ?
    t7	 dd ?
    t8	 dd ?

 a1:	 dd ?
    a2	 dd ?
    a3	 dd ?
    a4	 dd ?
    rd	 4
 b1:	 dd ?
    b2	 dd ?
    b3	 dd ?
    b4	 dd ?
    rd	 4
 c1:	 dd ?
    c2	 dd ?
    c3	 dd ?
    c4	 dd ?
    rd	 4
 d1:	 dd ?
    d2	 dd ?
    d3	 dd ?
    d4	 dd ?
    rd	 4

    rest dd ?
    px	 dd ?
    py	 dd ?
    pz	 dd ?
    t	 dd ?
    a	 dd ?
    b	 dd ?
    c	 dd ?
    d	 dd ?
Bp1x  dd  ?
Bp1y  dd  ?
Bp1z  dd  ?

Bp2x  dd  ?
Bp2y  dd  ?
Bp2z  dd  ?

Bp3x  dd  ?
Bp3y  dd  ?
Bp3z  dd  ?

Bp4x  dd  ?
Bp4y  dd  ?
Bp4z  dd  ?