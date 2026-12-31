# Umbra

A warm, weird, drive-heavy synth with 50 sounds. Free, for Mac.

![Umbra](docs/umbra.jpg)

## Get it

**You need** a Mac on macOS 10.15 or newer (macOS 11 or newer on Apple chips), and a music app that loads VST3 or Audio Unit plugins, like Ableton Live or Logic.

### [⬇ Download Umbra for Mac](https://github.com/b54mnw5zpr-tech/tc-plugins/raw/main/dist/Umbra-Mac.zip)

1. Open the zip and double-click **Install Umbra**.
2. Your Mac blocks it the first time, because it isn't registered with Apple. Close that message, open **System Settings > Privacy & Security**, scroll down and click **Open Anyway**. This allows that one file only.
3. When it says **Done**, quit your music app all the way (Cmd + Q), open it again, and search for **Umbra**.

### Or install with one line

1. Open **Terminal** (press Cmd + Space, type Terminal, press Return).
2. Copy this line, paste it in, and press Return:

   ```bash
   curl -fsSL --retry 8 https://raw.githubusercontent.com/b54mnw5zpr-tech/tc-plugins/main/get-umbra.sh | bash
   ```

3. When it says **Done**, quit your music app all the way (Cmd + Q) and open it again.
4. Search your plugins for **Umbra** and put it on a MIDI track.

**Not showing up in Ableton?** Go to Settings > Plug-Ins, turn on **Use Audio Units v2** and **Use VST3 Plug-In System Folders**, then click **Rescan**.

**To update**, download it or run the line again. Sounds you saved yourself are kept.

**To remove it**, delete `Umbra.vst3` and `Umbra.component` from the `VST3` and `Components` folders in `~/Library/Audio/Plug-Ins`.

The one line runs [this short script](get-umbra.sh). It only adds Umbra to your own plug-in folders, and nothing keeps running afterwards.

## Inside this project

- `umbra/`: source for Umbra. GitHub builds the Mac version whenever it changes
- `tcv1/`: source for TCV1: one studio with three synths in it, Navi, Luigi and Daxter
- `swing-theory/`: source for the Swing Theory Max for Live device
- `porchlight/`: source for Porchlight, a Max for Live device that turns one key into a whole chord for any synth
- `dist/`: the finished plugins
- `install.sh`: the setup for TC's own Mac, which keeps everything in `dist/` up to date
