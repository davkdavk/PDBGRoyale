# The guns people on foot carry

The pistol (a Makarov), rifle (an AK-47), SMG (a Suomi KP) and shotgun, from the **Free CC0 Guns & Explosives Pack**
by 3dmodelscc0: https://3dmodelscc0.itch.io/free-cc0-guns-explosives-pack. Licence: **CC0** (public domain); credited
here as a courtesy. The rocket launcher is still the game's own (the pack has none).

In the game: `src/model_guns.h`, made by `tools/blender/fcf_guns.py` (needs `pip install bpy`) from the pack's FBX files:
the base colour textures baked into the vertices, the Suomi slimmed to 40%, the Makarov's spare magazine left out, the
shotgun at 85% size, each turned into the game's gun frame with its grip on the right hand (foot.h gunGrip) and its
fore-end point noted for the left (gunFore: under the AK's handguard, on the Suomi's stock, on the back of the pump).
