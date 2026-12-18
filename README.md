# Return to Zork ReelMagic – ScummVM engine integration

Unofficial experimental MADE extension, GPL-3.0-or-later. This is a source integration package, not a standalone engine or a complete ScummVM distribution.

## Integration

Use ScummVM base d16c0c72818d46526406921c25f47432939eb4d7. Apply upstream commits 79d7ee1af3847c28eeee5d90d6cda0252cf5fcb2 and 5c82a3dc97f4768b319fca2afddf436bfae4aca7 from synacktic/scummvm (PRs #7848 and #7849), in that order. Then run scripts/stage.ps1 with -ScummVM pointing to the prepared source tree. Alternatively scripts/bootstrap.ps1 prepares a new source checkout. Compile using your own ScummVM build system with MADE, MPEG2 and MAD support.

The integration also changes shared video code and Windows presentation code; copying engines/made alone is insufficient. The source transformations and validators are retained because they are required to reconstruct the modified engine. No standalone engine directory has yet been materialized.

## Credits and references

Based on ScummVM and the ReelMagic work by synacktic:
- https://github.com/scummvm/scummvm/pull/7848
- https://github.com/scummvm/scummvm/pull/7849

Local compatibility changes were developed with ChatGPT by OpenAI; Massimo Giannelli provided goals, original test material, builds, logs and gameplay feedback. See docs/ for reverse-engineering notes. No proprietary game data is distributed.

The previous Windows autocompiler is preserved on branch archive/full-builder-before-engine-cleanup. Existing releases are unchanged.
