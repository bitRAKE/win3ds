;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Ave Cruce Salus Mea
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; program: Win3ds22 - *.3ds / *.asc files viewer + demonstration of
;;          several graphics effects + tiny based on Bezier curves
;;          3d objects editor.
;; author:  Maciej Guba aka macgub
;; web   :  www.macgub.vxm.pl - if this site not works, search the web
;;          for keyword 'macgub'.
;; email :  macgub3@wp.pl
;; This application don't uses any particular 3d graphic library.
;; Written from scratch in pure assembler. Thanks to all, who was
;; helping me to do it. Especially:
;; Jan Pawel II, Tomasz Grysztar, Madis Kalme, Mikolaj Feliks, Lostcauz,
;; Brian Paul, Reverend, Pablo Reda, MHajduk, Ica, James Foley,
;; Andries van Dam, Steven Feiner, John Hughes, Richard Phillips,
;; tthsqe, J. Burkardt, Morgan McGuire and others...
;;
;; Program needs SSE3 extension.
;;
;; Coding style is rather ugly. Other words it's my own mess. ;)
;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;; Keys / GUI Buttons description:
;;          SPACE / 'dr. model' button -  switching beetwen displaying
;;             models: flat, smooth shading, spherical environment,
;;             texture, bump, smooth + texture, two texture and bump
;;             + texture mapping pararell, edges only (smooth shaded,
;;             textured lines), flat with float single precision Z
;;             coordinate, point light with shadow light position
;;             dependent, real Phongs shading with float normal vector
;;             interpolation... ;
;;
;;          TAB / 'ran. light' - generate three unlinear directional
;;             lights (Phongs illumination);
;;
;;          F1 / 'mot. blur' - motion blur on/off;
;;
;;          F2 / 'cur object' - cyclic switching between objects (from
;;             file and predefined: heart (Sanctissimi Cordis Christi)
;;             and tetrahedron), also turning on edit rotary Bezier
;;             object option - ( Setting object parameters:
;;             green line with  blue begin and end - rotary arbitrary
;;             vector, green lines with red bars - derives, to change
;;             derives  and arbitrary vector move cursor on red, or blue
;;             bar, press left button on it and move mouse. Currently
;;             edited object will be  show on the fly. Rotate independent
;;             current segment of Bezier solid, marked with green frame,
;;             by pressing and moving left mouse button on main view
;;             window. Rotating independent segment around its center
;;             point.); Also Bezier pipes editing option - (editing
;;             pipes like in previous rotary object, but rotatry vector,
;;             in this editing option its lenght determines Bezier pipes
;;             radius, also independent pipe segment rotating around its
;;             center point are implemented); Also rotated solids and
;;             pipes pararell drawing possibility, editing options like
;;             in previous causes. As I wrote, switching beetwen editing
;;             options by pressing F2 / cur object GUI button;
;;          F3/F4(+/-) keys / 'zoom in/out' buttons - no comment;
;;
;;          F5 / 'tex. mapp.' button - choose   bumps also texture mapping
;;             planar or spherical (planar according to axis X, Y, Z);
;;
;;          F6 / 'bumps' - switching between random bumps and texture
;;             dependent;
;;
;;          F7 / 'texture' - select  texture: red white stripes, xored face
;;              also blank (witch can by used in smoothing objects edges)
;;              or texture from external file (X key);
;;
;;          F8 / 'save obj.' - save 3d currently shown object to file
;;             "object.asc" and "object.3ds";
;;
;;          F9 / 'cur.segm.' - in Bezier rotated solid  option, also pipes
;;             and rotated solids & pipes pararell - cyclic switching
;;             between current segment, current segment marked by green
;;             frame in two last editing options not works correct now;
;;
;;          F11 / 'run/stop' button - main rotary on/off;
;;
;;          F12 / 'rotary' - main rotary cyclic switching - around axis
;;             X, Y, Z;
;;
;;          D  / 'do displ.' - do displacement mapping texture dependent;
;;
;;          T  / 'do triang.' - triangulize objects faces from teslation
;;             area; it's mean divide each face inside area to four
;;             smaller faces;
;;
;;          X - load texture (raw format 512X512 pixels 24bit 0xRRGGBB)
;;
;;          U  / 'rand. shd.' button - random point (spot) light position
;;             and obliquity of plane on wihch shadow falls;
;;
;;          V / 'edit mesh.' button - edit option, posibility to edit
;;            according to vertex, single face or edge. Use left mouse
;;            button and yellow handlers;
;;
;;          W / 'set t. area' button - determine teslation area, only
;;            triangles that are in this area will be teslated
;;            (triangulized);
;;
;;          C / 'set t. col' - set color that will by bypassed when
;;            teslation occured, options - black, white;
;;
;;          F / 'dsp. factor' - set diplacement factor, determine bumps
;;            that make displacement higher or lower;
;;
;;          B / 'bezier sr.' button - select predefined object, assembled
;;            using bezier patches;
;;
;;          A / 'set ap tol' button - set approximation tolerance of adding
;;            near bezier vertices, some of them are redundant (on tangent
;;            of bezier patches), this value is used also in removing
;;            redundend vertices option;
;;
;;          E / 'b. derives' button - draw bezier derives, selected by B
;;            key;
;;
;;            't&d wh|pos' button - triangulation & displacement options
;;             if set on 'posi' - only positive z cooficient vertices are
;;             affected, if set on 'whol' all vertices are in triangulation
;;             and displacement process affected;
;;
;;          S / 'speed' button - toggle speed;
;;
;;            'rm unu ver' button - remove unused vertices, other words remove
;;             this vertices that are unused in triangles list;
;;
;;          P / 'Long pipe ' button - make long multi segment pipe, editing
;;             pipe - hold left mouse button on yellow bar - moving node,
;;             hold right mouse button and move them - rotate pipe project,
;;             pressing once again 'Long pipe ' menu button - render pipe;
;;
;;            'Lp segs cn' menu button - determin long pipe segments count;
;;
;;            'Lp Bez/Bsp'button - determine curve type long pipe based,
;;             options Bezier / Bspline;
;;
;;            'Lp quality' - determine long pipe quality (traiangles count
;;             per segment;
;;
;;          N - load new mesh (old will be abandoned);
;;
;;          M - load new mesh and join it to the old;
;;
;;            'NextM edit' menu button - edit next (earliest loaded joined)
;;             mesh and: blue bar determines X,Y position, violet bar
;;             determines Z position, yellow bar determies scale of new
;;             loaded freshly new part of mesh, move bars with mouse and
;;             its left button, in violet and yellow bars cause only vertiical
;;             move is allowed;
;;
;;            'Rm red ver' button - removing redundand vertices, according
;;             to aproximation tolerancy value;
;;
;;            'Draw norm.' button - drawing faces and vertices normal vectors;
;;
;;
;;          ESC - exit;
;;
;;          Right mouse button and move - setting position of texture,
;;                (works in all drawing models, but is visable only in
;;                texture displaying models).
;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;
;;          After run program shows dialog to open file.
;;          Choose file in 3ds or asc format and ...admire. ;)
;;
;;
;;
;;                                    "No work is ever complete,
;;                                     and this one is no exception."
;;                                                      Pierre Bezier
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

