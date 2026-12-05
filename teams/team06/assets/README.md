# Wall image assets

| File | Dimensions | Source and attribution | License |
|---|---|---|---|
| `david-lynch.png` | 823 × 1024 | David Lynch portrait supplied by the user on 2026-12-05; original clipboard filename `codex-clipboard-06cc0661-4047-483f-a4f6-cfb4a4b9c804.png`. Photographer not supplied. | Not supplied; not claimed as original team artwork. |

The portrait is an unchanged copy of the supplied PNG. It is loaded once in
`FoldGallery::init()` through the CityLab SDK, with clamping and mipmaps, and
displayed on a framed quad with its original aspect ratio. The scene uses
4 of the allowed 16 textures, within the 1024 × 1024 limit. Three additional
128 × 128 textures are generated in code by `makeBackroomsTexture()` during
`init()`: yellow wallpaper, worn carpet, and ceiling tiles. They are original
procedural patterns, not external image files. The checker-vortex
photograph has been removed; the wall recess is now original colored geometry.
