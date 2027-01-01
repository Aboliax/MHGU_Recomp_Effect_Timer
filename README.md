# MHGU Recomp Effect Timer

A small mod for MHGU Recomp that shows all your buffs and ailments at once, and how long each one still lasts. The game itself shows one buff and one ailment at a time and switches between them.

![Five status icons next to each other, four with a timer bar and one with an infinity sign](images/bars.png)

- Every status icon stands next to your name, buffs first, then ailments. They are the game's own icons.
- The small bar under an icon runs down with the time left. It starts **green**, whatever the full time of the effect is, and blends to **yellow** by 30 seconds left and to **red** by 10 seconds. It stays red until the effect ends.
- Buffs without a time limit, such as Demondrug and Armorskin, have a small **infinity sign** instead of a bar.
- Use the same item again and the bar starts full again.
- If several things give you the same icon, the bar shows the one that lasts longest. With Demondrug and a Might Seed you see the seed's time first, then the infinity sign.
- Ailments that last until you shake them off have only their icon.

The time is what the game's own timer has left. Rolling to get rid of a blight, or a cure, still ends it early.

Up to 16 icons fit. Only your own change, not those of other hunters.

## Settings

Press Insert to open the recomp's plugin menu, then open **Effect Timer**. You can change the three colors, and how many seconds are left when the bar reaches the second and the third one. Turn on **Separate debuff colors and times** to give ailments their own set.

![The settings in the plugin menu](images/settings.png)

## What you need

- MHGU Recomp on Windows. Tested with version 0.25.2, both with no other mods and with many, at 16:9, 16:10 and 21:9.
- The game at version 1.4.0. The mod uses addresses from that version and won't work with others.

Not tested: online play, a Switch or an emulator, and every single buff and ailment (their timers were started directly, not by using every item and song).

## Install

Your *game folder* is the one with `mhgurecomp.exe` in it. Close the game first.

1. Get `MHGU-Effect-Timer.zip` from [Releases](https://github.com/Aboliax/MHGU_Recomp_Effect_Timer/releases), or build it yourself (see below), and unpack it into your game folder. You should end up with `mods\effect-timer\romfs\nativeNX\plugins\effect_timer.nro`.
2. If you have a `mods\load_order.txt`, add a line `effect-timer` to it. Only listed mods load when that file exists. If you don't have one, there is nothing to do.

To uninstall, delete `mods\effect-timer` and take its line out of `load_order.txt`.

The settings are kept in `effect_timer.bin` in the game's save folder.

## Is it working?

The game's `log.txt` should have the line `[effecttimer] v1.2 loaded`.

## Build it yourself

You need Python 3 and Zig from pip:

```
pip install ziglang==0.16.0
python build.py
```

This makes `out/MHGU-Effect-Timer.zip`. The main file is `src/effect_timer.c`; `colors.h` and `settings.h` next to it have the colors and the settings page.

The mod contains no game files.
