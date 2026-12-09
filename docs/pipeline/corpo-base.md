# How to bring in a new base body pack (male and female) for the trainer

Written on 2026-10-21 for the user, who is choosing a pack of base bodies with hair, eyes and faces. The goal: **the
pack enters as data**, with no code change. Block4 now has a compiled, reimported base and native/multiplayer
tests; it is a partial catalog, not a finished art pack. Online persistence still lacks test credentials.
Current evidence: integration checkpoint (relatório apagado em 12/10/2026, no histórico do git); see "What exists today".

## 1. What to look for in a pack (before buying)
| Question | Why it matters here | Where the limit is |
|---|---|---|
| **Is the skeleton the UE5 mannequin's (or compatible)?** | The game's walk, emotes, death and hit reactions are made for it. A pack with its own skeleton needs every clip retargeted (the "Action Male and Female" pack has its own 68 bones: its emotes and death did not play) | `emotes.md`, `budgets.md` ("standard UE5 skeleton") |
| **Is the body modular?** (head, hair, eyes, brows, body as separate meshes on the same skeleton) | Each part becomes one entry of the catalog; a body in one piece cannot be customised | `aparencia.md` |
| **Triangles of a whole dressed character** | The trainer's budget is 12,000 to 20,000 with everything on | `budgets.md` |
| **LODs** | The phone needs them; a pack with one LOD needs them generated | `budgets.md` |
| **Textures** | A 2048 atlas per trainer on the phone; 4096 textures are reduced at import | `budgets.md` |
| **Can skin, hair and eyes be tinted?** (a mask, or a plain colour parameter) | Colours are Custom Primitive Data on shared materials, never one material per colour | ADR-007 |
| **Hair** | Cards or a solid mesh, skinned to the head or riding the head bone. No strand grooms | `budgets.md` |

## 2. Where the pack goes
1. Put the folder in `docs/maps/` (it is not in git). Tell the session its name.
2. The session copies it to `Content/<the pack's own root name>/` (its assets reference that name) and adds that
   folder to `.gitignore`. **A third party's pack never goes to git** (ADR-029).
3. `Tools/unreal/pack_characters_audit.py` (change `ROOT`) measures it: bones, triangles, LODs, textures, per mesh.
   The numbers go to `docs/pipeline/external-art.md` with the pack's origin.

## 3. Skeleton and animations
- **Same skeleton as the mannequin:** nothing to do; the project's animation Blueprint drives it.
- **Compatible skeleton (same bone names, other proportions):** assign the mannequin's skeleton at import, or add the
  pack's skeleton as a compatible skeleton of the mannequin's. Check one emote and the death in the editor.
- **Its own skeleton:** an IK Rig for each skeleton and an IK Retargeter between them; export the project's clips
  (walk, run, the emotes, death, hit) to the new skeleton with a versioned script (`Tools/unreal/`), in place (root
  motion off), and run `PTAnimation::WarnIfRootMotion`. This is the expensive path: prefer a pack that avoids it.

## 4. Where each part enters (the catalog, block 4)
One entry per part, with a small id that never changes and is never reused (ADR-007):

| Type | What it is | Follows |
|---|---|---|
| Body | the base mesh, male and female | the leader of the pose |
| Head | the face mesh | the body's pose |
| Hair | cards or a solid mesh | the pose, or the head bone when it has its own skeleton |
| Eyes, Brows | meshes or a material layer on the head | the head |
| Underwear | what is under the outfits | the pose |
| Colours | skin, hair, eyes: indices into palettes | Custom Primitive Data |
| Sliders | height, build... as small numbers (0 to 255) | morph targets or bone scale |

Only the ids, the colour indices and the slider values replicate and are saved. Swapping the pack is swapping these
entries (their meshes), nothing else.

## 5. Checks before it is used
- every part against `budgets.md` (the audit script), and the sum of a whole character;
- the hair stays on the head while walking and in an emote;
- an outfit of the catalog still fits (or the outfits are remade for the new body);
- `PTSetBody`, the dye commands and a save and load give the same character back.

## What exists today (2026-10-21)

Current validation update (2026-10-08 after owner closed editor): full native build and catalog reimport passed;
136 native units passed, including BodyParts.Assets/Rules/Save and DeviceCoverage. Two-bot diagnostic passed
41 checks, including local/remote cone components, rejection, removal, height record and View tap/hold.
Real online persistence still requires local test-account credentials. See (relatório apagado em 12/10/2026, no histórico do git)
for closing battery and screenshot evidence; the older blocked-editor paragraph below is historical.

Actual-date update (2026-10-08, Codex continuation): the initial part catalog code now exists in
`Source/PTGameplay/Public/Appearance` and `Source/PTGameplay/Private/Appearance`, with CSV inputs and `Tools/unreal/m9_body_parts.py`.
The own test entry is an engine cone riding the head, with CPD tint. Ten Python tests pass, including named rotation axes. The importer now checks class/assets before changing material; reimport is pending. SQL appearance storage round-trip passes, not the client/game path. Native tests,
two-client replication and real online save/load are not certified: the owner’s open editor blocks acceptance.
Only the height slider acts; the other two remain reserved. Character creation is not implemented.
The statements below describe the older checkpoint, not completion of block 4.
- The project's own trainer (one mesh per body, the mannequin's skeleton) is the default.
- `UPTLocalTrainerVisuals` shows a local pack's model for a catalog body (`pt.LocalTrainerPack 1`): a whole model put
  together from fixed parts, as a test. It is not the catalog of parts.
- The catalog of parts and the creation screen are blocks 4 and 5 of the work order.
