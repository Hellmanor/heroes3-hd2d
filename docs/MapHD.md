# Adventure map texture prototype

With ERA HD enabled, the renderer checks for a MapHD directory in the game working
directory at startup. Choose one pack and put its .rgba files directly there.
Restart after changing packs. Remove or rename MapHD to use the normal filters.
No textures are shipped. Creature stacks and heroes are excluded. Unmatched frames,
towns and battles retain the usual renderer. The original opacity controls
silhouettes, shadows and outlines. Set map filtering to Lanczos for the baseline.

Each file is named WIDTHxHEIGHT-HASH.rgba. Dimensions include the original
one-pixel border. HASH is the 16-digit lowercase hexadecimal value obtained
by XORing each little-endian RGBA word into the 64-bit FNV offset basis then
multiplying by the FNV prime modulo 2^64. Rows follow SprUpload order.
The file contains straight RGBA8 at 4 or 8 times each dimension. Length selects
the scale. One 4096-square RGBA8 atlas (64 MiB) is allocated on the first
match. Entries beyond its capacity are skipped. The pack is read synchronously
on first encounter. This is a small scene experiment.

## Rebuilding locally

For a diagnostic build only, add /DH3HD_TEST to the compiler invocation.
Set H3HD_MAP_CAPTURE=1 and start in an isolated game copy with an empty MapHD
folder. This writes native sprite uploads there. Move that directory to source
in a separate workspace and list the chosen filenames in selection.txt, one
per line. Remove the environment variable before testing replacements.

Place the ESPCN_x4.pb and ESPCN_x2.pb models from
https://github.com/fannymonori/TF-ESPCN/tree/master/export in that workspace.
With numpy and opencv-contrib-python-headless 4.12.0.88, run
python tools/map_pack.py WORKSPACE. The 4x and 8x output directories contain
the alternatives. The second pass is a 2x model applied to 4x output.
