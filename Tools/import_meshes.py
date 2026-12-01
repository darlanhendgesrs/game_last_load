from pathlib import Path
import unreal

mesh_dir = Path(__file__).resolve().parents[1] / "SourceAssets" / "Meshes"
destination = "/Game/UltimaCarga/Meshes"
sources = sorted(mesh_dir.glob("*.fbx"))
if not sources:
    raise RuntimeError(f"Nenhum FBX encontrado em {mesh_dir}")

tasks = []
for source in sources:
    if unreal.EditorAssetLibrary.does_asset_exist(f"{destination}/{source.stem}"):
        continue
    task = unreal.AssetImportTask()
    for key, value in {
        "filename": str(source), "destination_path": destination,
        "automated": True, "save": True, "replace_existing": False,
    }.items():
        task.set_editor_property(key, value)
    tasks.append(task)

if tasks:
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    unreal.EditorAssetLibrary.save_directory(destination)

missing = [f.stem for f in sources
           if not unreal.EditorAssetLibrary.does_asset_exist(f"{destination}/{f.stem}")]
if missing:
    raise RuntimeError(f"Falha ao importar: {', '.join(missing)}")
unreal.log("Ultima Carga: malhas prontas. Pressione Play.")
