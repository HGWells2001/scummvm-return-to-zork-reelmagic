# RTZRM independent engine experiment

This branch preserves the tested compatibility patch pipeline and adds an exporter for a separate engine, `engines/rtzrm`. It keeps the original MADE engine untouched and isolates the modified MPEG codec and program-stream decoder by renaming their C++ classes. Only the two ReelMagic detection entries are exported. The full 240-line presentation remains the default.

Run the existing bootstrap in Windows PowerShell, then run:
```powershell
.\scripts\bootstrap.ps1 -Destination C:\rtz-source
python scripts/export_independent.py C:\rtz-source C:\RTZRM-engine
```

The GitHub Actions export workflow also produces a source ZIP artifact. Copy its engines/rtzrm directory into the pinned ScummVM source and regenerate build metadata. This is an experimental extraction, not a verified binary. Compilation and gameplay tests remain required. The Windows global SDL workaround is not included; use SDL_RENDER_DRIVER=software if needed.

Original ScummVM and synacktic PRs #7848 and #7849 are the basis. Compatibility and extraction work by ChatGPT; goals and testing by Massimo Giannelli. GPL-3.0-or-later. See docs for references. The main branch and releases are unchanged.
