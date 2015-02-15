maxcountervar dw BSTEPS
;i3   dw  3
f4   dd  4.0
align 16

const1:
 dd 1.0, 1.0, 1.0, 1.0
align 32
const3:
 dd 3.0, 3.0, 3.0, 3.0
 dd 3.0, 3.0, 3.0, 3.0
const4:
 dd 4.0, 4.0, 4.0, 4.0
align 32
const8:
 dd 8.0, 8.0, 8.0, 8.0, 8.0, 8.0, 8.0, 8.0
const1234:
 dd 1.0, 2.0, 3.0, 4.0
 dd 5.0, 6.0, 7.0, 8.0
minxy:
     dd  1.0, 1.0, 1.0, 1.0
constrecipr6:
     dd  0.1666666666666667
     dd  0.1666666666666667
     dd  0.1666666666666667
     dd  0.1666666666666667
;constsign:
;     dd 0x7FFFFFFF
;     dd 0x7FFFFFFF
;     dd 0x7FFFFFFF
;     dd 0x7FFFFFFF

if 0

p1x  dd  50.0
p1y  dd  50.0
p1z  dd  0.0

p2x  dd  25.0
p2y  dd  150.0
p2z  dd  0.0

p3x  dd  150.0
p3y  dd  150.0
p3z  dd  0.0

p4x  dd  125.0
p4y  dd  50.0
p4z  dd  0.0
end if
 ;    universal formula  to get Bezier curve
 ;   P.x= (1-t)^3*P_1.x + 3*(1-t)^2*t*P_2.x + 3*(1-t)*t^2*P_3.x + t^3*P_4.x
 ;   P.y= (1-t)^3*P_1.y + 3*(1-t)^2*t*P_2.y + 3*(1-t)*t^2*P_3.y + t^3*P_4.y
 ;   P.z= (1-t)^3*P_1.z + 3*(1-t)^2*t*P_2.z + 3*(1-t)*t^2*P_3.z + t^3*P_4.z
 ;   px = a*p1x + b*p2x + c*p3x + d*p4x
 ;   a  = (1-t)^3
 ;   b  = 3*(1-t)^2*t
 ;   c  = 3*(1-t)*t^2
 ;   d  = t^3
