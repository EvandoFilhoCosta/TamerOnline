# Analysis: can the trainer be a MetaHuman? (2026-10-16)

Asked by the user: the trainer will be customized at the start (hair etc.) and then mostly by clothes and shop cosmetics.
He would not like a very realistic character and is considering a MetaHuman. **Recommendation: no MetaHuman as the
in-game body. Yes as a source for a stylized one, if he likes the face tools.** Reasons, against the project's own rules:

| Question | MetaHuman | Our rule | Verdict |
|---|---|---|---|
| Triangles | A body plus head, hair and clothes is far above the trainer budget (`budgets.md`: 12 000 to 20 000 for the whole outfit). The engine's lower LODs help, but LOD0 on a phone is not allowed to be heavy | Trainer 12–20 k, 2048 atlas, mobile ~400 k visible | **Fails at LOD0; needs a custom reduction** |
| Hair | Groom (strands) by default; cards exist as lower LODs | No Nanite, Lumen, VSM; mobile forward + MSAA | **Strands off-budget; cards only** |
| Skeleton | Its own skeleton and facial rig (many bones), not the UE5 mannequin | Standard skeleton, ~60 bones, shared emotes and animations (`emotes.md`) | **Every animation must be retargeted; face bones add cost** |
| Dyes and cosmetics | Skin, clothes and hair are separate materials, but not the 4-region mask (RGBA head/body/legs/feet) of `aparencia.md` | Outfit parts share `M_PT_Outfit`, CPD colours | **Clothes must be remade for the 4-region mask** |
| Clothes | Cloth is built for the MetaHuman's own proportions | Modular parts (hat, shirt, pants, shoes), merged on mobile | **Every shop item rebuilt per body (M and F)** |
| Crowd | Each is heavy; towns show many players | Net/draw budgets measured at M4 | **Hard to keep 30 players on screen on phones** |
| Camera | Top-down and far: facial detail is never seen | Diablo-like camera | **Most of the cost buys nothing visible** |
| License | The MetaHuman terms allow use in Unreal projects including shipped games, with limits (check the current terms and any limit on use outside Unreal before relying on it) | Private repo, fan project | **Read the current terms first; not blocking** |

## What I would do instead
1. A **stylized human** (semi-realistic, like the art direction `arte.md`): a base body M and F, ~8–10 k triangles, the
   standard skeleton, a head with a few hair variants and the dye masks. This is the route `aparencia.md` already plans.
2. If he likes MetaHuman's face and body sliders: use **Mesh to MetaHuman / MetaHuman Creator only as a modeling aid**,
   export the result, then reduce and re-rig it in Blender (`Tools/blender/`, rest pose, `trainer-fbx.md`). This keeps the
   look and not the cost, but it is work for him in Blender.
3. Cosmetics as data: parts with ids from `DA_PT_AppearanceCatalog`; one mesh budget per part.

## What I could not check here
No editor on this machine: I did not open a MetaHuman or measure it. The table is from the project's budgets and from
what I know of MetaHuman; before deciding, import one at the lowest LOD and read its triangles and bones, and read the
current license page. If the measured LOD2 body plus clothes fits ~20 k and he accepts card hair, the answer becomes
"possible, for PC first".

Also note: the user said he is still looking for a base character and bought new packs (beach, more realistic). They
enter in the art session (`arte.md` §13); nothing of them goes to git until the license is confirmed
(`docs/pipeline/external-art.md`).
