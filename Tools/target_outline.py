"""Build the visible boss silhouette in the post-tonemap pass."""
import unreal as u

assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
path = '/Game/Forge/TargetOutline'
mat = (assets.load_asset(path) if assets.does_asset_exist(path) else
       u.AssetToolsHelpers.get_asset_tools().create_asset(
           'TargetOutline', '/Game/Forge', u.Material, u.MaterialFactoryNew()))
lib.delete_all_material_expressions(mat)
mat.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
shader = lib.create_material_expression(mat, u.MaterialExpressionCustom, 0, 0)
shader.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
scene = u.SceneTextureId
textures = dict(Image=scene.PPI_POST_PROCESS_INPUT0, Mark=scene.PPI_CUSTOM_STENCIL,
                BossZ=scene.PPI_CUSTOM_DEPTH, WorldZ=scene.PPI_SCENE_DEPTH)
ports = []
for name in textures:
    port = u.CustomInput()
    port.set_editor_property('input_name', name)
    ports.append(port)
shader.set_editor_property('inputs', ports)
for name, index in textures.items():
    node = lib.create_material_expression(mat, u.MaterialExpressionSceneTexture, 0, 0)
    node.set_editor_property('scene_texture_id', index)
    assert lib.connect_material_expressions(node, 'Color', shader, name)
shader.set_editor_property('code', """
// Stencil 2 is the player's depth-only proxy projected from the same camera.
// Restore the original depth before testing for an intervening surface.
if (Mark.r > 1.5) {
    float hidden=smoothstep(6.,24.,BossZ.r/.72-WorldZ.r);
    return Image.rgb+float3(.047,.34,.39)*hidden;
}
if (Mark.r > .5) return Image.rgb;
float2 centerUV = GetDefaultSceneTextureUV(Parameters, PPI_CustomDepth);
float2 stepUV = GetSceneTextureViewSize(PPI_CustomDepth).zw * max(1.,View.ViewSizeAndInvSize.y/720.);
static const float2 dirs[8] = {float2(1,0),float2(-1,0),float2(0,1),float2(0,-1),
    float2(.707,.707),float2(-.707,.707),float2(.707,-.707),float2(-.707,-.707)};
// Weight the taps by distance. A single subpixel piece of hair cannot
// produce the same intensity as a long, continuous edge of the blade.
float coverage = 0., hero = 0.;
[unroll] for (int i=0;i<16;++i) {
    float dist = i<8 ? 2.1 : (i<12 ? 1. : 3.25);
    float2 loc = ClampSceneTextureUV(centerUV + dirs[i%8]*stepUV*dist,PPI_CustomDepth);
    float mark = SceneTextureLookup(loc,PPI_CustomStencil,false).r;
    if(mark>1.5){
        float depth=SceneTextureLookup(loc,PPI_CustomDepth,false).r/.72;
        float behind=smoothstep(6.,24.,depth-SceneTextureLookup(loc,PPI_SceneDepth,false).r);
        hero+=lerp(.027,.16,behind);
    } else if (mark>.5) {
        float z = SceneTextureLookup(loc,PPI_CustomDepth,false).r;
        float surface = SceneTextureLookup(loc,PPI_SceneDepth,false).r;
        if (z <= surface + 2. && z <= WorldZ.r + 22.) coverage += i<8 ? .22 : (i<12 ? .34 : .14);
    }
}
return lerp(Image.rgb,float3(.64,.084,.116),.77*saturate(coverage))
       +float3(.11,.58,.7)*saturate(hero);
""")
assert lib.connect_material_property(shader, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
lib.layout_material_expressions(mat)
lib.recompile_material(mat)
assert assets.save_loaded_asset(mat, False)
u.log('SAVED: TargetOutline')
