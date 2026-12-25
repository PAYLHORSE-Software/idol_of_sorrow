<h2>
    idol of sorrow changelog
    <img align="right" height="112" src="res/living.png">
</h2>

### `0.9`
_________________

First release!

You should find this to be no less stable than the vanilla game. I haven't tested on original hardware yet, but it shouldn't be too far off from being playable on a stock PS2 as well.

### Options OSD

Press **L3** + **R3** to access the Options Menu.

> <img src="res/glyph/dpad_left.png" width="20" style="vertical-align: middle;"/>
> <img src="res/glyph/dpad_right.png" width="20" style="vertical-align: middle;"/>
> : Edit Selection<br>
> 
> <br> Hold <img src="res/glyph/circle.png" width="20" style="vertical-align: middle;"/>
> +
> <img src="res/glyph/dpad_left.png" width="20" style="vertical-align: middle;"/>
> <img src="res/glyph/dpad_right.png" width="20" style="vertical-align: middle;"/>
> : Edit x10<br>
>
> Hold <img src="res/glyph/triangle.png" width="20" style="vertical-align: middle;"/>
> +
> <img src="res/glyph/dpad_left.png" width="20" style="vertical-align: middle;"/>
> <img src="res/glyph/dpad_right.png" width="20" style="vertical-align: middle;"/>
> : Edit x100<br>
>
> While in Debug Mode, 
> <img src="res/glyph/square.png" width="20" style="vertical-align: middle;"/> 
> switches to the Debug Menu.
>
> **L3** + **R3** again or <img src="res/glyph/cross.png" width="20" style="vertical-align: middle;"/> to exit.

### Unlocked Framerate

The game now renders at maximum speed (60 FPS) by default.

To go higher, simply increase 'NTSC Frame Rate' or equivalent in emulator options (Graphics > Advanced in PCSX2).

Simulation advances independent of the renderer, at a fixed 29.97 Hz to match the game's original behavior.
Remainders inform an interpolation between current and next state, a la [Gaffer's timestep](https://gafferongames.com/post/fix_your_timestep/).

This is the most significant divergence from the original code. Camera movement, skeletal animation, root motion, scrolling textures, particle effects, water wobble, and UI have all been accounted for, and are now *smooth as fuck* at high framerates - 
to the point of looking a little uncanny on a PS2 viewport.

I may have missed an edge case, so do leave an issue if anything looks suspiciously choppy. Dropping Game Speed all the way down is a good way to confirm.

### 3D Previews

Believe it or not, this was already implemented in the code. Rotation was just zeroed out, and load paths swapped from `select` to `select2` - replacing all the models with the flat sprites we see in retail.

You can 'inspect' by holding <img src="res/glyph/L2.png" width="20" style="vertical-align: middle;"/>. I also made minor adjustments to the Equip menu's Status interface, just so previews remain visible while flipping through items.

### Analog Input

Enjoyers of [MrGrim's patch](https://www.reddit.com/r/KingsField/comments/s94xul/kings_field_the_ancient_city_modern_controls/?share_id=2yGJejwbybjAzrWvQmCYb&utm_medium=ios_app&utm_name=ioscss&utm_source=share&utm_term=1) should find the Turn Gain, Turn Loss and Sticky Ladder configuration options familiar. Turn Loss defaults to 2x, to keep the right stick feeling responsive. 
Turn Speed, however, is now locked to vanilla, as not to mess with the game's balance. For a faster camera, increasing Game Speed is the better compromise.

The underlying implemention is also a little different. Classic and analog no longer share an interface, but are instead distinct modes of input. The analog sticks are thus freed from axial constraints (and, for the classically inclined, movement buttons freed from inaccurate compensation) - so you should find that movement feels much smoother.

### Mouse Input

An emulated USB Mouse (Controllers > USB Port in PCSX2) can also be used to control the camera. Keyboard input hasn't been fully implemented yet, but until then you can always hook one up through controller bindings.

This should be reserved for using the freecam or doing exploratory stuff: don't be tempted into using them otherwise, unless you'd rather turn your game into King's Field: Modern Warfare.

The IOP modules used (`usbd.irx`, `ps2mouse.irx`, `ps2kybd.irx`) are sourced from [PS2SDK](https://github.com/ps2dev/ps2sdk).

### Free Camera

Speaking of, this was leftover code for something referred to, at least, as a 'FreeCamera' mode.

<img src="res/c09/original_freecam.png" width="480"/>

Seems more like a prototype for the King's Map than anything else - but it's clearly meant to have been stubbed out, so your guess is as good as mine. It's been revamped here to operate more like the standard FromSoft freecam.

Find it on the Debug Menu 
(or hold <img src="res/glyph/circle.png" width="20" style="vertical-align: middle;"/>
\+ press **L3** while in Debug Mode).

> <img src="res/glyph/L2.png" width="20" style="vertical-align: middle;"/>
> <img src="res/glyph/R2.png" width="20" style="vertical-align: middle;"/>
> : Ascend/Descend<br><br>
> 
> Toggle:
> 
> &emsp;&emsp;&ensp;MapObjects<br>
> &emsp;&emsp;&emsp;&emsp;&ensp;&nbsp;<img src="res/glyph/dpad_up.png" width="20" style="vertical-align: middle;"/><br>
> Effects
> <img src="res/glyph/dpad_left.png" width="20" style="vertical-align: middle;"/>
> &emsp;&nbsp;&nbsp;&nbsp;<img src="res/glyph/dpad_right.png" width="20" style="vertical-align: middle;"/>
> MapItems<br>
> &emsp;&emsp;&emsp;&emsp;&ensp;&nbsp;<img src="res/glyph/dpad_down.png" width="20" style="vertical-align: middle;"/><br>
> &emsp;&emsp;&emsp;&ensp;Entities
> 
> 
> With <img src="res/glyph/circle.png" width="20" style="vertical-align: middle;"/> held:
> 
> &ensp;&ensp;Texture Mapping (TME)<br>
> &emsp;&emsp;&emsp;&emsp;&nbsp;<img src="res/glyph/dpad_up.png" width="20" style="vertical-align: middle;"/><br>
> HUD&nbsp;
> <img src="res/glyph/dpad_left.png" width="20" style="vertical-align: middle;"/>
> &emsp;&nbsp;&nbsp;&nbsp;<img src="res/glyph/dpad_right.png" width="20" style="vertical-align: middle;"/>
> &ensp;Fog (FGE)<br>
> &emsp;&emsp;&emsp;&emsp;&nbsp;<img src="res/glyph/dpad_down.png" width="20" style="vertical-align: middle;"/><br>
> &emsp;&emsp;&emsp;Simulation
> 

### Codebase

Most of the added code is sequestered in `sorrow.c`. Changes made elsewhere are marked with `@sorrow`.

The decomp isn't perfect, in what pertains to reflecting the original C - so do watch out for weird naming, hardcoded values already defined as constants elsewhere, etc. if you happen to be studying the code.
