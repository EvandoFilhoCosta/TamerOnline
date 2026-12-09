# Move effects: one look per move, built from reusable looks (2026-10-26)

The owner, 26/10: "each move has its own effect, with its own small behaviour, so combat feels alive; a scratch shows
only claw marks, and that scratch serves other moves too". Today (`UPTMoveVfxSettings`, 2026-10-13/14) an effect is
chosen by the move's **animation family** and drawn by one of **eight generic Niagara systems** (projectile, stream,
slash, burst, ring, aura, shield, motes) in the type's colour: Ember and Water Gun look the same but for the colour.

## 1. The model
- A **look** is a named effect (`ClawMarks`, `Fireball`, `WaterJet`...). It has up to three parts, each a Niagara
  system made by script (`Tools/unreal/move_vfx_niagara.py`, from the engine's templates; colour and size are user
  parameters):
  - **Cast**: at the user's socket when the move starts (a glow in the mouth, sparks in the hands);
  - **Travel**: what goes from the user to the target or fills the shape (a fireball, a jet, a cone of flame, a beam);
  - **Impact**: at each victim when the hit lands (claw marks, a splash, a burst of embers).
- A move names its look in a new column of `moves.csv`, `vfx_look` (data, never code). Empty: today's family
  effect, so nothing breaks while the looks are made one by one.
- Looks are lines of `[/Script/PTGameplay.PTMoveVfxSettings] +Looks=(...)`: the three systems (soft references),
  sizes, durations, the socket, and the colour (the type's colour unless the look has its own).
- **Reuse:** one look serves several moves, with the colour or size changed by the move's type (Metal Claw is
  `ClawMarks` in steel grey, Karate Chop the same marks bigger and in one stroke).
- Everything stays cosmetic and local (`APTMoveVfxActor`, `MaxAlive` cap), spawned from the cast cue and the hit cue;
  it never changes a hit (combate.md). The Impact part rides the existing hit cue (its two magnitudes are the damage
  and the effectiveness), so a super-effective hit can draw a bigger impact.

## 2. The first looks (41 moves → 24 looks)

| Look | Moves | Cast / Travel / Impact (short) |
|---|---|---|
| ClawMarks | Scratch, Metal Claw, Karate Chop | — / — / three bright streaks across the target that fade |
| Fangs | Bite, Fire Fang, Lick | — / — / two jaws closing; Fire Fang adds embers, Lick a purple wave |
| ImpactBurst | Tackle, Quick Attack | dust at the feet / speed lines (Quick Attack) / ring of dust and a flash |
| WingSlash | Wing Attack | — / — / a wide feathered arc and loose feathers |
| TailArc | Tail Swipe | — / — / a low ground arc with dust |
| Fireball | Ember | glow in the mouth / a small fireball with a trail / embers and a little smoke |
| FlameCone | Flamethrower | glow / a cone of flame along the shape / scorch flicker |
| FireRing | Fire Spin | — / a ring of fire turning around the area / embers |
| DragonFlame | Dragon Rage, Dragon Breath | dark glow / violet-blue flame, a ball (Rage) or a line (Breath) / violet burst |
| WaterJet | Water Gun | droplets / a jet with spray / a splash |
| Bubbles | Bubble | — / a cloud of bubbles drifting into the area / bubbles popping |
| HydroBlast | Hydro Pump | a swirl / a thick line of water / a big splash and mist |
| VineWhip | Vine Whip | — / a green ribbon that cracks to the target / leaf bits |
| LeafBlades | Razor Leaf | — / spinning leaves through the cone / leaf cuts |
| SporeCloud | Poison Powder, Sleep Powder | — / a cloud that settles (purple or blue) / — |
| SolarBeam | Solar Beam | sun gathering (the charge) / a wide bright beam / a burst of light |
| WindGust | Gust, Fairy Wind | — / a swirl of wind lines (Fairy Wind: pink sparkles) / a puff |
| Stinger | Poison Sting, Twineedle | — / one or two thin needles / a small purple prick |
| Spark | Thunder Shock | sparks / a short zigzag from the user / an electric pop |
| LightningBolt | Thunderbolt | sparks / a bolt from above onto the target / a bright flash and ground sparks |
| PsyWave | Confusion | eyes glow / rings of distortion / the target wobbles (a pink shimmer) |
| Shard | Rock Throw, Ice Shard, Mud Slap | — / a rock, an ice shard or a mud ball / debris, ice bits or mud splat |
| SoundRing | Sing, Growl, Thunder Wave | — / rings going out (notes, a roar, a yellow electric ring) / — |
| Glare | Leer | the eyes flash / — / a red flash on the target |
| SelfShell | Harden, Swords Dance, Agility, Rest | a body look: a grey shell, crossing blades, speed streaks, floating "Z" |

## 3. The feel of a hit (with the looks, `combate.md`)
Path of Exile 2 as the ruler (the owner, 21/10): every number in `UPTCombatSettings`, all local and cosmetic.
- **Hit stop:** the hit victim's and the attacker's animations pause 40-80 ms (more on a super-effective or a
  critical hit; never on the server, never the movement).
- **Camera shake:** small, only for the player's own creature's hits and hits on it; bigger for a big hit.
- **Telegraph:** the existing ground mark (`GameplayCue.Move.Telegraph`) gets a clearer fill that grows until the hit.
- **Hit flash:** the existing `HitFlash` (CPD 2) in the type's colour.

## 4. Order of work
1. The `vfx_look` column and the `Looks` settings (C++), with a fallback to the family; a unit test (a move with a look
   resolves its look, a move without keeps the family).
2. The looks in the order of the starters and Route 1: ClawMarks, Fireball, WaterJet, VineWhip, ImpactBurst, Fangs,
   WingSlash, Stinger, Spark, then the rest. Each look: a picture burst (`-PTAnimPreview`, `-PTWorldBurst`) looked at
   before the next.
3. The hit feel (section 3).

## 5. States on the body (the owner, 26/10)
A creature (or trainer) with a status wears that status's own look for as long as it lasts (`UPTStateVfxComponent`,
`+StateEffects` lines; a line may name its own `System`). Today each one is a shared aura, shell or motes in a colour.

| State | Look |
|---|---|
| Poison | purple bubbles rising from the body and popping, a faint purple drip |
| Burn | small flames licking up the body, embers and a little smoke |
| Paralysis | short yellow zigzag sparks jumping over the body now and then (not all the time) |
| Sleep | "Z" letters floating up from the head, slow |
| Confusion | small stars or birds circling over the head |
| Freeze | ice crystals on the body and cold mist at the feet |
| Buff / Shield / Debuff | an upward glow (buff), a thin bubble (shield), a downward dark drip (debuff) |
| Shadow (variant) | dark purple smoke around the body |

The look is cosmetic and local; what a status does is only `PTStatus` (combate.md §12).
