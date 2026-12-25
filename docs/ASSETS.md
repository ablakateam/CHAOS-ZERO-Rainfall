# 🎨 The content that is not here

The repository has the code. The pictures, models, animation and sound of the game are only in the [release](https://github.com/ablakateam/CHAOS-ZERO-Rainfall/releases), packed into the finished game.

**Why?** A part of the content comes from sample packs of Epic Games. Their licences allow us to ship them inside a game, but not to pass them on as files. Our own content is mixed with them in the same materials and skeletons, so a half content folder would not open. We would like to publish our own models, signs and sounds later. If that would help you, please say so in an issue.

## What the code expects

| Folder under `Content` | What | From |
|---|---|---|
| `Zero` | level, materials, street kit, signs, fonts, effects, sound | our own work, plus the parts listed in [THIRD_PARTY.md](../THIRD_PARTY.md) |
| `Zero/GAS5`, `Characters`, `Blueprints`, `Audio`, `Input`, `Levels`, `Misc` | walking, running, stopping, turning | Epic, *Game Animation Sample* and engine template, retargeted |
| `MetaHumans`, `MetaHuman6`, `Zero/B1`, `Zero/B15`, `Face7` | the bodies, heads, hair and clothes of Nova and AXIOM | Epic, *MetaHuman*, changed by us |
| `NiagaraExamples` | some explosions, sparks and smoke | Epic, *Niagara Examples Pack* |
| `Attract5`, `Help12` | films behind the menu and in the help | our own |

The first start checks its content. If something important is missing, the log says `absent` or `missing` with the name.

## How the pictures in the city were made

All signs, murals, posters and tags are drawn by code as vector graphics, turned into textures and hung on the houses by `Brands9.inl` and `Alley10.inl`. The product names in the alleys are inventions. Rebar, slabs, breaks and chips come from Blender scripts, and most dust and smoke comes from fluid simulations that we baked into flip books.
