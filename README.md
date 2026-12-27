# tc-plugins

- `dist/`: the finished plugins that Macs download, listed in `manifest.txt`
- `swing-theory/`: source for the Max for Live device. `python3 build.py` rebuilds it, `python3 test_engine.py` checks the engine
- `install.sh`: one-time Mac setup that keeps everything in `dist/` up to date
- `lil-tc/`: source for the Lil TC synth. GitHub builds the Mac version whenever it changes
