"""Use the supplied MetaHuman locomotion as the source for the project's body skeleton."""
import unreal

body = unreal.load_asset("/Game/MetaHumans/lena/Body/SKM_lena_BodyMesh")
if not body:
    raise RuntimeError("Assemble Lena first")
for name, sequence in [
    ("Idle", "Stand_Idle_Loop"),
    ("Walk", "Walk_Loop_F"),
    ("Run", "Run_Loop_F"),
]:
    if not unreal.RusMotionLibrary.make_body_motion("AS_MH_Neutral_" + sequence, name, body):
        raise RuntimeError("Cannot bind " + name)
    unreal.log("RUS_MOTION saved " + name)
