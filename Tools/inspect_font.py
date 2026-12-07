# -*- coding: utf-8 -*-
import unreal

for path in unreal.EditorAssetLibrary.list_assets('/Game/Divestan/UI/Fonts', recursive=True, include_folder=False):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    print('[FONT]', path, asset.get_class().get_name(), asset.get_path_name())
    if isinstance(asset, unreal.FontFace):
        for prop in ('loading_policy', 'source_filename', 'hinting', 'layout_method'):
            try:
                print('   ', prop, '=', asset.get_editor_property(prop))
            except Exception as e:
                print('   ', prop, 'ERR', e)

for path in unreal.EditorAssetLibrary.list_assets('/Game/Divestan/Materials', recursive=True, include_folder=False):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    print('[MAT]', path, asset.get_class().get_name())
