;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Ave Cruce Salus Mea
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; program: Win3ds07 - *.3ds / *.asc files viewer + demonstration of
;;          several graphics effects + tiny based on rotated Bezier
;;          curves and Bezier pipes editor.
;; author:  Maciej Guba aka macgub
;; web   :  www.macgub.hekko.pl
;; email :  macgub3@wp.pl
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Key description :
;;          SPACE -  switching beetwen displaying  models: flat,
;;             smooth shading, spherical environment, texture, bump,
;;             smooth + texture, two texture and bump + texture
;;             mapping pararell, edges only (smooth shaded, textured
;;             lines), flat with float single precision Z coordinate;
;;          TAB - generate three unlinear directional lights (Phongs
;;             illumination);
;;          F1 - motion blur on/off;
;;          F2 - switching between objects (from file and predefined:
;;             heart and tetrahedron), also turning on edit rotary
;;             bezier  option - (setting object parameters: green line
;;             with  blue begin and end - rotary arbitrary vector,
;;             green lines with red bars - derives, to change derives
;;             and arbitrary vector move cursor on red, or blue bar,
;;             press left button on it and move mouse, currently edited
;;             object will be  show on the fly), also bezier pipes
;;             editing option - (editing pipes like in previous rotary
;;             object, but rotatry vector - in this editing option its
;;             lenght determines bezier pipe radius);
;;          F3/F4(+/-) keys - zoom in/out;
;;          F5 - choose   bumps also texture mapping planar or
;;             spherical (planar according to axis X, Y, Z);
;;          F6 - switching between random bumps and texture dependent;
;;          F7 - select  texture: red white stripes and 2d version of
;;             one predefined 3d object;
;;          F8 - save 3d currently shown object to file "object.asc" and
;              "object.3ds";
;;          ESC - exit.
;;
;;          After run program shows dialog to open file.
;;          Choose file in 3ds or asc format and ...admire. ;)
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Program needs SSE2, SSE3, SSE4.1 or AVX extension.
;; Coding style is rather not perfect. Other words it's
;; my own mess :D.
