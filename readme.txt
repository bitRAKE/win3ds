;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Ave Cruce Salus Mea
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; program: Win3ds05 - 3ds files viewer + demonstration
;;          of several graphics effects + tiny based on
;;          rotated Bezier curve editor.
;; author:  Maciej Guba aka macgub
;; web   :  www.macgub.hekko.pl
;; email :  macgub3@wp.pl
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Key description : SPACE -  switching
;;          beetwen displaying models: flat, smooth
;;          shading, spherical environment, texture,
;;          bump, smooth + texture, two texture and bump
;;          + texture mapping pararell, edges only
;;          (smooth shaded, textured lines), flat
;;          with float single precision Z coordinate;
;;          TAB - generate three unlinear lights (Phongs
;;          illumination); F3/F4 keys - zoom in/out;
;;          F1 - motion blur on/off; F2 - switching between
;;          objects (from file and predefined: heart and 
;;          tetrahedron), also turning on edit option -
;;          setting object parameters: green line with blue
;;          begin and end - rotary axis, green lines with
;;          red bars - derives, to change derives and axis
;;          move cursor on red, or blue bar, press left button
;;          on it and move mouse, currently edited object
;;          will be  show on the fly. F5 - choose bumps
;;          also texture mapping planar or spherical;
;           F6 - switching between random bumps and texture
;;          dependent; F7 - select  texture: red white
;;          stripes and 2d version of one predefined
;;          3d object; ESC - exit.
;;          After run program shows dialog to open file.
;;          Choose 3ds file and ...admire. ;)
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;    
;; Program needs SSE2, SSE3, SSE4.1 or AVX extension.
;; Coding style is rather not perfect. Other words it's
;; my own mess :D.
