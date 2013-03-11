;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Ave Cruce Salus Mea
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; program: Win3ds02 - 3ds files viewer + demonstration
;;          of several graphics effect.
;; author:  Maciej Guba aka macgub
;; web   :  www.macgub.hekko.pl
;; email :  macgub3@wp.pl
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Key description : SPACE -  switching
;;          beetwen displaying models: flat, smooth
;;          shading, spherical environment, texture,
;;          bump, smooth + texture, two texture and bump
;;          + texture mapping pararell, edges only, flat
;;          with float single precision Z coordinate;
;;          TAB - generate three unlinear lights (Phong
;;          illumination); +/- keys - zoom in/out;
;;          ESC - exit.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Progaram needs SSE2, SSE3, SSE4.1 or AVX extension.
;; Coding style is rather not perfect. Other words it's
;; my own mess :D.