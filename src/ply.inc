; ply file format header
db 'ply',  0x0a
db 'format binary_little_endian 1.0' ,  0x0a
db 'element vertex #',  0x0a
db 'property float x',  0x0a
db 'property float y',  0x0a
db 'property float z',  0x0a
db 'element face #',    0x0a
db 'property list uchar int vertex_indices',  0x0a
db 'end_header',  0x0a, '#'

