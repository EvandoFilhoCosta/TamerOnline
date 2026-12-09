# Item icon mapping

## Source and ownership

The icons were extracted from the reference server's client and placed by the owner in the local folder
`docs/maps/sprits/icones_itens/`. The searchable source index is
`docs/maps/sprits/manifesto_icones_itens.csv`. Both the extracted image folder and the reference material remain
local and must not be committed.

`Tools/unreal/data/item_icons.csv` stores metadata only. Its `icon_file` field contains a PNG base name, never image
bytes or a path outside the repository. An import step should resolve that base name against the owner's local icon
folder. A missing local file must be treated as an import error, not silently replaced.

## Mapping rules

There is one row for every row of `Tools/unreal/data/items.csv`, in the same order. `item_id` and `key` identify the
project item. `manifest_name` preserves the selected reference name. Confidence means:

- `exact`: the normalized project key and manifest name match.
- `close`: the noun, use, or material matches, but a qualifier differs or is absent.
- `guess`: the candidate is usable for a prototype but could misrepresent the item.
- `none`: no file should be imported; `icon_file` is empty.

All 30 non-cube selections exist in the owner's local folder, are 32×32 PNGs, and have manifest status `extraído`.
During this audit, `items.csv` changed from 30 to 90 rows and gained 60 cube rows. Those rows are included in the
mapping in the new source order, but remain `none` because the request describes only 16 future cubes and no
owner-approved assignment exists for the 60 element-by-tier keys now present.

| Confidence | Count |
| --- | ---: |
| exact | 8 |
| close | 18 |
| guess | 4 |
| none | 60 |
| **Total** | **90** |

## Items without a good match

These four `guess` rows need an owner decision before production use:

| Project item | Candidate | Why it is weak |
| --- | --- | --- |
| OranBerry | `02677_blueberry.png` (`blueberry`) | The manifest has no Oran Berry. |
| TestRelic | `07383_relic_sword.png` (`relic sword`) | It is visibly weapon-specific for a generic key item. |
| FairyDust | `09633_dust_of_arthei.png` (`dust of arthei`) | The material is dust, but nothing in the name indicates fairy. |
| FrostHair | `04843_giant_ape_s_hair.png` (`giant ape's hair`) | The material is hair, but nothing in the name indicates frost. |

The closest non-exact mappings should also be reviewed in context. In particular, `Ether` uses a mana-potion icon,
and `SmallBackpack` and `LargeBackpack` are distinguished by theme rather than an explicit size label.

The 60 `none` rows are the Basic, Medium, Ultra, and Mega cube keys for these 15 elements: Normal, Fire, Water,
Grass, Electric, Ice, Fighting, Poison, Ground, Psychic, Bug, Rock, Ghost, Dragon, and Fairy. They are intentionally
unmapped pending resolution of the source mismatch and an owner-approved palette.

## Requested 16-file cube candidate palette

The request calls for 16 future element-by-tier cube items. The current `items.csv` instead contains 60 cube rows
(15 elements × 4 tiers). The following 16 local files remain the requested name-based candidate palette; they are not
assigned in `item_icons.csv`. They are all present, 32×32, and extracted successfully. Assign element and tier only
after resolving whether the intended catalog is 16 or 60 items and viewing the palette in the target UI.

| Candidate slot | Icon file | Manifest name |
| ---: | --- | --- |
| 1 | `07441_ice_cube.png` | ice cube |
| 2 | `07442_ice_cube.png` | ice cube |
| 3 | `07444_ice_cube.png` | ice cube |
| 4 | `07445_ice_cube.png` | ice cube |
| 5 | `11459_game_cube.png` | game cube |
| 6 | `08637_crystal.png` | crystal |
| 7 | `08638_crystal.png` | crystal |
| 8 | `08639_crystal.png` | crystal |
| 9 | `08640_crystal.png` | crystal |
| 10 | `02153_violet_gem.png` | violet gem |
| 11 | `02154_yellow_gem.png` | yellow gem |
| 12 | `02155_green_gem.png` | green gem |
| 13 | `02156_red_gem.png` | red gem |
| 14 | `02158_blue_gem.png` | blue gem |
| 15 | `07290_shard.png` | shard |
| 16 | `10531_midnight_shard.png` | midnight shard |

## Evolution-stone icons for items the project lacks

The reference workbook uses these evolution or enhancement objects for species already present in the project, but
they do not exist in the current `items.csv`. Their local icons are exact name matches and are ready as candidates.

| Candidate item | Icon file | Manifest name |
| --- | --- | --- |
| VenomStone | `11443_venom_stone.png` | Venom Stone |
| ThunderStone | `11444_thunder_stone.png` | Thunder Stone |
| RockStone | `11445_rock_stone.png` | Rock Stone |
| PunchStone | `11446_punch_stone.png` | Punch Stone |
| CocoonStone | `11448_cocoon_stone.png` | Cocoon Stone |
| CrystalStone | `11449_crystal_stone.png` | Crystal Stone |
| DarknessStone | `11450_darkness_stone.png` | Darkness Stone |
| EarthStone | `11451_earth_stone.png` | Earth Stone |
| EnigmaStone | `11452_enigma_stone.png` | Enigma Stone |
| HeartStone | `11453_heart_stone.png` | Heart Stone |
| IceStone | `11454_ice_stone.png` | Ice Stone |
| MetalCoat | `12232_metal_coat.png` | Metal Coat |
| BoostStone | `12618_boost_stone.png` | Boost Stone |

The workbook also uses two-stone evolution requirements. The current `species.csv` has only one `evolve_item` field,
so adding all of these icons does not by itself make those requirements representable.
