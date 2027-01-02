<h2>
    idol of sorrow changelog
    <img align="right" height="112" src="res/living.png">
</h2>

### `1.1`
_________________

### Missed a Spot

Secret doors added to the interpolation system, analog input on ladders fixed, and broken normals on a couple of the Key models are now patched offline.

Fun fact: some of the `select` models are strikingly different from the finalized version seen in-game. Here's the Release Rock.

<img src="res/c11/unga_bunga.png" width="640"/>

_________________
### `1.0`
_________________

### Flicker Filter

Experiencing blurry vision while playing King's Field? See your doctor in case it's a tumor, but check this first.

### Previews Revisited

Translucent items weren't being rendered correctly - it's been fixed with some additional code to catch those and adjust depth writes.

<p float="left">
  <img src="res/c10/herbal_liquid.png" width="190" />
  <img src="res/c10/crystal_vial.png" width="190" />
</p>

The draw was also using what I'm quite certain are placeholders for it's three-point directional lighting:

```c
f32 menu_model_light_colors[16] = {
    0.4f, 0.4f, 0.4f, 0.0f,
    0.4f, 0.4f, 0.4f, 0.0f,
    0.4f, 0.4f, 0.4f, 0.0f,
    0.3f, 0.3f, 0.3f, 0.8f,
};

f32 menu_model_light_directions[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
};
```

If this was intentional then it may as well have been flat shaded, so the implementation was probably scrapped before this could be finalized. I used the game's default ambient light to inform replacement matrices, to stay on the safe side - with a touch of extra nuance which, if working as intended, you won't be able to notice.

There was also a second texture-mapped pass over models for the player render (and, incidentally, in the `PoolPart_DrawTinted` variant used for flat sprites) that I somehow managed to overlook:

<img src="res/c10/envmap.png" width="640"/>

The final result is quite a departure from vanilla aesthetics, so it's configurable as "Menu Envmap" in the options.

### Timestep Expansion

Effects, script-driven movement and point light intensity now adhere to smooth interpolation at higher framerates.

### Roadmap?

It's done. Satisfaction guaranteed, or your bitcoins back.

If there are changes to come besides fixes or a PS2 optimization pass, they'll probably be codebase related (more cleanup, fleshing out the GS interface, etc.), insofar as it's deemed worth pursuing.

_________________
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

To go higher, simply increase "NTSC Frame Rate" or equivalent in emulator options (Graphics > Advanced in PCSX2).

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

This should be reserved for using the freecam or doing exploratory stuff. Don't be tempted into using them otherwise, unless you'd rather turn your game into King's Field: Modern Warfare.

The IOP modules used (`usbd.irx`, `ps2mouse.irx`, `ps2kybd.irx`) are sourced from [PS2SDK](https://github.com/ps2dev/ps2sdk).

### Free Camera

Speaking of, this was leftover code for something referred to, at least, as a "FreeCamera" mode.

<img src="res/c09/original_freecam.png" width="640"/>

Seems more like a prototype for the King's Map than anything else - but it's clearly meant to have been stubbed out, so your guess is as good as mine. It's been revamped here to operate more like the standard FromSoft freecam, complete with simulated entities.

<img src="res/c09/sorrow_freecam.png" width="640"/>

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
