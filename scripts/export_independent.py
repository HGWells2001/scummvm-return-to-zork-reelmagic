#!/usr/bin/env python3
"""Export a separate RTZRM engine from the fully staged ReelMagic source."""
import argparse
import pathlib
import re
import shutil
import tempfile

def require(ok, message):
    if not ok:
        raise RuntimeError(message)

def transform(s):
    s = s.replace("engines/made/", "engines/rtzrm/").replace("engines/made", "engines/rtzrm")
    s = s.replace('"made/', '"rtzrm/').replace('"made"', '"rtzrm"').replace('"made-default"', '"rtzrm-default"')
    s = re.sub(r'\bMade\b', 'Rtzrm', s)
    s = s.replace("MadeMetaEngine", "RtzrmMetaEngine")
    s = re.sub(r'\bMADE_', 'RTZRM_', s)
    s = re.sub(r'\bENABLE_MADE\b', 'ENABLE_RTZRM', s)
    s = re.sub(r'(?<=\()MADE(?=[,)])', 'RTZRM', s)
    for old, new in [
        ("video/reelmagic_decoder.h", "rtzrm/reelmagic_decoder.h"),
        ("video/mpegps_decoder.h", "rtzrm/mpegps_decoder.h"),
        ("image/codecs/mpeg.h", "rtzrm/mpeg.h"),
        ("VIDEO_REELMAGIC_DECODER_H", "RTZRM_REELMAGIC_DECODER_H"),
        ("VIDEO_MPEGPS_DECODER_H", "RTZRM_MPEGPS_DECODER_H"),
        ("IMAGE_CODECS_MPEG_H", "RTZRM_MPEG_H"),
        ("ReelMagicMPEG", "RtzrmReelMagicMPEG"),
        ("MPEGPSDecoder", "RtzrmMPEGPSDecoder"),
        ("MPEGDecoder", "RtzrmMPEGDecoder"),
    ]:
        s = s.replace(old, new)
    return s

def export(src, dest):
    src, dest = src.resolve(), dest.resolve()
    require(not dest.exists(), "Destination must not exist")
    require((src / "engines/made/mpegplayer.cpp").is_file(), "Missing staged MADE source")
    player = (src / "engines/made/mpegplayer.cpp").read_text(encoding="utf-8-sig")
    require("MpegPlayer::skip()" in player and "beginFrameClockPause" in player,
            "Run the existing ReelMagic bootstrap/stage first")
    require("setStopAtFirstFrame" in (src / "image/codecs/mpeg.h").read_text(),
            "Missing patched single-frame MPEG codec")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        package = pathlib.Path(tmp) / "package"
        engine = package / "engines/rtzrm"
        engine.mkdir(parents=True)
        for p in (src / "engines/made").iterdir():
            if p.is_file() and (p.suffix in (".cpp", ".h", ".mk", ".engine", ".pl") or p.name == "POTFILES"):
                (engine / p.name).write_text(transform(p.read_text(encoding="utf-8-sig")), encoding="utf-8", newline="\n")
        for rel in ("video/reelmagic_decoder.cpp", "video/reelmagic_decoder.h",
                    "video/mpegps_decoder.cpp", "video/mpegps_decoder.h",
                    "image/codecs/mpeg.cpp", "image/codecs/mpeg.h"):
            p = src / rel
            (engine / p.name).write_text(transform(p.read_text(encoding="utf-8-sig")), encoding="utf-8", newline="\n")
        p = engine / "detection_tables.h"
        s = p.read_text()
        start = s.index("gameDescriptions[] = {") + len("gameDescriptions[] = {")
        end = s.index("{ AD_TABLE_END_MARKER", start)
        entries = re.findall(r'(?ms)^\t\{\n.*?^\t\},', s[start:end])
        entries = [e for e in entries if '"rtzrm"' in e and "GF_REELMAGIC" in e]
        require(len(entries) == 2, "Expected exactly two ReelMagic detection entries")
        p.write_text(s[:start] + "\n\n" + "\n\n".join(entries) + "\n\n\t" + s[end:], encoding="utf-8")
        p = engine / "detection.cpp"
        s = p.read_text()
        s, n = re.subn(r'(?s)(static const PlainGameDescriptor \w+\[\] = \{).*?(\n\};)',
                       r'\1\n\t{"rtzrm", "Return to Zork (ReelMagic)"},\n\t{nullptr, nullptr}\2', s)
        require(n == 1, "Detection descriptor not found")
        s = s.replace('return "MADE";', 'return "Return to Zork ReelMagic";')
        p.write_text(s, encoding="utf-8")
        p = engine / "credits.pl"
        p.write_text(p.read_text().replace('begin_section("MADE")', 'begin_section("RTZRM")'), encoding="utf-8")
        p = engine / "configure.engine"
        p.write_text('add_engine rtzrm "Return to Zork ReelMagic" yes "" "" "mad" "midi mpeg2"\n', encoding="utf-8")
        p = engine / "module.mk"
        s = p.read_text()
        require("ENABLE_RTZRM" in s and "engines/rtzrm" in s, "Invalid module metadata")
        require("magical_mpeg.o" not in s, "Unstaged module")
        require("# Include common rules" in s, "Missing makefile rules footer")
        s = s.replace("# Include common rules", "ifdef USE_MPEG2\nMODULE_OBJS += reelmagic_decoder.o mpegps_decoder.o mpeg.o\nendif\n\n# Include common rules")
        # MPEGPSDecoder is used only when USE_MPEG2 is enabled in the player.
        p.write_text(s, encoding="utf-8")
        for p in engine.glob("*"):
            if p.is_file():
                s = p.read_text(encoding="utf-8")
                require(not re.search(r'#include\s+"(?:made/|video/(?:mpegps_decoder|reelmagic_decoder)\.h|image/codecs/mpeg\.h)', s), f"Shared decoder/MADE include: {p.name}")
        require("RTZRM_DETECTION" in (engine / "detection.cpp").read_text(), "Missing detection plugin")
        require("REGISTER_PLUGIN_STATIC(RTZRM," in (engine / "metaengine.cpp").read_text(), "Missing runtime plugin")
        shutil.copyfile(pathlib.Path(__file__).resolve().parents[1] / "LICENSE", package / "LICENSE")
        (package / "README.md").write_text(
            "# RTZRM independent engine (experimental)\n\n"
            "Copy engines/rtzrm into the pinned ScummVM source tree "
            "(d16c0c72818d46526406921c25f47432939eb4d7), regenerate build metadata, "
            "and enable rtzrm with MPEG2 and MAD. The original MADE engine is not replaced. "
            "The MPEG codec, program-stream decoder and ReelMagic normalizer are private copies "
            "with distinct C++ symbols. On Windows SDL2, if presentation fails, try setting "
            "SDL_RENDER_DRIVER=software before starting ScummVM. The original global backend "
            "workaround and launcher icon alias are not included. No gameplay/build validation yet.\n\n"
            "Derived from ScummVM (GPL-3.0-or-later) and synacktic's PRs #7848/#7849; "
            "compatibility changes and extraction by ChatGPT, testing by Massimo Giannelli. "
            "No proprietary game data included.\n", encoding="utf-8")
        shutil.move(str(package), str(dest))

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("staged_scummvm", type=pathlib.Path)
    parser.add_argument("destination", type=pathlib.Path)
    args = parser.parse_args()
    export(args.staged_scummvm, args.destination)
