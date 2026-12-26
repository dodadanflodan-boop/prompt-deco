# Prompt Deco (Geode mod, Geometry Dash 2.2091, Windows)

You get the source code. It has to be built into a `.geode` file once.
The easiest way uses GitHub's free build servers, so you install no programming tools.

## Build it on GitHub
1. Make a free account at https://github.com and create a new repository.
2. Unzip this folder. On the repository page choose **uploading an existing file**, then drag in
   *everything inside* the `PromptDeco` folder (including `.github` and `src`). Commit.
3. Open the **Actions** tab. A run called *Build Prompt Deco* starts.
   If there is no run, check that `.github/workflows/build.yml` exists in the repository
   (you can create it with **Add file > Create new file** and paste the contents).
4. When it shows a green check, open the run and download **PromptDeco** under *Artifacts*.
5. Unzip it. Inside is `homemade.prompt-deco.geode`.

If the run fails (red cross), open it, copy the error lines and send them to me.

## Install it
1. Install Geode from https://geode-sdk.org if you have not already.
2. In Steam: right-click Geometry Dash > Manage > Browse local files.
3. Put the `.geode` file in the `geode\mods` folder and start the game.

## First test (do this on a copy of a level)
- The **Deco** button is near the top of the editor. You can move it in the mod settings.
- Build a few blocks and spikes, press **Deco**, then **Decorate**.
- Playtest: the level should play exactly as before.
- Save, leave, reopen: the decoration and colors should still be there.
- Press **Remove**: the decoration should go and your old colors return.

## Build on your own PC instead
Needs Visual Studio 2022 17.14 or newer with C++, CMake and the Geode CLI
(see https://docs.geode-sdk.org). Then, in this folder:
`geode sdk install`, `geode sdk install-binaries`, `geode build`.
