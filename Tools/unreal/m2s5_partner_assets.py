"""M2 S5 assets: the partner's StateTree (plan A of the follow), built by C++ (UPTPartnerStateTreeBuilder).

Idempotent. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s5_partner_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2s5_partner_assets.py"

The tree: schema StateTreeAIComponentSchema; Root -> Follow (FPTStateTreeFollowOwnerTask). APTPartnerAIController runs
it (UPTCreatureSettings::PartnerStateTree); without it, the plan-B follow component runs the same logic.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

PARTNER_TREE = "/Game/TamerOnline/AI/ST_PT_Partner"  # = UPTCreatureSettings::PartnerStateTree (DefaultGame.ini)

eal = unreal.EditorAssetLibrary


def main():
    eal.make_directory("/Game/TamerOnline/AI")
    report = unreal.PTPartnerStateTreeBuilder.build_partner_state_tree(PARTNER_TREE)
    ok = True
    for line in report.splitlines():
        if line.startswith("ERROR"):
            ok = False
            unreal.log_error(f"[PT] {line}")
        else:
            unreal.log(f"[PT] {line}")
    if ok and not eal.does_asset_exist(PARTNER_TREE):
        unreal.log_error(f"[PT] {PARTNER_TREE} is not on disk")
        ok = False
    unreal.log(f"[PT] RESULT: {'OK' if ok else 'FAILED'}")


main()
