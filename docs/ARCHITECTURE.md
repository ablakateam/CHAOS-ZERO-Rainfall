# 📐 How the game is put together

This is a guided tour for somebody who opens the source for the first time. It names the files to start with. The comments in the code explain the details, often with the reason and the mistake that led to a rule.

## The big picture

```mermaid
flowchart LR
  subgraph World
    D[District.cpp<br>streets, houses, signs] --> C[City array<br>FBlockSection]
    C --> T[Topple10<br>lean and break-up]
    T --> K[Collapse.cpp<br>slabs, rooms, chains]
    K --> S[Settle9<br>nothing floats]
  end
  subgraph Fighters
    P[Runner<br>player, camera, input]
    R[Rival8 + RivalMind8<br>AXIOM]
    B[Body12<br>solid fallen bodies]
  end
  P -- throws --> C
  R -- throws --> C
  K -- crushes --> B
  subgraph Rules
    U[Duel8<br>rounds and health]
    E[Echo11<br>three turns of time]
    O[Replay10<br>death camera, kill cam]
  end
  B --> U
  U --> E
  U --> O
```

There is one level, `/Game/Zero/Signal`, and it is almost empty. The whole district is built by code when the game starts, from a seed.

`AZeroRunner` in `Zero.h` is the player pawn and also the centre of the game: it owns the city, the rules and the interface. It grew over thirteen versions, so its methods are spread over many `.cpp` files, each about one subject. The newer systems are small structs of their own that the runner owns through a `TSharedPtr` and ticks in a fixed order.

### What the numbers in the names mean

The number at the end of a file or variable is the version that introduced it: `Echo11` came with version 11, `Edge13` with version 13. It keeps names unique, because hiding a name is an error in this project, and it tells you which part is young. Two digits from 31 to 45 are older than `5` to `13`; the count started again after 4.5.

## Where to look

### 🏙️ City and destruction

| File | What it does |
|---|---|
| `District.cpp`, `Interiors.cpp`, `City37.*` | builds streets, houses, rooms, lamps, wires |
| `Brands9.inl`, `Alley10.inl` | signs, murals, posters and neon, each tied to the house that carries it |
| `Topple10.*` | a house that was hit: hole, shudder, one of six ways of falling, then storey after storey. The leaning front is a moving copy of the same instances, so everything on it leans along |
| `Collapse.cpp` | the falling pieces: Chaos bodies, wake-up, chains to neighbours, impacts, and who is under them |
| `Refracture.cpp`, `Fragment*`, `Fracture*` | large pieces that break again when they land |
| `Settle9.cpp` | asks every resting piece what holds it up, and lets it fall if nothing does |
| `Rigid13.*` | the volume of the small pieces: solver bodies without an actor, so that hundreds of frames, pipes and plates can lie on each other |
| `Edge13.*` | nobody and no camera gets behind the walls of the map |
| `Wreck43.inl`, `Street35.cpp` | vehicles and street furniture |
| `Physics38.cpp`, `Dynamics37.inl` | isolated tests of our own rigid-body steps |

### 🧍 The fighters

| File | What it does |
|---|---|
| `Runner.cpp` | input, camera, throwing |
| `CmcSource5.*`, `RunnerBridge5.*` | a hidden character with Epic's motion matching does the walking, the visible body follows it |
| `NovaPost7.*`, `Aim8.*` | the action layer on top: grips, draw, aim, release |
| `NovaFace6/7.*`, `NovaStrands5.*` | face and hair |
| `Rival8.*` | AXIOM: body, clothes, weapons, being hit |
| `RivalMind8.cpp` | what AXIOM decides: where to go, what to hit, when to dodge |
| `Pilot8.cpp` | a scripted average player that plays against AXIOM in tests |
| `Body12.*` | a fallen body is solid: no limb through a limb, no joint further than a person's |
| `Finale5.*`, `ImpactPose.cpp`, `Reactions.cpp` | from the first contact to the fall |

### 🎬 Rules, cameras and time

| File | What it does |
|---|---|
| `Duel8.*` | stages of a round, health, damage of each weapon |
| `Echo11.*`, `EchoSkin11.*` | records a turn, plays it back as a shadow that really throws, turns the street back, keeps the warnings |
| `Replay10.*` | the slow flight around a fallen fighter, and the kill cam from a tape of the last seconds |
| `Paint11.*` | red paint on body, street and lens |
| `Recall13.*` | the flight over a finished round of SOLO: the round again from its tape, and the plan of the camera |
| `Pall11.*`, `Janga5.*`, `StreetFX35.cpp` | smoke, dust and fire. A puff of smoke is a ball of space that the material `M_Smoke13` walks through |
| `BlackBox13.*` | the black box |

### 🖥️ Interface and sound

| File | What it does |
|---|---|
| `Interface.cpp`, `DuelHud8.inl`, `EchoHud11.inl`, `KillHud10.inl` | everything drawn over the picture, on a virtual 1920×1080 page |
| `Pages11.*`, `Footage12.*` | map and help, with short films of the game itself |
| `RainHUD.cpp`, `DisplayRuntime.cpp`, `Source/ZeroDisplay` | settings and display modes, with a trial that goes back by itself |
| `StructuralAudio.cpp`, `Sound37.cpp`, `OwnerWaves.inl`, `Tracks10.*` | the sound of structures, the reverb of the street, the wave table, the music |

### 🧪 Tests inside the game

`Proof.cpp` and every `*Review*.inl` are the automatic player and the staged films. They exist only in the Development build. See [TESTING.md](TESTING.md).

## How a throw becomes a collapse

1. `Throw()` in `Runner.cpp`, or `Launch()` in `Rival8.cpp`, starts a projectile with its own flight curve.
2. The hit is looked up in `Owners`, a map from component to the section of the city that owns it.
3. `Strike()` marks the section and hands it to `Topple10`, which leaves the hole and starts the lean. Side and direction come from the point of the hit.
4. After about two seconds `Topple10` lets one storey after another go. `Collapse.cpp` spawns their slabs with the position, turn and speed of the leaning part.
5. A slab that wants to pass a fighter asks `CheckHeavyContact`. Large pieces crush, small ones knock down.
6. `Settle9` watches the heap until everything rests on something.

## Habits of this code

* Distances are centimetres, times are seconds, everything runs on the clock of the game.
* The look is fixed: no Nanite, no virtual shadow maps, no Lumen. It is made for DirectX 11.
* Some tables are written by scripts, for example `OwnerWaves.inl` (sound) and `Metrics36.inl` (widths of letters). The scripts need the content, so they are not in this repository.
* A fix often keeps the old behaviour behind a flag such as `-ZeroOldEdge13`, in Development only. The same build can then show the fault and the cure.
