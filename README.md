# RTZRM — Return to Zork ReelMagic

Experimental independent **ScummVM engine**. This branch contains only the engine source and GPL license; no prebuilt executable, original game files, build scripts, or changes to MADE.

## Integration

Use the compatible ScummVM base commit [d16c0c72818d46526406921c25f47432939eb4d7](https://github.com/scummvm/scummvm/commit/d16c0c72818d46526406921c25f47432939eb4d7). Copy `engines/rtzrm` into that tree. Enable `rtzrm` in your build system and regenerate project/build metadata. For configure-based builds:

```sh
./configure --disable-all-engines --enable-engine=rtzrm
make -j2
```

Install libmpeg2, libmad, a compatible SDL backend and the usual ScummVM dependencies. The engine is registered separately as `rtzrm:rtzrm`; the original MADE source does not need to be replaced. The included MPEG player, program-stream decoder, codec and ReelMagic normalization implementation use independent symbols. The two supported data signatures are the original English installed and packed ReelMagic CD versions.

The 240-line video presentation remains the default. No global SDL renderer change is bundled. If Windows SDL2 displays audio but no video, test launching from a command prompt with `set SDL_RENDER_DRIVER=software` before starting ScummVM. This is a workaround, not a guarantee of other graphics modes.

## Status

The source has been exported by the compatibility pipeline. Compilation and gameplay are not yet certified. Do not replace a working installation until tested. [Export/build run](https://github.com/HGWells2001/scummvm-return-to-zork-reelmagic/actions/runs/50374002889).

## Attribution

Based on the GPL-licensed ScummVM MADE engine by the ScummVM contributors, and Brian Sutherland (synacktic)'s changes [#7848](https://github.com/scummvm/scummvm/pull/7848) and [#7849](https://github.com/scummvm/scummvm/pull/7849), with subsequent compatibility work and independent extraction in this repository. Original copyright notices are retained in the source files. Return to Zork and the game data belong to their respective owners; supply your own original game files. GPL-3.0-or-later; see LICENSE.
