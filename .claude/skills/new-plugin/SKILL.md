---
name: new-plugin
description: Handles GitHub, building and delivery for TC's audio plugins. Use whenever he wants a new plugin, synth, effect or Max for Live device, wants to change, rename or redesign an existing one, or asks where an update is, even if he never mentions GitHub.
---

# TC's plugins

All plugins live in one GitHub repo, `b54mnw5zpr-tech/tc-plugins`. His Mac checks its `dist/` folder every 2 minutes, so once a file is pushed there he only has to close and reopen Ableton. He makes music and is new to GitHub, so do the GitHub work yourself and keep it out of the conversation.

## First, the sound

Get his idea before building: what it's for, what it should sound like, and which few knobs matter. Build only once he has described it. If he already has, start.

## The GitHub side

1. If the repo isn't in this session, attach it with `add_repo` (push access) and clone it. Don't create a repo per plugin and don't ask him about repos.
2. Put the source in its own folder, and the finished file in `dist/` with its name on its own line in `dist/manifest.txt`. The updater accepts `.amxd`, `.vst3.zip` and `.component.zip`. Then run `bash share/make-sums.sh` and commit `dist/sums.txt` with it: his Mac reads that small list first and only downloads what changed, so without it the update never arrives.
3. Commit and push to `main`, with no pull request.
4. Check that it arrived: the file on GitHub's `main` matches the one you built.

If something needs his approval, say what it is in one line and let him click. If attaching fails, tell him what to reconnect.

## Kinds of plugin

- **Max for Live:** follow `swing-theory/build.py`, which writes the `.amxd` directly. Use only Max's built-in objects.
- **Regular plugin (VST3 and Audio Unit):** it has to be built on a Mac, so use a GitHub Actions macOS job that builds for both Intel and Apple chips, signs ad hoc, runs `auval`, and commits the zips to `dist/`. Ask for his macOS version once if it isn't known.

## Updates that don't break his songs

Saved projects find a plugin by its file name, plugin codes and parameter ids. Keep those the same after the first release and change only the name shown on screen. If he wants the file itself renamed, tell him first that old projects will look for the old name.

Test the sound engine before each push. Tell him plainly what hasn't been tried inside Ableton.

## Talking to him

Short steps, no jargon. If he needs to look at or download something, post it again at the bottom of the chat.
