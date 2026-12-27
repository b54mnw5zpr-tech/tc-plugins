# Umbra

A warm, weird, drive-heavy synth with 50 sounds. Free, for Mac.

![Umbra](docs/umbra.jpg)

## Get it

**You need** a Mac on macOS 10.15 or newer (macOS 11 or newer on Apple chips), and a music app that loads VST3 or Audio Unit plugins, like Ableton Live or Logic.

1. Open **Terminal** (press Cmd + Space, type Terminal, press Return).
2. Copy this line, paste it in, and press Return:

   ```bash
   curl -fsSL https://raw.githubusercontent.com/b54mnw5zpr-tech/tc-plugins/main/get-umbra.sh | bash
   ```

3. When it says **Done**, quit your music app all the way (Cmd + Q) and open it again.
4. Search your plugins for **Umbra** and put it on a MIDI track.

**Not showing up in Ableton?** Go to Settings > Plug-Ins, turn on **Use Audio Units v2** and **Use VST3 Plug-In System Folders**, then click **Rescan**.

**To update**, run the same line again. Sounds you saved yourself are kept.

**To remove it**, delete `Umbra.vst3` and `Umbra.component` from the `VST3` and `Components` folders in `~/Library/Audio/Plug-Ins`.

The line runs [this short script](get-umbra.sh). It only adds Umbra to your own plug-in folders, and nothing keeps running afterwards.

## Inside this project

- `umbra/`: source for Umbra. GitHub builds the Mac version whenever it changes
- `swing-theory/`: source for the Swing Theory Max for Live device
- `dist/`: the finished plugins
- `install.sh`: the setup for TC's own Mac, which keeps everything in `dist/` up to date
