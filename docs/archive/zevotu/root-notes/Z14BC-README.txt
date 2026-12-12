Z14BC — indexed road queries, audio servicing and simulation profiling
Apply over Z14 initial (including the earlier this->ground correction).
Road blocks are built after immutable road profiles are solved. Geometry and elevations are unchanged. Map route recalculation threshold is now 80 atlas units (8 m). Audio stream decoding is serviced by a single worker, synchronized with main-thread stream changes; continuous world sounds are looping streams. This is experimental on Windows/raylib; test audio and shutdown. SIM records report fleet, traffic and pedestrian times. Full Windows build and gameplay not tested here. No space changes in this package.
Build: ZEVOTU_OPT=-O1 bash make-windows-release.sh
