# Creature Animation and VFX Proposal

## Purpose and current state

Today the creatures use one shared set of placeholder clips, originally prepared around Criatura 004 and copied across bodies. The runtime exposes only broad `PhysicalMove` and `SpecialMove` slots, so attacks with very different intent currently read as the same action. This proposal defines an animation vocabulary for every species and every move in the current CSV data, with reusable body-plan locomotion, move-specific attack families, VFX sockets, and an implementation order. It is an art and animation plan; gameplay values remain authoritative in the CSV files.

All clips should remain in-place with root motion off, matching the current archetype contract. Locomotion speed is driven by gameplay. The suggested seconds below are presentation targets, not move balance values. `moves.csv` has `telegraph` but no `cast_time` column; therefore shaped attacks should stretch or hold their anticipation through the authoritative telegraph, while Single attacks synchronize to the melee impact delay or cosmetic projectile release/flight.

## Body plans

`[WRONG]` means the current generic Criatura 004-like biped set is clearly unsuitable. The group is based on visible anatomy, not only the provisional `archetype` value.

| Body plan | Species | Stand | Walk / run | Idle | Faint | Special notes |
|---|---|---|---|---|---|---|
| Biped with arms | Criatura 004, Criatura 005, Criatura 035, Criatura 056, Criatura 063, Criatura 124 | Balanced on two feet; species-specific posture | Alternating steps; Criatura 056 knuckle-led, Abra restrained, Criatura 124 gliding steps | Breathing, look, hand or ear motion | Lose balance, fall, settle | Best fit for the current base, but hand count, stance, tail and proportions still need authored variants. |
| Winged biped dragon | Criatura 006 `[WRONG]` | Heavy two-foot stance, wings folded, tail clear | Ground stride with wing counterbalance; flight cycle only because it has `Fly` | Wing flex, tail flame awareness | Kneel, wings sag, side collapse | Needs ground and flight locomotion states; `Ride` must not force a generic run. |
| Turtle biped / shell | Criatura 007 `[WRONG]`, Criatura 008 `[WRONG]`, Criatura 009 `[WRONG]` | Low center, shell-weighted | Short planted steps; faster run leans from ankles, not waist | Shell shift, head turn, tail motion | Withdraw partly, roll or slump without clipping shell | Criatura 009 cannon recoil and shell clearance need dedicated poses. |
| Plant-backed quadruped | Criatura 001 `[WRONG]`, Criatura 002 `[WRONG]`, Criatura 003 `[WRONG]` | Four planted feet under body mass | Diagonal quadruped gait; Criatura 003 slower and heavier | Plant breath/sway layered over body breath | Legs fold, body lowers, plant settles last | Plant growth is an attack origin and secondary-motion rig, not a rigid backpack. |
| Light quadruped mammal | Criatura 025 `[WRONG]`, Criatura 026 `[WRONG]`, Criatura 133 `[WRONG]` | Alert four-foot stance | Trot and bound; ears and tail follow through | Sniff, ear flick, tail variation | Stumble, curl onto side | Criatura 025/Criatura 026 electricity can build in cheeks and tail; Criatura 133 uses jaw and tail clearly. |
| Heavy quadruped | Criatura 111 `[WRONG]` | Wide, weight-forward four-foot stance | Heavy walk; committed gallop with minimal lateral sway | Paw/scrape and head weight shifts | Front knees buckle, mass rolls to side | Protect horn silhouette; `Ride` needs a readable steady gait. |
| Ground bird | Criatura 016 `[WRONG]`, Criatura 017 `[WRONG]`, Criatura 018 `[WRONG]` | Feet under breast, wings folded | Hop/waddle on ground; short run with wing assists | Peck, preen, head bob | Wings droop, breast lowers, side settle | Criatura 016 has no `Fly` capability and must stay grounded. Criatura 017 and Criatura 018 may use authored flight locomotion because they have `Fly`. |
| Flying insect | Criatura 015 `[WRONG]` | Low hover with abdomen balanced | Hover translation with faster wing cadence; no foot walk | Hover drift and stinger check | Wings fail, body drops and settles | `BirdMedium` is a data convenience, not a usable bird motion set. It has no `Fly` capability, so keep hover near ground and do not grant traversal flight. |
| Caterpillar / worm | Criatura 013 `[WRONG]` | Belly on ground, head raised | Body compression wave; faster inching hops | Antenna and head sway | Uncoils and lies still | Horn is the attack origin; never form imaginary limbs. |
| Cocoon | Criatura 014 `[WRONG]` | Upright shell supported at ground | Small rocking hops, never a legged walk | Tiny shell rock and eye movement | Tips over and becomes still | Harden should be almost entirely pose, material, and VFX. |
| Stem plant | Criatura 069 `[WRONG]`, Criatura 070 `[WRONG]`, Criatura 071 `[WRONG]` | Root/feet or vine support beneath flexible stem | Springy root hops; larger stages swing their mass | Stem sway, leaf flutter, mouth motion | Stem folds and plant slumps | Mouth and leaves are distinct attack origins; avoid human arm gestures. |
| Fish out of water | Criatura 129 `[WRONG]` | On side or belly, continuously struggling | Flops and hops forward by body flexion; faster travel uses stronger repeated hops | Constant small flop, gill and fin motion | One last weak flop, then still | Never swims in the air. Water locomotion can later use a separate swim set; current ground presentation is always a flop. |
| Serpent | Criatura 130 `[WRONG]`, Criatura 095 `[WRONG]`, Criatura 147 `[WRONG]` | Coiled or S-curved body with head supported | Traveling body wave; Criatura 130 and Criatura 147 slither/hop on land, Criatura 095 rolls segments through the curve | Head tracking plus slow body wave | Head drops, wave propagates down body, then still | `FishSmall`/`CrawlerSmall` do not express anatomy. Criatura 130 has no `Fly`; do not air-swim. Surf/Dive may select a future water set. |
| Floating construct / orb | Criatura 081 `[WRONG]`, Criatura 109 `[WRONG]` | Fixed low hover | Smooth hover translation; faster motion tilts into travel | Bob, rotate, appendage/vent motion | Hover fails and body lowers or drops | `FishSmall` is incorrect. Criatura 109 vents gas; Criatura 081 attacks through magnets/body, with no invented hands or feet. |
| Floating ghost / blob | Criatura 092 `[WRONG]` | Low hover with gaseous perimeter | Drift with squash/stretch and trailing gas | Face changes and smoke circulation | Form loses cohesion and sinks/fades | `FishSmall` is incorrect. Keep silhouette readable while gas provides secondary motion. |
| Floating rock with arms | Criatura 074 `[WRONG]` | Low hover or knuckle-supported pose | Hand pulls / short hops, or controlled low hover | Fist flex and rock-body bob | Arms lose tension and body drops | Its CSV biped archetype must not create legs. Hands are valid origins; feet are absent. |

## Shared animation list per body plan

Each body plan needs the following minimum locomotion/emotion set before attack-family clips are added. Flight and water variants are additive, capability-gated sets. BattleIdle may reuse Idle initially with a more alert additive pose.

| Clip | Suggested length | Loop | Requirement / variation by body plan |
|---|---:|:---:|---|
| Idle | 2.0-3.5 s | Yes | Stable seamless cycle; continuous flop for Criatura 129, hover for floating bodies, grounded stance for birds without `Fly`. |
| Idle variation | 1.5-3.0 s | No | Look/preen/sniff/leaf sway/coil/rock/strong flop; at least two eventually. |
| BattleIdle | 1.5-2.5 s | Yes | Forward focus and attack-ready silhouette. |
| Walk | 0.8-1.4 s | Yes | One gait cycle: steps, trot, hop, inch, slither, flop, or hover translation. |
| Run | 0.55-1.0 s | Yes | Faster cycle without baked translation. Heavy and cocoon bodies may use a stronger hop cadence. |
| Hit react | 0.35-0.65 s | No | Direction-neutral first; preserve contact with ground and avoid shell/segment collapse. |
| Faint | 0.8-1.6 s | No | Ends exactly in the FaintLoop pose. |
| FaintLoop | 1.5-3.0 s | Yes | Nearly still breathing or subtle residual motion; no recovery. |
| Emote / cheer (`Happy`) | 1.2-2.5 s | No | Anatomy-specific celebration; no borrowed human gesture on limbless bodies. |
| Flight Idle / Fly | 1.0-2.0 s each | Yes | Only Criatura 006, Criatura 017, and Criatura 018 under current `Fly` capabilities. |
| Swim Idle / Swim | 1.2-2.4 s each | Yes | Future Surf/Dive presentation for Criatura 007 line, Criatura 130, and Criatura 147; never used on dry ground. |
| Attack family clip | 0.45-2.2 s | Usually no | Author only families used by species on that skeleton; anticipation may hold for the CSV telegraph. |

The production minimum per body plan is the common nine-clip base (`Idle`, `Idle variation`, `BattleIdle`, `Walk`, `Run`, `Hit react`, `Faint`, `FaintLoop`, `Emote / cheer`) plus the attack families actually required below. A family may need more than one authored clip when anatomy changes the action substantially; for example, a hand-thrown projectile and a mouth-spit share timing logic but not poses.

| Body plan | Required attack families in current data | Additive locomotion |
|---|---|---|
| Biped with arms | Claw/hand, Bite/tongue, Tackle, Spit projectile, Focused energy, Wind cast, Rest, Self buff, Song/cry, Gaze | None |
| Winged biped dragon | Bite, Wing strike, Tail sweep, Spit projectile, Breath stream, Area vortex, Rest | Flight Idle / Fly |
| Turtle biped / shell | Tackle, Bite, Spit projectile, Breath stream, Rest | Swim Idle / Swim when Surf/Dive presentation exists |
| Plant-backed quadruped | Tackle, Vine lash, Leaf fan, Powder/spore, Beam, Rest | None |
| Light quadruped mammal | Tackle, Bite, Focused energy, Self buff, Song/cry | None |
| Heavy quadruped | Tackle, Spit projectile | Ride gait variant |
| Ground bird | Tackle, Wing strike, Wind cast, Self buff, Song/cry | Flight Idle / Fly only for Criatura 017 and Criatura 018 |
| Flying insect | Dual jab, Spit projectile, Tackle, Shield, Self buff, Gaze | Low-hover walk/run equivalents |
| Caterpillar / worm | Spit projectile, Tackle | Inching walk/run |
| Cocoon | Spit projectile, Tackle, Shield, Gaze | Rocking-hop walk/run |
| Stem plant | Vine lash, Tackle, Leaf fan, Powder/spore | Root-hop walk/run |
| Fish out of water | Tackle | Flop/hop walk/run; optional future Swim Idle / Swim |
| Serpent | Bite, Tackle, Spit projectile, Breath stream, Shield, Rest | Slither walk/run; Swim Idle / Swim for Surf/Dive species |
| Floating construct / orb | Claw/hand proxy, Tackle, Spit projectile, Focused energy | Low-hover walk/run |
| Floating ghost / blob | Bite/tongue, Spit projectile | Drift walk/run |
| Floating rock with arms | Tackle, Spit projectile, Shield | Hand-pull/hop walk/run |

## Attack families

The hit/release point is normalized so animation can be retimed without changing gameplay. For Cone, Line, and Area shapes, anticipation enters a clean hold and the strike occurs when the CSV telegraph completes. For Single moves, release drives the cosmetic projectile or melee impact timing. Self moves have no damaging hit frame; their effect cue fires at the pose apex.

| Family | Moves | Three beats: anticipation; strike; recovery | Timing and hit / release point |
|---|---|---|---|
| Claw / hand strike | Scratch, KarateChop, MetalClaw | Draw one or both hands back; swipe/chop with torso turn; recoil to guard | 0.55-0.85 s; contact at 50-60%. Scratch may contain two close contacts in one clip. |
| Bite / tongue strike | FireFang, Bite, Lick | Head pulls back and mouth/tongue readies; jaw or tongue snaps forward; head retracts and mouth closes | 0.6-0.9 s; melee contact at 55-65%. FireFang ignites just before contact. |
| Tackle / charge | Tackle, QuickAttack | Compress and aim; body lunges in-place with a strong forward line; absorb momentum and reset | 0.5-0.8 s; contact at 55-65%. QuickAttack uses a sharper anticipation and recovery. |
| Wing strike | WingAttack | Wing opens away from target; wing/body cuts across; wing folds and balance returns | 0.65-0.95 s; contact at 55-65%. Ground birds remain planted or hop only slightly. |
| Tail sweep | TailSwipe | Hips and tail wind opposite; tail crosses target line; counter-rotate to stance | 0.7-1.0 s; contact at 55-65%. Keep tail socket arc unobstructed. |
| Vine lash | VineWhip | Plant/vine coils near body; vine snaps to target; vine recoils with elastic follow-through | 0.7-1.0 s; contact at 55-65%; emit from plant/leaf proxy socket selected during rigging. |
| Dual jab | Twineedle | Both stingers spread and body leans; alternating thrusts; stingers pull back and hover stabilizes | 0.65-0.95 s; two contacts around 50% and 65%, resolved by the move's single gameplay hit. |
| Spit projectile | Ember, DragonRage, WaterGun, Bubble, PoisonSting, IceShard, RockThrow, MudSlap | Brace and gather at mouth/body/hand/ground; snap forward and release; close mouth or settle recoil | 0.65-1.0 s; release at 55-65%, then cosmetic flight. Origin varies per species in the matrix below. |
| Breath stream | Flamethrower, DragonBreath, HydroPump | Plant feet/coil and inhale; mouth stays open through a sustained stream; stream stops, head recoils, breathe out | 1.2-2.2 s; start at telegraph completion for shaped moves, sustain 35-55% of clip. HydroPump has stronger recoil. |
| Focused energy cast | ThunderShock, Thunderbolt, ThunderWave, Confusion | Body compresses and energy gathers at cheeks/head/core; focused pulse releases; charge dissipates and pose relaxes | 0.7-1.1 s; release at 55-65%. ThunderWave expands rather than impacts physically. |
| Wind cast | Gust, FairyWind | Wings/arms/body draw air inward; sweep outward to launch a gust; feathers/body settle | 0.75-1.1 s; release at 55-65%, with projectile-style travel for current Single shape. |
| Leaf fan | RazorLeaf | Plant/leaves pull back; leaves fan toward the cone; foliage rebounds | 0.9-1.3 s; release at telegraph completion and aim down frozen cone direction. |
| Powder / spore shake | PoisonPowder, SleepPowder | Raise flower/leaves/body and tense; vigorous shake/puff; dust trails off and plant resettles | 1.0-1.5 s; Area releases at telegraph completion; Single releases at 55-65%. |
| Beam charge and hold | SolarBeam | Root body and open plant focal point; charge peaks and beam holds; light collapses and body rebounds | 1.4-2.2 s; charge holds through the Line telegraph, beam begins at completion, then brief sustain. |
| Area vortex cast | FireSpin | Circle head/tail/arms to gather heat; throw or breathe into the marked area; follow through and regain target | 1.1-1.6 s; release at end of Area telegraph; ground VFX owns the continuing vortex. |
| Rest / recovery | Rest | Lower into anatomy-specific resting pose; calm pulse at deepest pose; return toward battle stance | 1.4-2.2 s; self effect at 55-65%; can briefly hold but does not loop as an attack. |
| Shield / harden pose | Harden | Brace, tuck vulnerable parts, compress silhouette; shell/body locks; release tension | 0.9-1.3 s; self buff at 55-65%; aura/material flash marks the apex. |
| Self buff pose | SwordsDance, Agility | Gather balance/energy; perform species-specific flourish or rapid readiness beat; finish in sharper battle stance | 1.0-1.5 s; buff at 60-70%. Agility may use smear afterimages but no world displacement. |
| Song / cry | Sing, Growl | Inhale and lift head/chest; sustained voice gesture; close mouth and settle | 1.2-1.8 s; status/debuff release around 45-55%, sound/VFX may sustain. |
| Threatening gaze | Leer | Square head/eyes toward target; sharp eye flare and held glare; blink/release to stance | 0.75-1.1 s; debuff at 55-65%. |

## Per-species move matrix

Every row below corresponds to one row in `species_moves.csv`. Socket names are the standard names proposed in the next section; where anatomy lacks that socket, `Chest`, `Head`, or a rig-specific mapped proxy supplies the origin.

| Species | Move | Family | Creature-specific action | VFX origin and note |
|---|---|---|---|---|
| Criatura 004 | Scratch | Claw / hand strike | Plants its feet and makes two quick swipes, left then right, with both little hands. | `HandL`, `HandR`: short neutral claw trails; contact spark on target. |
| Criatura 004 | Ember | Spit projectile | Leans forward, opens its mouth, and spits one small flame. | `Mouth`: fire muzzle and small fire projectile; fire impact. |
| Criatura 004 | FireSpin | Area vortex cast | Winds its torso and tail, then spits a curling flame toward the marked area. | `Mouth`: fire muzzle/arc; `Ground`: circular fire vortex and mark. |
| Criatura 004 | Rest | Rest / recovery | Sits low, curls its tail safely aside, closes its eyes, and breathes out. | `Chest`: soft recovery pulse; body status aura. |
| Criatura 005 | Scratch | Claw / hand strike | Steps into two heavier alternating claw swipes with shoulder rotation. | `HandL`, `HandR`: longer claw trails; contact spark. |
| Criatura 005 | Ember | Spit projectile | Braces, snaps its head forward, and spits a compact flame. | `Mouth`: fire muzzle/projectile; fire impact. |
| Criatura 005 | FireFang | Bite / tongue strike | Lowers its head, ignites its teeth, and drives a flaming bite forward. | `Mouth`: fang ignition and bite arc; fire impact/status burst. |
| Criatura 005 | DragonRage | Spit projectile | Draws breath with chest expansion and barks a dense dragon-energy bolt. | `Mouth`: dragon muzzle/projectile; energy impact. |
| Criatura 005 | FireSpin | Area vortex cast | Sweeps its arms and tail around, then launches a spiraling flame at the mark. | `Mouth`: fire launch; `Ground`: circular vortex/mark. |
| Criatura 005 | DragonBreath | Breath stream | Plants wide, opens its mouth through the cast, and exhales a straight dragon-energy stream. | `Mouth`: charge, line stream, line impact/status sparks. |
| Criatura 005 | Rest | Rest / recovery | Drops into a guarded crouch, eyes closed, with tail flame kept clear. | `Chest`: recovery pulse and aura. |
| Criatura 006 | WingAttack | Wing strike | Grounds its feet, opens the near wing, and scythes it across the target line. | `Chest` mapped to attacking wing root: air trail; contact burst. |
| Criatura 006 | Ember | Spit projectile | Dips its long neck and spits a precise small flame. | `Mouth`: fire muzzle/projectile; impact. |
| Criatura 006 | FireFang | Bite / tongue strike | Pulls its neck back, lights its jaws, and lunges into a forceful bite. | `Mouth`: burning fangs and bite arc; fire impact. |
| Criatura 006 | DragonRage | Spit projectile | Expands its chest and releases a compressed dragon-energy bolt with neck recoil. | `Mouth`: dragon muzzle/projectile; impact. |
| Criatura 006 | TailSwipe | Tail sweep | Anchors both feet and rotates its hips so the tail sweeps low and wide. | `TailTip`: neutral trail; contact burst along sweep. |
| Criatura 006 | Flamethrower | Breath stream | Plants its feet, braces with open wings, and keeps its mouth open for a continuous stream. | `Mouth`: sustained fire stream/cone; burning impact and ground lick. |
| Criatura 006 | FireSpin | Area vortex cast | Uses neck and tail as a circular windup, then breathes a spiral into the marked area. | `Mouth`: fire launch; `Ground`: vortex and circular mark. |
| Criatura 006 | DragonBreath | Breath stream | Locks its stance and neck, then holds a narrow dragon-energy breath along the line. | `Mouth`: line charge/stream; energy impact/status sparks. |
| Criatura 006 | Rest | Rest / recovery | Lowers onto its haunches, folds its wings, and rests without covering the tail flame. | `Chest`: recovery pulse and aura. |
| Criatura 001 | Tackle | Tackle / charge | Compresses all four legs and drives its shoulder and forehead forward. | `Head`, `Chest`: speed streak and neutral contact burst. |
| Criatura 001 | VineWhip | Vine lash | Braces its feet as two short vines uncoil and snap forward. | `Chest` mapped to bulb vine bases: vine trails and contact snap. |
| Criatura 001 | PoisonPowder | Powder / spore shake | Hunches, shakes its bulb, and puffs poison dust outward. | `Chest` mapped to bulb top; `Ground`: poison cloud/area residue. |
| Criatura 001 | Rest | Rest / recovery | Folds its legs under its body while the bulb settles and breathes slowly. | `Chest`: recovery pulse and calm aura. |
| Criatura 002 | Tackle | Tackle / charge | Lowers its heavier flower bud and surges forward from all four legs. | `Head`, `Chest`: speed streak and impact burst. |
| Criatura 002 | VineWhip | Vine lash | Plants wide while two longer vines coil and crack toward the target. | `Chest` mapped to plant base: paired vine trails/contact. |
| Criatura 002 | RazorLeaf | Leaf fan | Pulls its foliage inward, then snaps it open to fan leaves through the cone. | `Chest` mapped to flower: leaf muzzle/fan and slicing impacts. |
| Criatura 002 | PoisonPowder | Powder / spore shake | Shakes the bud and broad leaves in a heavy poisonous puff. | `Chest`/plant top: poison burst; `Ground`: cloud/mark. |
| Criatura 002 | Rest | Rest / recovery | Kneels into the ground and lets the plant weight settle over its back. | `Chest`: recovery pulse and aura. |
| Criatura 003 | Tackle | Tackle / charge | Digs in, lowers its massive body, and makes one short crushing body surge. | `Head`, `Chest`: dust kick and heavy contact burst. |
| Criatura 003 | VineWhip | Vine lash | Anchors all four feet as thick vines roll out and strike with body-weight follow-through. | `Chest` mapped to flower base: heavy vine trails/contact. |
| Criatura 003 | RazorLeaf | Leaf fan | Compresses its canopy and forcefully fans a broad wave of leaves. | `Chest` mapped to flower: wide leaf fan and impacts. |
| Criatura 003 | SolarBeam | Beam charge and hold | Roots itself, opens the flower toward the target, charges, and holds the beam. | `Chest` mapped to flower center: solar charge/line beam/impact. |
| Criatura 003 | PoisonPowder | Powder / spore shake | Heaves its whole canopy once, releasing a dense poison cloud around the mark. | Flower proxy from `Chest`; `Ground`: poison cloud/area mark. |
| Criatura 003 | Rest | Rest / recovery | Lowers its belly and legs slowly while the canopy relaxes last. | `Chest`: broad recovery pulse and aura. |
| Criatura 007 | Tackle | Tackle / charge | Tucks its chin, leans its shell forward, and hops shoulder-first. | `Head`, `Chest`: speed streak and impact burst. |
| Criatura 007 | WaterGun | Spit projectile | Sets its feet, opens its mouth, and spits a short pressurized water shot. | `Mouth`: water muzzle/projectile; splash impact. |
| Criatura 007 | Bubble | Spit projectile | Puffs its cheeks and blows a cluster of bubbles toward the marked area. | `Mouth`: bubble cluster; `Ground`: bubble area/mark and pops. |
| Criatura 007 | Rest | Rest / recovery | Sits back and partly withdraws its head and limbs into the shell. | `Chest`: recovery pulse around shell. |
| Criatura 008 | Tackle | Tackle / charge | Crouches low and drives its shell-weighted shoulder forward, ears trailing. | `Head`, `Chest`: streak and impact. |
| Criatura 008 | WaterGun | Spit projectile | Braces with a tail counterbalance and fires a clean mouth jet. | `Mouth`: water muzzle/projectile; splash impact. |
| Criatura 008 | Bite | Bite / tongue strike | Pulls its head into its collar, then snaps out into a strong bite. | `Mouth`: jaw arc and neutral impact. |
| Criatura 008 | Bubble | Spit projectile | Leans back, inflates its cheeks, and exhales a wide bubble cluster. | `Mouth`: bubbles; `Ground`: area mark/popping impacts. |
| Criatura 008 | Rest | Rest / recovery | Settles onto its shell base and partly withdraws, tail curling beside it. | `Chest`: recovery pulse around shell. |
| Criatura 009 | Tackle | Tackle / charge | Drops its weight and makes a short shell-led shoulder ram without using the cannons. | `Head`, `Chest`: dust streak and heavy impact. |
| Criatura 009 | WaterGun | Spit projectile | Leans forward and fires a compact mouth jet, keeping cannons folded as authored. | `Mouth`: water projectile and splash impact. |
| Criatura 009 | Bite | Bite / tongue strike | Retracts its neck slightly, then drives its head out with a heavy jaw snap. | `Mouth`: bite arc and contact burst. |
| Criatura 009 | HydroPump | Breath stream | Locks its feet and shell, opens its mouth through the cast, and resists sustained recoil. | `Mouth`: charge and high-pressure line stream; large splash impact. |
| Criatura 009 | Bubble | Spit projectile | Raises its chin and blows a dense field of bubbles toward the area. | `Mouth`: bubble cluster; `Ground`: area mark/pops. |
| Criatura 009 | Rest | Rest / recovery | Sinks into a stable seated shell pose and partly withdraws its limbs. | `Chest`: recovery pulse around shell. |
| Criatura 013 | PoisonSting | Spit projectile | Rears its front segments and flicks its horn forward to launch the sting. | `Head`: poison needle projectile; poison impact. |
| Criatura 013 | Tackle | Tackle / charge | Compresses its body, then springs forward in one whole-body bump. | `Head`, `Chest`: short streak and contact puff. |
| Criatura 016 | Tackle | Tackle / charge | Crouches on both feet and performs a low forward hop with breast contact. | `Chest`: air streak and contact burst. |
| Criatura 016 | Gust | Wind cast | Stays grounded, opens both wings, and beats them forward in one strong gust. | `Chest` mapped to wing roots: wind muzzle/projectile and impact. |
| Criatura 016 | QuickAttack | Tackle / charge | Compresses into a tiny crouch and darts in-place with a fast grounded hop. | `Chest`: speed smear and contact burst. |
| Criatura 016 | Agility | Self buff pose | Makes two rapid grounded side hops and ends alert with wings tucked. | `Chest`: speed rings/afterimages and buff aura. |
| Criatura 016 | Growl | Song / cry | Plants its feet, lifts its beak, and gives a short forceful cry. | `Mouth`: sound rings; target debuff aura. |
| Criatura 017 | Tackle | Tackle / charge | Leans from a grounded bird stance and makes a wing-assisted body surge. | `Chest`: air streak and impact. |
| Criatura 017 | Gust | Wind cast | Spreads its larger wings and drives a focused gust forward. | Wing-root proxy from `Chest`: wind projectile/impact. |
| Criatura 017 | QuickAttack | Tackle / charge | Dips low and bursts forward with one sharp wingbeat, returning to ground stance. | `Chest`: speed smear and impact. |
| Criatura 017 | WingAttack | Wing strike | Pivots on its feet and cuts across with one extended wing. | Wing-root proxy: air blade trail and contact. |
| Criatura 017 | Agility | Self buff pose | Performs a rapid hop-turn with wing-assisted afterimages and lands ready. | `Chest`: speed rings/afterimages and aura. |
| Criatura 017 | Growl | Song / cry | Raises its head and chest and projects a territorial call. | `Mouth`: sound rings; target debuff aura. |
| Criatura 025 | QuickAttack | Tackle / charge | Drops onto its front paws and springs through a compact, very fast bound. | `Chest`: speed smear and impact. |
| Criatura 025 | ThunderShock | Focused energy cast | Crouches, raises its tail, and discharges a quick spark from charged cheeks. | `Head`: cheek charge/bolt; electric impact/status sparks. |
| Criatura 025 | Thunderbolt | Focused energy cast | Plants all four feet, arches hard, and releases a stronger sustained bolt pulse. | `Head` and `TailTip`: charge; electric projectile/impact. |
| Criatura 025 | Agility | Self buff pose | Makes two rapid quadruped feints and snaps into an alert low stance. | `Chest`: speed afterimages and buff aura. |
| Criatura 025 | ThunderWave | Focused energy cast | Hunches around its charged cheeks and expands a controlled electric wave forward. | `Head`: expanding electric rings; target paralysis aura. |
| Criatura 069 | VineWhip | Vine lash | Bends its stem back and lashes both leaf-arms forward like flexible vines. | `HandL`, `HandR` mapped to leaves: green trails/contact. |
| Criatura 069 | Tackle | Tackle / charge | Compresses its root feet and springs its whole stem forward. | `Chest`: leaf streak and impact puff. |
| Criatura 069 | PoisonPowder | Powder / spore shake | Shakes its leaves and bell head, puffing poison around the marked point. | `Mouth`/`Head`: powder puff; `Ground`: poison area/mark. |
| Criatura 069 | SleepPowder | Powder / spore shake | Sways hypnotically, then snaps its leaves together to send sleep dust forward. | `HandL`, `HandR`: sleep powder projectile cloud; target aura. |
| Criatura 129 | Tackle | Tackle / charge | Makes two grounding flops, then uses a stronger third body flex to hop forward and bump the target line. | `Head`, `Chest`: wet slap droplets and contact splash; never an air-swim trail. |
| Criatura 014 | PoisonSting | Spit projectile | Rocks back, then snaps the pointed shell forward to launch a poison needle. | `Head`: poison needle projectile and impact. |
| Criatura 014 | Tackle | Tackle / charge | Tips backward and hops its entire cocoon forward in one rigid bump. | `Chest`: dust puff and contact burst. |
| Criatura 014 | Harden | Shield / harden pose | Pulls perfectly upright, locks still, and tightens its shell silhouette. | `Chest`: shell sheen and defense aura. |
| Criatura 014 | Leer | Threatening gaze | Rocks toward the target and holds an intense unblinking eye flare. | `Head`: eye flare; target defense-debuff aura. |
| Criatura 015 | Twineedle | Dual jab | Stabilizes its hover, spreads both arm stingers, and delivers two alternating thrusts. | `HandL`, `HandR`: stinger trails; poison impact. |
| Criatura 015 | PoisonSting | Spit projectile | Curls its abdomen under and flicks a poison needle from the rear stinger. | `TailTip`: poison needle projectile and impact. |
| Criatura 015 | Tackle | Tackle / charge | Draws its wings tight for a moment and darts body-first through the target line. | `Chest`: speed streak and contact burst. |
| Criatura 015 | QuickAttack | Tackle / charge | Kicks its wing cadence up and performs an almost instantaneous hover dash. | `Chest`: sharp afterimage and impact. |
| Criatura 015 | SwordsDance | Self buff pose | Crosses both arm stingers, spins once in hover, and opens into an attack stance. | `HandL`, `HandR`: crossing arcs; attack buff aura. |
| Criatura 015 | Harden | Shield / harden pose | Pulls stingers and wings close and locks its carapace into a compact guard. | `Chest`: carapace sheen and defense aura. |
| Criatura 015 | Leer | Threatening gaze | Stops its hover drift and points face and stingers directly at the target. | `Head`: eye flare; target defense-debuff aura. |
| Criatura 018 | WingAttack | Wing strike | Plants or lands, opens its full wing span, and delivers a broad controlled wing cut. | Wing-root proxy from `Chest`: large air trail/contact. |
| Criatura 018 | Gust | Wind cast | Braces its feet and uses a deep two-wing beat to launch a strong gust. | Wing roots: wind projectile and impact. |
| Criatura 018 | QuickAttack | Tackle / charge | Crouches, explodes forward with one wingbeat, and returns to its grounded pose. | `Chest`: long speed smear and impact. |
| Criatura 018 | Tackle | Tackle / charge | Leans its breast and shoulders into a committed grounded body surge. | `Chest`: air streak and contact burst. |
| Criatura 018 | Agility | Self buff pose | Makes a rapid wing-assisted pivot with layered afterimages and settles alert. | `Chest`: speed rings/afterimages and aura. |
| Criatura 018 | Growl | Song / cry | Opens its wings slightly, raises its head, and projects a deep territorial cry. | `Mouth`: sound rings; target debuff aura. |
| Criatura 026 | Thunderbolt | Focused energy cast | Grounds all paws, raises its long tail, and releases a heavy cheek-and-tail discharge. | `Head`, `TailTip`: electric charge/bolt and impact. |
| Criatura 026 | ThunderShock | Focused energy cast | Snaps into a low crouch and fires a quick cheek spark. | `Head`: quick bolt and electric impact. |
| Criatura 026 | QuickAttack | Tackle / charge | Uses its tail for balance and makes a low, fast quadruped bound. | `Chest`: speed smear and contact. |
| Criatura 026 | Agility | Self buff pose | Whips its tail through a tight turn and performs two rapid feints. | `TailTip`, `Chest`: speed afterimages and buff aura. |
| Criatura 026 | ThunderWave | Focused energy cast | Wraps its tail forward like a conductor and pushes out a controlled electric wave. | `TailTip`, `Head`: expanding rings; paralysis aura on target. |
| Criatura 070 | PoisonPowder | Powder / spore shake | Rocks its hanging body and coughs a dense poison puff from its mouth. | `Mouth`: poison cloud; `Ground`: area mark/residue. |
| Criatura 070 | VineWhip | Vine lash | Coils its stem and snaps both leaves across the target line. | Leaf proxies `HandL`, `HandR`: vine/leaf trails and contact. |
| Criatura 070 | Tackle | Tackle / charge | Swings backward on its stem, then pendulums its whole body forward. | `Chest`: leaf streak and body impact. |
| Criatura 070 | SleepPowder | Powder / spore shake | Opens wide, sways once, and exhales a slow sleep-powder puff. | `Mouth`: sleep cloud projectile and target aura. |
| Criatura 071 | RazorLeaf | Leaf fan | Draws its broad leaves behind the body, then snaps them forward into a cone. | `HandL`, `HandR`: leaf fan and slicing impacts. |
| Criatura 071 | PoisonPowder | Powder / spore shake | Compresses its pitcher body and expels poison dust around the marked point. | `Mouth`: poison burst; `Ground`: area cloud/mark. |
| Criatura 071 | VineWhip | Vine lash | Anchors by its vine, coils the side leaves, and cracks them toward the target. | Leaf proxies: green trails and contact snap. |
| Criatura 071 | Tackle | Tackle / charge | Pulls its hanging mass back and swings mouth-first through the target line. | `Head`, `Chest`: speed streak and heavy impact. |
| Criatura 071 | SleepPowder | Powder / spore shake | Opens its pitcher mouth and sends a deliberate stream of sleep dust forward. | `Mouth`: sleep cloud projectile and target aura. |
| Criatura 130 | Bite | Bite / tongue strike | Coils its neck back, opens wide, and drives its head forward in a crushing bite. | `Mouth`: jaw arc and heavy contact burst. |
| Criatura 130 | WaterGun | Spit projectile | Supports its head with a body coil and spits a focused water bolt. | `Mouth`: water muzzle/projectile and splash impact. |
| Criatura 130 | Tackle | Tackle / charge | Compresses its grounded S-curve and surges its head and chest forward without air-swimming. | `Head`, `Chest`: dust/water flecks and heavy contact. |
| Criatura 130 | HydroPump | Breath stream | Coils firmly, holds its jaws open through the cast, and resists a violent water-stream recoil. | `Mouth`: high-pressure line stream and large splash impact. |
| Criatura 035 | FairyWind | Wind cast | Turns lightly, gathers air between both hands, and fans a sparkling gust forward. | `HandL`, `HandR`: fairy wind projectile and impact sparkle. |
| Criatura 035 | Tackle | Tackle / charge | Crouches with arms tucked and makes a buoyant whole-body hop forward. | `Chest`: soft speed streak and contact star. |
| Criatura 035 | Sing | Song / cry | Clasps its hands, inhales, and sings with gentle head and body sway. | `Mouth`: musical rings/notes; sleep aura on target. |
| Criatura 056 | KarateChop | Claw / hand strike | Shifts weight to one leg and drives a sharp open-hand chop down the target line. | `HandR`: chop trail and contact burst. |
| Criatura 056 | Tackle | Tackle / charge | Drops to a knuckle-led crouch and springs shoulder-first. | `Chest`: speed streak and impact dust. |
| Criatura 056 | RockThrow | Spit projectile | Scoops an implied rock from the ground, winds its arm, and throws overhand. | `Ground` to `HandR`: rock pickup/projectile and stone impact. |
| Criatura 056 | SwordsDance | Self buff pose | Executes two fast crossing arm cuts and ends in a fierce balanced guard. | `HandL`, `HandR`: neutral crossing arcs and attack aura. |
| Criatura 056 | Leer | Threatening gaze | Hunches forward, clenches both fists, and fixes the target with an angry stare. | `Head`: eye flare; target defense-debuff aura. |
| Criatura 063 | Confusion | Focused energy cast | Remains nearly still, raises both hands, and opens its eyes at the psychic release. | `Head`, `HandL`, `HandR`: psychic charge/projectile and mind impact. |
| Criatura 063 | Rest | Rest / recovery | Sits naturally, lowers its hands to its knees, and deepens its already calm breathing. | `Chest`: recovery pulse and calm aura. |
| Criatura 074 | RockThrow | Spit projectile | Reaches to the ground, pulls up a rock, and hurls it with a full arm swing. | `Ground` to `HandR`: rock projectile and stone impact. |
| Criatura 074 | MudSlap | Spit projectile | Plants one hand, scoops mud with the other, and slaps it forward. | `Ground` to `HandR`: mud projectile and splatter impact. |
| Criatura 074 | Tackle | Tackle / charge | Pulls both fists back and hops or glides its rock body straight forward. | `Chest`: dust streak and rock impact. |
| Criatura 074 | Harden | Shield / harden pose | Draws both fists against its body and locks into a compact stone guard. | `Chest`: stone sheen and defense aura. |
| Criatura 081 | MetalClaw | Claw / hand strike | Rotates its body and sweeps one magnet across like a rigid metal claw. | `HandR` mapped to magnet tip: metal trail and spark impact. |
| Criatura 081 | ThunderShock | Focused energy cast | Pulls both magnets inward, charges its central eye/body, and snaps out a bolt. | `Head`/`Chest`: electric bolt and impact sparks. |
| Criatura 081 | Tackle | Tackle / charge | Tilts back, then accelerates its whole metal body forward at low hover height. | `Chest`: speed streak, metal contact sparks. |
| Criatura 081 | ThunderWave | Focused energy cast | Spreads both magnets and broadcasts expanding electric rings from its core. | `Chest`: electric rings; paralysis aura on target. |
| Criatura 092 | Lick | Bite / tongue strike | Squashes its gaseous face, then shoots its tongue forward in an elastic lick. | `Mouth`: ghost tongue trail and status sparks. |
| Criatura 092 | PoisonSting | Spit projectile | Compresses its gas around the face and spits a small poisonous spectral needle. | `Mouth`: poison needle projectile and impact. |
| Criatura 095 | RockThrow | Spit projectile | Coils for support, hooks up a rock with its tail-side body motion, and snaps it forward. | `Ground` to `TailTip`: rock projectile and stone impact. |
| Criatura 095 | MudSlap | Spit projectile | Sweeps its lowest segments through the ground and flings mud toward the target. | `Ground`, `TailTip`: mud fan/projectile and splatter. |
| Criatura 095 | Tackle | Tackle / charge | Compresses its long curve and drives its head and first segments forward. | `Head`, `Chest`: stone dust and heavy contact. |
| Criatura 095 | Harden | Shield / harden pose | Tightens its coil, aligns its segments, and locks its head behind a stone guard. | `Chest`: rock sheen and defense aura across segments. |
| Criatura 109 | PoisonSting | Spit projectile | Swells, rotates a vent toward the target, and coughs a condensed poison barb. | `Mouth` or vent proxy: poison projectile and impact. |
| Criatura 109 | Tackle | Tackle / charge | Drifts back, compresses its gas, and bumps its whole body forward. | `Chest`: gas streak and contact puff. |
| Criatura 111 | MudSlap | Spit projectile | Scrapes one front foot through the ground and kicks a slab of mud forward. | `FootR`, `Ground`: mud projectile/fan and splatter. |
| Criatura 111 | RockThrow | Spit projectile | Hooks a rock upward with its horn and snaps its head to launch it. | `Ground` to `Head`: rock projectile and impact. |
| Criatura 111 | Tackle | Tackle / charge | Lowers its horn, digs in all four feet, and commits to a short heavy charge. | `Head`, `Chest`: dust trail and heavy contact burst. |
| Criatura 124 | IceShard | Spit projectile | Sweeps both hands together, forms a shard between them, and casts it forward. | `HandL`, `HandR`: ice shard projectile and shatter impact. |
| Criatura 124 | Confusion | Focused energy cast | Frames the target with both hands and pushes a focused psychic pulse outward. | `Head`, `HandL`, `HandR`: psychic projectile/mind impact. |
| Criatura 124 | Lick | Bite / tongue strike | Leans from the waist and flicks its tongue forward, then recoils with hands raised. | `Mouth`: tongue trail and status sparks. |
| Criatura 124 | Sing | Song / cry | Opens its arms, raises its chest, and sustains a swaying vocal phrase. | `Mouth`: musical rings/notes and sleep aura. |
| Criatura 133 | QuickAttack | Tackle / charge | Drops low and launches through a fast four-paw bound, tail balancing the turn. | `Chest`: speed smear and contact. |
| Criatura 133 | Tackle | Tackle / charge | Braces its hind legs and makes a direct shoulder-first pounce. | `Head`, `Chest`: dust streak and impact. |
| Criatura 133 | Bite | Bite / tongue strike | Pins its ears back, pulls its head aside, and snaps its jaws forward. | `Mouth`: bite arc and contact burst. |
| Criatura 133 | Growl | Song / cry | Squares its small stance, lifts its muzzle, and gives a determined growl. | `Mouth`: sound rings; target attack-debuff aura. |
| Criatura 147 | DragonRage | Spit projectile | Coils its lower body, lifts its head, and releases a compact dragon-energy bolt. | `Mouth`: dragon projectile and impact. |
| Criatura 147 | Tackle | Tackle / charge | Compresses its ground coil and springs head-and-chest forward in a smooth body wave. | `Head`, `Chest`: speed streak and contact. |
| Criatura 147 | Rest | Rest / recovery | Curls into a compact coil, rests its head on its body, and closes its eyes. | `Chest`: recovery pulse around coil. |

## Sockets

Use the same logical socket names on every skeleton so move presentation does not branch by species. A missing anatomical point is left absent and the move mapping chooses the documented fallback; do not place misleading sockets on imaginary limbs. `Ground` is a scene origin projected to terrain at runtime, not necessarily a bone.

| Socket | Purpose | Body plans that lack it or need a proxy |
|---|---|---|
| `Mouth` | Breath, spit, voice, bite, tongue muzzle | Criatura 081 and Criatura 014 lack a functional mouth; use `Head`/`Chest`. Criatura 109 may map it to the chosen vent. |
| `HandL`, `HandR` | Swipes, hand casts, held charge | Quadrupeds, birds, fish, serpents, caterpillar, cocoon, orbs and most plants lack hands. Bird wing roots and plant leaves may deliberately map to these logical names. Criatura 081 may map magnets. |
| `TailTip` | Tail trails, rear stinger, tail-origin attacks | Criatura 035/Criatura 063/Criatura 124/Criatura 074/Criatura 081/Criatura 092/Criatura 109, birds with no useful attack tail, Criatura 013/Criatura 014 and stem plants may omit it. Criatura 015 maps its abdomen stinger. |
| `Head` | Gaze, horn, cheek charge, head impacts | All plans need a head/focus point; Criatura 081 uses central eye, Criatura 092 its face center, Criatura 014 its upper shell. |
| `Chest` | Core charge, body aura, fallback origin | All plans need a stable visual center; for serpents use upper torso, for plants use body or plant base according to rig. |
| `FootL`, `FootR` | Footfalls, dust, kick-up, ground contact | Serpents, fish, caterpillar, cocoon, floating bodies and Criatura 092 omit them. Quadrupeds should additionally expose front/rear feet internally, while these logical sockets map to the primary contact pair. |
| `Ground` | Telegraph alignment, ground mark, pickup, dust | Required logically for every species; computed below the capsule/body, including hovering creatures. |

Recommended rig-specific extras, without changing the common contract, are wing roots/tips, plant or bulb center, leaf tips, cheek points, magnet tips, shell cannon muzzles, and serpent segment trail points. Moves in the current data still bind through the standard sockets above.

## VFX backlog

Priority `P0` is the starter trio plus Route 1 (Criatura 013 and Criatura 016). `P1` completes their evolutions and common status language. `P2` covers the remaining roster and polish. Effects should be modular by element and presentation role, not authored as one monolithic effect per species.

| Element / type | Reusable effects needed | Priority and first users |
|---|---|---|
| Neutral / Normal | Hand/wing/tail trails, tackle speed streak, body-contact impact, dust footfall, quick afterimage, cry rings | P0: Scratch, Tackle, QuickAttack, Growl; P1: WingAttack, TailSwipe, Sing, Leer. |
| Fire | Mouth muzzle, small projectile, sustained cone/stream, bite ignition, impact, circular ground mark/vortex, Burn aura | P0: Criatura 004 Ember; P1: FireFang, FireSpin, Flamethrower and Burn. |
| Water | Mouth muzzle, water projectile, bubble cluster, sustained line stream, splash impact, wet ground mark | P0: Criatura 007 WaterGun/Bubble; P1: Criatura 009 HydroPump. |
| Grass | Vine trail/contact, leaf cone/projectiles, solar charge/beam, green impact, growth/buff accent | P0: Criatura 001 VineWhip; P1: RazorLeaf and SolarBeam. |
| Poison | Needle projectile, powder muzzle/cloud, area ground mark, poison impact, Poison status aura | P0: Criatura 013 PoisonSting and Criatura 001 PoisonPowder; P1: plant powders and Criatura 015. |
| Flying / wind | Wing trail, gust/fairy-wind muzzle and projectile, air impact, feather motes | P0: Criatura 016 Gust; P1: WingAttack; P2: FairyWind. |
| Electric | Cheek/core charge, bolt projectile, expanding wave, impact sparks, Paralysis aura | P2: Criatura 025/Criatura 026/Criatura 081; promote to P1 if Criatura 025 joins the first-route presentation milestone. |
| Dragon | Mouth charge, compact projectile, sustained line stream, energy impact, paralysis accent for DragonBreath | P1: Criatura 005/Criatura 006; P2: Criatura 147/Criatura 130-related reuse. |
| Rock / Ground | Ground pickup, rock projectile, stone impact, mud scoop/fan, splatter impact, dust ground mark | P2: Criatura 056/Criatura 074/Criatura 095/Criatura 111. |
| Psychic / Ghost | Head/hand charge, psychic projectile/pulse, mind impact, tongue trail, confusion aura | P2: Criatura 063, Criatura 124, Criatura 092. |
| Ice | Hand/mouth muzzle, shard projectile, shatter impact, Freeze aura | P2: Criatura 124. |
| Steel | Metal trail, scrape spark, metal contact impact | P2: Criatura 081. |
| Fairy | Hand sparkle muzzle, sparkling wind projectile, star impact | P2: Criatura 035. |
| Bug | Stinger trails, paired jab accents, chitin glint | P0: Criatura 013 needle can share Poison; P2: Criatura 015 Twineedle. |
| Status / buff shared | Sleep notes/drowsy motes, Confusion orbit, Harden shield sheen, attack/move-speed buff aura, recovery pulse, generic debuff aura | P0: Rest presentation if retained for starters; P1: starter buffs/statuses; P2: full status set. |

Every damaging family needs a target impact even when the projectile is not a replicated actor. Area, Cone, and Line effects must preserve the current readable ground telegraph: faint outline, fill progression, frozen origin/direction, then impact at telegraph completion.

## Order of work

Counts are rough authored-clip estimates, not gameplay counts. They assume one locomotion/emotion base per distinct production skeleton and one attack-family clip per skeleton where reuse is visually credible; retargeted size variants still require cleanup.

1. **Starter trio base forms: Criatura 001, Criatura 004, Criatura 007.** Establish the pipeline, sockets, base locomotion/emotion, and their 12 assigned species-move clips. Roughly 36 clips total: about 24 shared/base clips across the three bodies plus 12 attack clips. First VFX: neutral contact, fire projectile, water projectile/bubbles, vine, poison powder, recovery.
2. **Starter evolutions: Criatura 002, Criatura 003, Criatura 005, Criatura 006, Criatura 008, Criatura 009.** Add scale/weight-specific base sets, Criatura 006 ground/flight states, beams/streams, bite, wing, tail, leaf fan and solar charge. Roughly 65-75 clips, depending on how much locomotion retargeting survives cleanup.
3. **First-route wild species: Criatura 013 and Criatura 016.** Grounded worm and grounded bird bases plus PoisonSting, Tackle, Gust, QuickAttack, Agility and Growl. Roughly 22-26 clips. This milestone must prove that non-biped locomotion replaces the copied set.
4. **First-route evolution follow-up: Criatura 014, Criatura 015, Criatura 017, Criatura 018.** Cocoon hop, insect hover, capability-gated bird flight, stingers, wing attacks and buffs. Roughly 38-46 clips.
5. **Nearby/common roster: Criatura 025, Criatura 026, Criatura 069, Criatura 070, Criatura 071, Criatura 129, Criatura 130, Criatura 133.** Prioritize Criatura 129's permanent ground flop and Criatura 130's grounded serpent motion. Roughly 65-75 clips.
6. **Remaining roster: Criatura 035, Criatura 056, Criatura 063, Criatura 074, Criatura 081, Criatura 092, Criatura 095, Criatura 109, Criatura 111, Criatura 124, Criatura 147.** Complete floating, heavy quadruped, serpent and specialist casting families. Roughly 85-100 clips.
7. **Polish pass.** Directional hit reacts, extra idle variations, turns, traversal transitions, flight/swim takeoff and landing, status loops, socket/VFX alignment, LOD/mobile review. Scope after in-game review rather than pre-counting.

## Data observations and constraints

- All 34 species have at least one assigned move, all 41 moves are assigned to at least one species, and the 148 species-move pairs are unique.
- `moves.csv` does not contain a `cast_time` field. It contains `telegraph`; Single and Self moves currently have no telegraph duration, while Cone, Line, and Area moves do. Animation release must therefore bind to the existing template event, not assume a new gameplay duration.
- Every move still points to only `PhysicalMove` or `SpecialMove`. Supporting these families requires either per-move/per-family montage selection or expanded data; simply replacing the two shared clips cannot express the matrix.
- `FishSmall` groups Criatura 129, Criatura 130, Criatura 081, Criatura 092, and Criatura 109 even though they require four distinct plans: fish flop, serpent, floating construct/orb, and ghost/blob.
- `CrawlerSmall` groups Criatura 013, Criatura 014, Criatura 095, and Criatura 147 even though caterpillar, cocoon, and serpent motion are not interchangeable. `BirdMedium` also groups Criatura 015 with Criatura 017/Criatura 018.
- There is no `Walk` capability in `species.csv`; every species has `move_speed`, so ground movement is implicit. Criatura 129 must interpret that movement as flopping/hopping rather than swimming. Criatura 130 likewise has Surf/Dive/Ride but no `Fly`, despite its Flying type.
- Criatura 016 and Criatura 015 have the Flying type but no `Fly` capability. Criatura 016 remains a ground hopper. Criatura 015 may visually hover close to the ground as anatomy requires, but should not receive traversal flight from animation alone.
- Only Criatura 006, Criatura 017, and Criatura 018 currently have `Fly`. Water-capable swim sets are relevant to the Criatura 007 line, Criatura 130, and Criatura 147 through Surf/Dive, but need an environment-state selector before production use.

## Open questions for the owner

1. Should each evolution use a fully unique skeleton/set, or may closely related stages share a rig with retargeted and cleaned clips?
2. Should Criatura 015's natural low hover be allowed everywhere even though it lacks the `Fly` traversal capability?
3. When Surf/Dive is not active, should Criatura 130 and Criatura 147 always make ground contact, or may they hover just above the ground while still clearly slithering rather than air-swimming?
4. Should Criatura 009's current WaterGun and HydroPump remain mouth-origin as the move names/matrix propose, or should its cannon muzzles become authorized extra sockets for those moves?
5. Do we want one or two directional hit reacts in the first pass, and how many idle variations are required for production acceptance?
6. May the animation data grow from the current two move slots to an explicit family/per-move selector, or must the first implementation choose clips through another data layer?
