# Mythical Realms for Unreal Engine 5.9

[Download the full third-person UE 5.9 project](https://media.githubusercontent.com/media/furiouzzwill/mythicalrelams/ue59-download/MythicalRealms-UE59-ThirdPerson.zip)

Use this archive or clone the repository with Git LFS and run `git lfs pull`. GitHub’s standard source ZIP can contain small placeholder files for the world and character meshes.

Explore a 2,048 × 2,048 m world in third person as your custom human, elf or dwarf. The project includes procedural terrain and buildings, dynamic daylight, an atlas, a locally saved exploration quest and 72 walk-in homes across 12 villages.

![Third-person framing at Highcourt](Docs/ThirdPersonPreview.png)

*Offline render of the map and hero geometry at the default camera angle. Lighting and UI will differ in Unreal.*

**Build status** — Standalone tests check the avatar geometry and movement poses. This revision still needs compilation and Play in Editor testing on a machine with Unreal Engine 5.9.

## First launch on Windows

1. Extract the whole project to a writable local folder. Keep `Content/WorldData`, `Config` and `Source` next to the project file.
2. Install Unreal Engine 5.9 and Visual Studio 2022 with **Game development with C++**, MSVC v143 and the Windows SDK. The Procedural Mesh Component plugin ships with Unreal and is enabled by this project.
3. Right-click `MythicalRealms.uproject` and choose **Generate Visual Studio project files**. Open the solution and build **MythicalRealms** using **Development Editor** and **Win64**. Alternatively, opening the project directly can prompt Unreal to compile the missing modules.
4. Open `MythicalRealms.uproject` in the editor. Wait for shader compilation on first launch. The project creates the editable material `Content/M_Realm.uasset` at editor startup.
5. The editor starts on Unreal's empty **Entry** map. Press **Play** with one player in standalone network mode. The game reads `world.bin` and cooks collision synchronously. A pause during world construction is expected. Click inside the viewport for mouse capture.

If the world appears gray, check the Output Log for material errors. A manual replacement is a two-sided, Default Lit material named **M_Realm** at the Content root, with **Vertex Color** RGB feeding **Base Color**. Save the material and restart Play.

## Third-person controls

After character creation, move the mouse to orbit freely. Use **WASD** to move relative to the camera. Your hero turns toward the direction of travel. Use the **mouse wheel** to zoom between 1.95 and 6.5 metres. Hold **Shift** to sprint and press **Space** to jump.

The camera starts behind your right shoulder. A spring arm brings the camera closer near solid walls and furniture. The body hides temporarily if the camera gets too close in a tight corner. Travel and returning home reset the viewing angle while keeping your selected zoom.

To try the camera indoors, press **V**, choose a home and press **Enter**. Walk through the door and orbit near the fireplace. Press **C** to change your appearance, then **Enter** to apply it or **0** to discard the draft.

## Create your character

Use **Up / Down** to select a row and **Left / Right** to change it. Select an ancestry and preset first. You can then change your build, face shape, skin, eyes, hair, facial hair, face paint and outfit dye independently. **A / D** rotate the 3D model and **Z** switches between face and full body. **R** randomizes and **X** resets the preset. Your saved headshot appears in the gameplay HUD. The same model, build, hairstyle, accessories and colors appear on your character in the world.

| Ancestry | Homeland | Starting city | Camera pivot above feet |
|---|---|---|---|
| Human | Valoria | Highcourt | 1.22 m |
| Elf | Lethwyn | Elderbough | 1.28 m |
| Dwarf | Khar Dun | Frosthold | 1.01 m |

Press **N** to edit your name and type to replace the suggested name, or press **Tab** for another suggestion. Names take 2 to 20 characters. Use A–Z with single spaces, apostrophes or hyphens between letters. **Backspace** removes a character and **Delete** clears the name. Press **Enter** to accept your name and **Enter** again to save and begin.

During play, **C** opens the editor. Press **Enter** to apply changes, or **0** to discard them. Editing your character keeps you in place. Changing ancestry adjusts the camera immediately and sets your starting city for future sessions. Your owned home takes priority as your starting point. Your deed, gold, previous seal rewards and quest progress carry over. Older saves prompt you to create an identity once before play.

**Veyrath is enemy territory.** You can visit Blackspire, buy a home there and attune the enemy realm’s shrine. The Fallen are excluded from character creation. The setting has no combat encounters in this prototype.

## Visit and buy a home

Press **V** to open the directory. Choose a village with **Up / Down**, choose one of its six homes with **Left / Right**, then press **Enter** to travel to the street facing the front door. You can walk through the open doorway and tour the furnished rooms before deciding. The atlas marks each village by its directory number. Your home village appears in green.

| Realm | Villages |
|---|---|
| Valoria | Ambermill, Bellhaven, Crownswatch |
| Lethwyn | Petalbrook, Sunleaf, Starfall |
| Khar Dun | Ironhollow, Wheelstead, Rimeguard |
| Veyrath | Coalridge, Emberveil, Duskspire |

You start with **1,000 gold**. Cottages cost 600, lodges 900 and manors 1,400. Each village offers two homes at each price. Attuning a capital for the first time pays 200 gold, so two seals cover the difference for a manor. Old saves receive credit for existing seals. Meridian and repeat attunements grant no extra gold.

1. Stand within 4 m of the entrance or within 5.5 m of the interior centre. Press **E** to review the price and remaining gold. Press **Y** to confirm or **N** to cancel.
2. You may own one home at a time. Buying another applies the full value of your current deed and transfers ownership. To sell outright, visit your own home, press **X** and confirm with **Y** for a full refund.
3. Press **H** to return home. Rest there with **E** for 25% faster sprinting for two minutes. Resting again refreshes the timer. Changing homes or ending a session clears the bonus.
4. Deeds, gold and permanent seal rewards save locally. When you own a home, you start inside it on the next session. **R** and deep-water recovery bring you there too. Without a deed, recovery uses the nearest shrine.

## The four seals

Press **1** to reach the Highcourt approach and walk north until you are within six metres of the shrine. Press **E**. Follow the gold compass marker or use the atlas to reach the three remaining capitals in any order. Once all four seals are lit, travel to Meridian and attune the central shrine. Each attunement updates the local save slot `MythicalRealms_Journey_v1`. A quest restart keeps your deed, gold and one-time reward history.

| Key | Action |
|---|---|
| WASD | Move relative to the camera |
| Mouse and scroll wheel | Orbit and zoom |
| C | Edit your character |
| Shift and Space | Hold to sprint and tap to jump |
| E | Attune a shrine, review a deed or rest at home |
| V | Open or close the village directory |
| Up / Down and Left / Right | Select a village and house in the directory |
| Enter | Travel to the selected house approach |
| Y / N | Confirm or cancel a deed transfer |
| X | Offer your home for sale while visiting it |
| H | Return to your home |
| M | Open the world atlas or close either map |
| Q | Show the nearest capital plan and cycle the four town plans |
| 1 | Highcourt, Valoria |
| 2 | Elderbough, Lethwyn |
| 3 | Frosthold, Khar Dun |
| 4 | Blackspire, Veyrath (enemy territory) |
| 5 | Meridian, The Confluence |
| R | Respawn at home or the nearest shrine approach |
| Backspace | After completing the quest, restart it while a map is open |

Number keys work immediately for layout reviews. The compass marker points straight toward the next shrine. Follow the marked roads to avoid steep slopes.

## Inspect the layout inside the editor

For a reusable authoring space, create a new **Empty Level** and save it under your own Content folder. Place one **Realm World** actor at position and rotation zero, scale one. In Details under **Mythical Realms**, click **Build Preview**. Use **Clear Preview** to release the generated components. Move the editor camera near `X = -62400, Y = 0, Z = 2900` cm and face positive X for the Highcourt approach. The central shrine at the world origin is 37 m above sea level.

Preview components are transient. Rebuild the preview after reopening an editor level. Play generates the island automatically and uses the actor if present. Avoid adding duplicate sky and sun components. The default map remains the engine Entry level unless you change Maps & Modes.

## World data and packaging

| File | Purpose |
|---|---|
| `Content/WorldData/world.bin` | Tiled terrain and spatially batched settlement, vegetation and water meshes |
| `Content/WorldData/places.json` | Shrines, roads, town footprints, villages and permanent property IDs |
| `Content/WorldData/terrain.png` | North-up survey image for the in-game atlas |
| `Content/WorldData/Avatar` | Shared modular 3D meshes, palettes, presets and feature rules |
| `Source/MythicalRealms/RealmStudio.cpp` | Assembles the portrait and copies the chosen appearance onto the player |
| `Source/MythicalRealms/RealmRig.cpp` and `RealmGait.h` | Animate the limbs, coat and cloak using movement speed and jumping state |
| `Content/WorldData/Heroes` | Nine portraits and the character creation backdrop |
| `Source/MythicalRealms/RealmIdentity.h` | Playable ancestry and portrait ranges, name validation |
| `Source/MythicalRealms/RealmWorld.cpp` | Geometry reader, collision, sky and daylight |
| `Source/MythicalRealms/RealmGameMode.cpp` | Spawn, movement, travel, housing, rest and local persistence |
| `Source/MythicalRealms/RealmHUD.cpp` | Character creator, compass, atlas, town plans, village directory and deed review |

The `homes` array links each property to a village by index. Preserve the stable `id` when editing a home so old saves keep the correct deed. Centre, visit and doorway coordinates are absolute map locations at ground height. House yaw is stored in radians.

World data stores metres with east, south and elevation as its axes. The loader converts this to Unreal centimetres using `(-south, east, elevation) × 100`. The binary starts with a little-endian uint32 section count. Each section has uint32 flags, vertex count and index count, followed by float32 XYZ and four sRGB RGBA8 bytes per vertex, then uint32 triangle indices. Flag bit zero enables collision. Flag bit one marks water. The loader reverses the source winding and computes area-weighted normals.

Open the editor once before packaging and verify the generated material is saved. Packaging settings stage the raw WorldData folder through Unreal's file system and cook the project Content folder. The binary is read directly at play time. No third-party art packs, Python plugins or network services are required.

## Avatar tests

Run `python Tests/validate_avatar_rig.py` to validate all geometry combinations and joint boundaries. Compile and run `Tests/gait_test.cpp` with a C++17 compiler to check the stride and jump poses. These tests run outside Unreal.

In `Avatar/parts.json`, the optional `rig` field maps each joint name to a local vertex range. The first index is inclusive and the last is exclusive. Unassigned vertices follow the torso. Keep each triangle within one joint when editing the outfit.

## Scope

This is a single-player exploration prototype with stylized vertex-colored scenery, exterior city layouts and furnished village homes. It uses runtime procedural meshes in one loaded world. It does not include a prebuilt level asset, World Partition streaming, interiors for every city building, combat, NPC economies or multiplayer servers. A production MMO will require those systems and profiling on its intended hardware.
