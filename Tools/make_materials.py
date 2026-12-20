"""Run via UnrealEditor-Cmd -run=pythonscript. No external content required."""
import unreal as u

tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
for name, mode in [('Basalt', 'lit'), ('Ember', 'glow'), ('Heat', 'alpha')]:
    if u.EditorAssetLibrary.does_asset_exist('/Game/Forge/' + name):
        continue
    m = tools.create_asset(name, '/Game/Forge', u.Material, u.MaterialFactoryNew())
    m.set_editor_property('two_sided', True)
    def add(cls, x, y):
        return lib.create_material_expression(m, cls, x, y)
    def scalar(n, x, y):
        node = add(u.MaterialExpressionConstant, x, y)
        node.set_editor_property('r', n)
        return node
    color = add(u.MaterialExpressionVertexColor, -750, 0)
    prop = u.MaterialProperty
    if mode == 'lit':
        lib.connect_material_property(color, '', prop.MP_BASE_COLOR)
        lib.connect_material_property(scalar(.56,-300,150), '', prop.MP_ROUGHNESS)
        lib.connect_material_property(scalar(.27,-300,230), '', prop.MP_METALLIC)
    else:
        m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
        if mode == 'alpha':
            m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
            lib.connect_material_property(color,'A',prop.MP_OPACITY)
        multiply = add(u.MaterialExpressionMultiply,-300,60)
        lib.connect_material_expressions(color, '', multiply, 'A')
        lib.connect_material_expressions(scalar(4.2 if mode=='glow' else 1.8,-550,160),'', multiply, 'B')
        lib.connect_material_property(multiply, '', prop.MP_EMISSIVE_COLOR)
    lib.layout_material_expressions(m)
    lib.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)
    u.log('CREATED ' + name)
