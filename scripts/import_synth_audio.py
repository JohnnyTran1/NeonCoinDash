"""Imports generated WAV files into /Game/Audio/ as USoundWave assets in UE 5.9."""
import os
import unreal

SRC_DIR = r"E:\Projects\Unreal\NeonCoinDash\AssetsSrc\Audio"
DST_DIR = "/Game/Audio"

def import_audio():
    if not unreal.EditorAssetLibrary.does_directory_exist(DST_DIR):
        unreal.EditorAssetLibrary.make_directory(DST_DIR)
    tasks = []
    for fname in sorted(os.listdir(SRC_DIR)):
        if not fname.lower().endswith(".wav"):
            continue
        task = unreal.AssetImportTask()
        task.filename = os.path.join(SRC_DIR, fname)
        task.destination_path = DST_DIR
        task.destination_name = os.path.splitext(fname)[0]
        task.replace_existing = True
        task.automated = True
        task.save = True
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    unreal.log(f"SYNTH_AUDIO_IMPORTED: {len(tasks)}")

if __name__ == "__main__":
    import_audio()
