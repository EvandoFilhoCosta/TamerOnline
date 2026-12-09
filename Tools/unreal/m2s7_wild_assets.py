"""M2 S7 assets: the wild creatures' StateTree (plan A of the wild brain), built by C++ (UPTPartnerStateTreeBuilder).

Idempotent. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s7_wild_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2s7_wild_assets.py"

The tree: schema StateTreeAIComponentSchema; Root -> Idle -> Fight -> Return -> Idle (FPTStateTreeWild*Task).
APTWildAIController runs it (UPTCreatureSettings::WildStateTree); without it, UPTWildBrainComponent (plan B).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

WILD_TREE = "/Game/TamerOnline/AI/ST_PT_Wild"  # = UPTCreatureSettings::WildStateTree (DefaultGame.ini)

eal = unreal.EditorAssetLibrary


def main():
    eal.make_directory("/Game/TamerOnline/AI")
    report = unreal.PTPartnerStateTreeBuilder.build_wild_state_tree(WILD_TREE)
    ok = True
    for line in report.splitlines():
        if line.startswith("ERROR"):
            ok = False
            unreal.log_error(f"[PT] {line}")
        else:
            unreal.log(f"[PT] {line}")
    if ok and not eal.does_asset_exist(WILD_TREE):
        unreal.log_error(f"[PT] {WILD_TREE} is not on disk")
        ok = False
    unreal.log(f"[PT] RESULT: {'OK' if ok else 'FAILED'}")


main()
