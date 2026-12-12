Z13AB — performance, continuous subsea road and map labels
Extract into the project root, overwriting matching files. Back up first.
Run bash make-windows-release.sh in MSYS2 UCRT64. Default -O1; if compiler memory fails, use ZEVOTU_OPT=-O0 bash make-windows-release.sh.
Road tunnel: use TAB then U for map layer only. Green alignment is the existing subsea road, connected to old_coastal and new_main. Drive or walk normally from either approach. Q > Tunnel map is informational only. Legacy separate metro/ancient walk mode is disabled; rail and ancient alignments remain mapped, not physically integrated in this patch.
Space Station and Satellite labels appear on orbital chart when deployed, not at fictional fixed surface coordinates. Four development sites and two road approaches added to surface atlas.
Economy graphics starts by default; F10 cycles profiles.
Validation: standalone existing road_tunnel and subsea_road tests compiled and passed on Linux; shell syntax checked. Full Windows compilation, frame-rate measurement and actual end-to-end traversal remain unverified. Test both directions and report F6 FPS.
