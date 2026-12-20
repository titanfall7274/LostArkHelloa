import unreal as u
asset=u.EditorAssetLibrary
lib=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
path='/Game/Forge/Veil'
m=asset.load_asset(path) if asset.does_asset_exist(path) else tools.create_asset('Veil','/Game/Forge',u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('two_sided',True)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
def add(cls):
    return lib.create_material_expression(m,cls,0,0)
color=add(u.MaterialExpressionVertexColor)
pos=add(u.MaterialExpressionWorldPosition)
time=add(u.MaterialExpressionTime)
shader=add(u.MaterialExpressionCustom)
shader.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
def port(n):
    item=u.CustomInput()
    item.set_editor_property('input_name',n)
    return item
shader.set_editor_property('inputs',[port('Pos'),port('Tint'),port('T')])
for node,n in [(pos,'Pos'),(color,'Tint'),(time,'T')]:
    assert lib.connect_material_expressions(node,'',shader,n)
shader.set_editor_property('code',"""
struct Field {
float h(float2 p){
 float3 q=frac(p.xyx*.1031);
 q+=dot(q,q.yzx+33.33);
 return frac((q.x+q.y)*q.z);
}
float grain(float2 p){
 float2 i=floor(p),f=frac(p);f=f*f*(3.-2.*f);
 return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1.),f.x),f.y);
}
float mist(float2 uv){
 float n=0.,strength=.53;
 for(int i=0;i<5;++i){
   n+=strength*grain(uv);
   uv=mul(float2x2(1.66,1.21,-1.21,1.66),uv)+23.283;
   strength*=.49;
 }
 return n;
}
};
Field f;
float2 uv=(Pos.xy+Pos.z*1.16)*.0039;
float v=f.mist(uv*.74+float2(.079,-.054)*T);
float s=f.mist(uv+float2(-.12,.086)*T+1.97*v);
float clouds=saturate((s-.32)*2.36+.4*(v-.38));
float r=length(Pos.xy)*.01;
float surf=smoothstep(Tint.r*20.-5.,Tint.r*20.+1.6,r);
float ghost=smoothstep(.47,.99,f.grain(uv*.54+v*2.));
float below=step(Pos.z,-90.);
float3 hue=lerp(float3(.064,.098,.123),float3(.042,.139,.14),ghost);
float3 storm=lerp(float3(.044,.086,.143),float3(.139,.219,.248),smoothstep(.25,.78,v));
float wisps=f.mist(uv*float2(1.84,3.89)+float2(.046,.083)*T+v*1.31);
float density=clouds*(.64+.74*wisps);
float alpha=(density+.09+below*.18)*lerp(Tint.g,Tint.b,surf);
return float4(lerp(hue,storm,below)*(.46+1.28*density),saturate(alpha));
""")
for rgb in [True,False]:
    node=add(u.MaterialExpressionComponentMask)
    for ch in 'rgba':
        node.set_editor_property(ch,rgb if ch!='a' else not rgb)
    lib.connect_material_expressions(shader,'',node,'')
    lib.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR if rgb else u.MaterialProperty.MP_OPACITY)
lib.layout_material_expressions(m)
lib.recompile_material(m)
asset.save_loaded_asset(m)
