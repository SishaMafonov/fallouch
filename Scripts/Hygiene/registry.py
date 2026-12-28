"""Export UE4's on-disk package dependencies for the hygiene check."""
import json
import os

import unreal


registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(["/Game"], True)
options = unreal.AssetRegistryDependencyOptions(
    include_soft_package_references=True,
    include_hard_package_references=True,
    include_soft_management_references=True,
    include_hard_management_references=True,
    include_searchable_names=True,
)
graph = {}
for asset in registry.get_assets_by_path("/Game", recursive=True, include_only_on_disk_assets=True):
    name = str(asset.package_name).casefold()
    if name not in graph:
        references = registry.get_dependencies(asset.package_name, options)
        if references is None:
            raise RuntimeError("Unable to read dependencies of " + name)
        graph[name] = [str(ref).casefold() for ref in references]

with open(os.environ["FALLOUCH_REGISTRY_OUTPUT"], "w", encoding="utf-8") as output:
    json.dump(graph, output)
