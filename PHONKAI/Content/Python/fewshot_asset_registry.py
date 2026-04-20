# PHONK AI — Few-Shot #2 — Asset Registry + orphan detection (UE 5.7).
import unreal

ar = unreal.AssetRegistryHelpers.get_asset_registry()
# Query all /Game assets; recursive_classes=True matches subclasses.
filt = unreal.ARFilter(package_paths=['/Game'], recursive_paths=True)
assets = ar.get_assets(filt)

unreferenced = []
for a in assets:
    pkg = str(a.package_name)
    referencers = ar.get_referencers(a.package_name,
        unreal.AssetRegistryDependencyOptions(
            include_soft_package_references=True,
            include_hard_package_references=True))
    if not referencers:
        unreferenced.append(pkg)

unreal.log(f'[PHONK] orphan asset candidates: {len(unreferenced)}')
for p in unreferenced[:50]:
    unreal.log(f'  {p}')
