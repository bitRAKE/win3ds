asc_main_header:
db 'Ambient light color: Red=0.3 Green=0.3 Blue=0.3',0x0D,0x0A
db 'Named Object: "Object01"',0x0D,0x0A,1
asc_info_header:
db 'Tri-mesh, Vertices:  ',1,'  Faces:  ',1,'  ',0x0D,0x0A
asc_vertex_list_header:
db 'Vertex list: ',0x0D,0x0A,1
asc_one_vertex_formula:
db 'Vertex  ',1,' :  X:  ', 1 ,' Y:  ',1, ' Z:  ',1,0x0D,0x0A,1
asc_face_list_header:
db 'Face list: ',0x0D,0x0A,1
asc_one_face_formula:
db 'Face ' ,1, ' :    A: ',1,'  B:  ',1,' C: ',1,'  AB:1 BC:1 CA:1  ',0x0D,0x0A,1
asc_material:
db 'Material:"r0g0b255a255"',0x0D,0x0A,1