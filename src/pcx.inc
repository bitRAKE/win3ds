; pcx.inc
; Copyright (c) 2002 Thomas Mathys
; killer@vantage.ch
;
; This program is free software; you can redistribute it and/or modify
; it under the terms of the GNU General Public License as published by
; the Free Software Foundation; either version 2 of the License, or
; (at your option) any later version.
;
; This program is distributed in the hope that it will be useful,
; but WITHOUT ANY WARRANTY; without even the implied warranty of
; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
; GNU General Public License for more details.
;
; You should have received a copy of the GNU General Public License
; along with this program; if not, write to the Free Software
; Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

;%ifndef _PCX_INC
;%define _PCX_INC


;**********************************************************
; pcx header
;**********************************************************

PCXHEADER_SIZE  equ     128

PCXHEADER.id        equ       0       ; id, should be 10
PCXHEADER.version   equ       1       ; pcx version
PCXHEADER.encoding  equ       2       ; 1 = rle
PCXHEADER.bpp       equ       3       ; bits per pixel
PCXHEADER.xmin      equ       4       ; image dimensions
PCXHEADER.ymin      equ       6
PCXHEADER.xmax      equ       8
PCXHEADER.ymax      equ       10
PCXHEADER.hdpi      equ       13       ; horizontal resolution in dpi
PCXHEADER.vdpi      equ       15       ; verttical resolution in dpi
PCXHEADER.colormap  equ       17  ; 48      ; 16 color palette
PCXHEADER.reserved1 equ       17+48
PCXHEADER.nplanes      equ    17+49       ; # of color planes
PCXHEADER.bytesperline equ    17+50       ; # of bytes per scanline. always even
PCXHEADER.palinfo      equ    17+52       ; 1 = color/bw, 2 = grayscale
PCXHEADER.hscreensize  equ    17+54       ; horizontal screen size
PCXHEADER.vscreensize  equ    17+56       ; vertical screen size
PCXHEADER.reserved2    equ    17+58

;section .text



;**********************************************************
; lousy pcx decoder. reads only 8 bit rle packed color images (pcx version 5)
; oh, and yes, currently it can't read images with an odd width.
;
; the routine does not only decode the image data, it converts
; it also to a menuetos putimage compatible format (24 bit, rrggbb)
;
; input         :       esi     address of the pcx file in memory
;                       edi     pointer to the memory where the depacked
;                               image data should go. (width*height*3 bytes)
;                       ebx     file size in bytes
;
; output        :       decoded image in [edi]
;
; destroys      :       nothing
;
;**********************************************************

loadPCX:
        pushad
        pushfd

        ; calculate number of pixels to decode.
        ; this is actually wrong, because if the image has an odd
        ; width, there will be an unused pixel at the end of each
        ; scanline.
        movzx eax,word [esi+PCXHEADER.xmax]     ; eax = image width
        sub ax,[esi+PCXHEADER.xmin]
        inc eax
        movzx ecx,word [esi+PCXHEADER.ymax]     ; ecx = image height
        sub cx,[esi+PCXHEADER.ymin]
        inc ecx
        cmp eax,TEX_X+1
        jnle .end
        cmp ecx,TEX_Y+1
        jnle .end

        mul ecx
        mov ebp,eax                             ; ebp = # of pixels to decode

        ; move ebx to beginning of palette and
        ; esi to beginning of packed image data
        sub ebx,768
        add ebx,esi
        add esi,PCXHEADER_SIZE
        
        ; decode image data
        xor ecx,ecx                             ; clear bits 8..31 !
        xor eax,eax                             ;       "
.decode:
        lodsb                                   ; read byte from input stream
        cmp al,192                              ; encoded/unencoded byte ?
        jae short .encoded
        lea edx,[eax*2+eax]                     ; read color values from
        mov al,[ebx+edx+2]                      ; palette and store them
        stosb                                   ; in the destination image
        mov al,[ebx+edx+1]
        stosb
        mov al,[ebx+edx+0]
        stosb
        dec ebp                                 ; one less to go...
        jmp short .continue     
.encoded:
        and al,00111111b                        ; calc # of times to repeat
        mov cl,al
        lodsb                                   ; read data byte
        lea edx,[eax*2+eax]                     ; read color values from palette
        mov al,[ebx+edx+2]
        mov ah,[ebx+edx+1]
        mov dl,[ebx+edx+0]
.bla:                                           ; write color values
        stosb
        mov [edi],ah
        inc edi
        mov [edi],dl
        inc edi
        dec ebp                                 ; one less to go...
        loop .bla
        xor ah,ah                               ; reset ah to 0 !
.continue:
        or ebp,ebp                              ; all pixels decoded ?
        jnz short .decode
.end:
        popfd
        popad
        ret


;%endif