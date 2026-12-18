# Nykes Invasion test slice for the OADboss project

A playable test level built from your design doc, made only from Unreal's built-in shapes,
so it runs without any art, Blueprints or Input setup. It's a test of the systems,
not of the Elden Ring look: characters are coloured cylinders, effects are drawn as lines.

## What's in it

- Third-person camera, move, sprint, dodge (with invincibility), lock-on
- All 12 weapons from your doc with their right-click specials
  (block, flip grip, heavy swing, sweep, triple shot, piercing shot, crossbow charge, fishing hook, knife throw)
- All 11 races and 14 classes (stats + favourite-weapon bonus), switchable with F1 / F2
- All 8 skill paths on Q and E, and the combos your doc describes on R (unlocks at level 5),
  including the new Air + Faith "Holy Cross Tornado"
- Statuses: Burn, Wet, Winded, Slowed, Rooted, Shocked, Blinded; Wet + Lightning does double damage
- The 49 mobs from your doc's MOBS list, in waves, each with a simple fighting style
- Aero, the Rat King, with his 4 phases (wave 3, or press F7)
- Your 9 x 6 backpack with your doc's item sizes, belt row with keys 1-9,
  13 equipment slots including 4 rings, character shown on the left with equipped gear
- Loot: gold, potions, the 10 materials (Wood to Ultimium), gear, weapons and lore cards
- Death drops everything you carry; you respawn at your house

## Install (about 10 minutes the first time)

You need **Visual Studio 2022** with the "Game development with C++" workload installed,
because this is C++ code.

1. **Close Unreal.**
2. Unzip this file and copy its **Source** and **Content** folders into
   `E:\Unreal Projects\OADboss\` (let Windows merge the folders).
3. Is your project already a C++ project? Look for a folder `E:\Unreal Projects\OADboss\Source\OADboss`
   that existed before step 2 with a file `OADboss.Build.cs` in it.
   - **Yes:** go to step 4.
   - **No (Blueprint-only project):** open the project in Unreal, choose
     **Tools > New C++ Class > Actor**, name it `NykesBootstrap`, and click **Create Class**.
     Unreal turns the project into a C++ project and compiles. When it finishes, close Unreal.
4. Right-click `OADboss.uproject` > **Generate Visual Studio project files**.
5. Double-click `OADboss.uproject`. When Unreal asks to rebuild missing modules, click **Yes**.
   (Or open `OADboss.sln`, pick **Development Editor**, and build.)

## Play

1. **File > New Level > Basic**, then save it as `NykesTest`.
2. **Window > World Settings**. Under **Game Mode**, set **GameMode Override** to `NykesTestGameMode`.
3. Press **Play**, then click inside the game view so it takes your mouse.

## Controls

| Key | Action |
| --- | --- |
| WASD / Mouse | Move / look |
| Shift | Sprint |
| Space | Dodge |
| Left mouse | Attack |
| Right mouse | Weapon special (hold to block with a shield; hold and release to charge the crossbow) |
| Q / E | Skill from path 1 / path 2 |
| R | Combo (level 5) |
| T or middle mouse | Lock on |
| 1-9 | Drink the potion in that belt slot |
| Tab | Inventory: arrows move, Enter equip or drink, X drop, G pick equipment slot, U take off |
| F1 / F2 / F3 | Cycle race / class / weapon |
| F4 / F5 | Cycle skill path for Q / E |
| F6 | Level up (to test combos) |
| F7 | Summon Aero, the Rat King |
| H | Hide the help box |

## Changing numbers

The game reads the CSV files in `Content\Nykes\Data\` every time you press Play.
Edit one in Excel or Notepad (keep the column names), save, and press Play again.

## If something goes wrong

- **Build errors:** copy the first error from Visual Studio's Output window (or Unreal's
  compile log) and paste it into the chat. This code was written without access to
  Unreal Engine, so a small fix may be needed on the first build.
- **"Missing CSV files" in red:** the `Content\Nykes\Data` folder isn't in the right place.
- **Mouse doesn't turn the camera:** click inside the game view.
- **Everything is dark:** use a Basic level (it has a sun and sky), as in Play step 1.
