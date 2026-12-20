"""Generate a local-space glow sprite, animated blue-green phase and dark wind-driven fog."""
import unreal as u
from pathlib import Path
import runpy

veil = runpy.run_path(str(Path(__file__).with_name('veil.py')))
asset = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
port = veil['port']

def add(cls):
    return lib.create_material_expression(m, cls, 0, 0)

for name in ['Phantom','Wisp','Rift']:
    path='/Game/Forge/'+name
    m=asset.load_asset(path) if asset.does_asset_exist(path) else tools.create_asset(name,'/Game/Forge',u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    if name=='Wisp':
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
    shader=add(u.MaterialExpressionCustom)
    shader.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    nodes=[(add(u.MaterialExpressionWorldPosition),'Pos'),(add(u.MaterialExpressionVertexColor),'Tint'),(add(u.MaterialExpressionTime),'T')]
    if name=='Phantom':
        nodes.append((add(u.MaterialExpressionPixelNormalWS),'N'))
        nodes.append((add(u.MaterialExpressionCameraVectorWS),'Eye'))
        code="""
float rim=pow(1.-saturate(abs(dot(N,Eye))),2.3);
float lit=saturate(dot(N,normalize(float3(-.7,.31,.75))));
float v=f.mist((Pos.xy+Pos.z*float2(.58,.41))*.029-float2(0,T*.68));
float haze=f.mist(float2(Pos.x+Pos.y,Pos.z)*float2(.022,.009)-float2(.11,.54)*T);
float metal=dot(Tint,float3(.23,.54,.23));
float3 hue=float3(.017,.396,.354);
return hue*(.04+.31*v+(.53+v)*lit*(metal+.18)+.41*metal) +float3(.12,.76,.78)*pow(rim,1.6)*(.38+1.14*haze)+float3(.017,.48,.33)*smoothstep(.44,.83,haze)*.75;
"""
    elif name=='Wisp':
        nodes.append((add(u.MaterialExpressionTextureCoordinate),'UV'))
        code="""
float2 uv=UV*2.-1.;
float v=f.mist(uv*2.+float2(.15,-.8)*T+Pos.yz*.007);
float s=f.mist(uv*float2(4.,2.2)+v*3.+float2(0.,T*1.35)+Pos.xy*.018);
float d=saturate(1.-length(uv)*(.82+.46*s));
return Tint*pow(d,2.2)*(.22+smoothstep(.25,.71,s)*1.05)*(.63+v);
"""
    else:
        code="""
float2 uv=Pos.xy*.034;
float v=f.mist(uv*.45+float2(.05,.025)*T);
float fume=f.grain(uv*2.+v+.08*T);
float core=smoothstep(.32,.665,v+.17*fume);
float patches=smoothstep(.26,.69,f.grain(uv*.078+float2(6.7,-3.2)));
return lerp(float3(.004,.016,.021),float3(.094,.63,.492)*(.46+fume),pow(core,1.55)*(.26+.74*patches))*(.94+.06*Tint.g);
"""
    shader.set_editor_property('inputs',[port(n) for node,n in nodes])
    for node,n in nodes:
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
"""+code)
    assert lib.connect_material_property(shader,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.layout_material_expressions(m)
    lib.recompile_material(m)
    asset.save_loaded_asset(m)
