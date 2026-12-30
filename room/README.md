The studio all three synths sit in: endless walnut desk, console-style outboard (gear.py, our own design), black fabric panels, glass blocks, plants, and incense beside Navi. Mock-up scenes for Blender (bpy 5.3).

    BPY=<python with bpy> bash go.sh navi|cobalt|green 1.25 36 out.png     (navi prints TIPPX, where the incense tip is)
    python smoke.py navi.png <tipx> <tipy> out.mp4                         (10 second loop of the smoke)

The scanned plants are public domain (CC0) from Poly Haven and are not kept here. Put pachira_aquatica_01 (2k glTF) in room/pl/pachira_aquatica_01/2k/.

The green synth is green3.py (lava tube, tape reels, about 40 knobs). FRAMES/BORDER/PART/OF render only the moving part, and loop.py lays it over the still.
suite.py puts all three in one room: first save Navi and Daxter with EXPORT=<file.blend> python studio2.py navi|cobalt ..., then NAVI_B=... DAX_B=... python suite.py 1.25 34 out.png [sculpt].
