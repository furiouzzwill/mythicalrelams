# Editable UE5 Landscape

These optional PNGs reproduce the island terrain in an editor level. The playable project builds its own mesh when the game starts. Keep this Landscape in a separate level with the standard GameMode to avoid overlapping ground and collision. The PNGs provide terrain only. Towns, vegetation, water, lighting, and gameplay are generated separately in the playable project.

## Import

1. Open a fresh level. Use **Landscape → Manage → New Landscape → Import from File** and choose `Elevation.png`. Leave **Flip Y Axis** off.
2. Set section size to **63 × 63 quads**, sections per component to **2 × 2**, and component count to **8 × 8**. The overall resolution should be **1009 × 1009**.
3. Use scale **X 203.174603, Y 203.174603, Z 200** and zero rotation. Center the terrain bounds at X 0 and Y 0 with the Landscape actor at Z 0. The edges should reach ±102400 cm on both axes. Sea level is Z 0.
4. Click **Import**. Check that the northern capital's flat ground is at UE coordinates (60000, 0, 9100) cm. The southern capital is at (−60000, 0, 2700) cm. The central shrine sits at (0, 0, 3700) cm.

The 16-bit grayscale samples encode height in metres as `(value - 32768) / 64`. The 1025 × 1025 runtime grid was bilinearly resampled to the same 2048 m footprint at a Landscape-compatible resolution. Individual ridges can shift slightly between meshes. The PNGs place north toward image right and east toward the bottom, matching Unreal +X north and +Y east.

## Materials

For a quick colour pass, import `BaseColor.png` as sRGB and sample it with UVs computed from world position in centimetres using `(AbsoluteWorldPosition.xy / 204800 + 0.5) * (1008 / 1009) + 0.5 / 1009`. Clamp both texture axes. Connect RGB to Base Color.

For tiled materials, create a **LandscapeLayerBlend** with **LB Weight Blend** entries named `Road`, `Paving`, `Beach`, `Snow`, `Volcanic`, `Rock`, `Forest`, and `Meadow`. Create weight-blended Layer Info assets for all eight and import their matching grayscale PNGs together when creating the Landscape. The weights sum to 255 at every vertex. Rebuild and verify the rasters from the source package with `python buildworld/landscape_ue.py` using NumPy, SciPy and Pillow.
