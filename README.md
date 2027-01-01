# MHGU Recomp Effect Timer

A small mod for MHGU Recomp that shows how long your buffs and ailments still last. Each status icon next to your health bar gets a small bar that runs down with the time left.

![Two status icons with their timer bars](images/bars.png)

- The bar starts **green**, whatever the full time of the effect is, and blends to **yellow** by 30 seconds left and to **red** by 10 seconds. It stays red until the effect ends.
- The game shows one buff and one ailment at a time and switches between them when you have several. The bar always belongs to the icon that is showing.
- Use the same item again and the bar starts full again.
- If several things give you the same icon, the bar shows the one that lasts longest.
- Demondrug, Armorskin and their mega versions have no time limit: they last until you faint. Their bar stays full. A seed or powder on top shows its own time first, then the bar is full again.

It covers the boosts from items, hot and cold drinks, hunting horn songs, poison, lowered defense and the elemental blights. Other effects that have no time limit, or end when you do something, have no bar. A few special effects and weapon states aren't covered either, and then you only see the icon.

The time is what the game's own timer has left. Rolling to get rid of a blight, or a cure, still ends it early.

To make room for the bars, the two icons stand a little further apart. Only your own icons change, not those of other hunters.

## Settings

Press Insert to open the recomp's plugin menu, then open **Effect Timer**. You can change the three colors, and how many seconds are left when the bar reaches the second and the third one. Turn on **Separate debuff colors and times** to give ailments their own set.

![The settings in the plugin menu](images/settings.png)

## What you need

- MHGU Recomp on Windows. Tested with version 0.25.2, both with no other mods and with many, at 16:9, 16:10 and 21:9.
- The game at version 1.4.0. The mod uses addresses from that version and won't work with others.

Not tested: online play, a Switch or an emulator, and every single buff and ailment (attack up, defense up and mud were tried).

## Install

Your *game folder* is the one with `mhgurecomp.exe` in it. Close the game first.

1. Get `MHGU-Effect-Timer.zip` from [Releases](https://github.com/Aboliax/MHGU_Recomp_Effect_Timer/releases), or build it yourself (see below), and unpack it into your game folder. You should end up with `mods\effect-timer\romfs\nativeNX\plugins\effect_timer.nro`.
2. If you have a `mods\load_order.txt`, add a line `effect-timer` to it. Only listed mods load when that file exists. If you don't have one, there is nothing to do.

To uninstall, delete `mods\effect-timer` and take its line out of `load_order.txt`.

The settings are kept in `effect_timer.bin` in the game's save folder.

## Is it working?

The game's `log.txt` should have the line `[effecttimer] v1.1 loaded`.

## Build it yourself

You need Python 3 and Zig from pip:

```
pip install ziglang==0.16.0
python build.py
```

This makes `out/MHGU-Effect-Timer.zip`. The main file is `src/effect_timer.c`; `colors.h` and `settings.h` next to it have the colors and the settings page.

The mod contains no game files.
