import unreal as u
asset=u.EditorAssetLibrary
import os
task=u.AssetImportTask()
task.filename=os.path.abspath(os.path.join(os.path.dirname(__file__),'..','Models','Arena.png'))
task.destination_path='/Game/Forge'
task.destination_name='Arena'
task.automated=True
task.replace_existing=True
task.save=True
if not asset.does_asset_exist('/Game/Forge/Arena'):
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
arena=asset.load_asset('/Game/Forge/Arena')
assert arena
lib=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
for name in ['Pavement']:
    path='/Game/Forge/'+name
    m=asset.load_asset(path) if asset.does_asset_exist(path) else tools.create_asset(name,'/Game/Forge',u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('tangent_space_normal',False)
    def add(cls):
        return lib.create_material_expression(m,cls,0,0)
    color=add(u.MaterialExpressionTextureSample)
    color.set_editor_property('texture',arena)
    pos=add(u.MaterialExpressionWorldPosition)
    normal=add(u.MaterialExpressionVertexNormalWS)
    # Use interpolated normals via the vertex interpolator for per-pixel relief.
    interp=add(u.MaterialExpressionVertexInterpolator)
    lib.connect_material_expressions(normal,'',interp,'')
    shader=add(u.MaterialExpressionCustom)
    shader.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
    def port(n):
        item=u.CustomInput()
        item.set_editor_property('input_name',n)
        return item
    shader.set_editor_property('inputs',[port('Pos'),port('Base'),port('Nrm')])
    for node,n in [(pos,'Pos'),(color,'Base'),(interp,'Nrm')]:
        assert lib.connect_material_expressions(node,'',shader,n)
    code="""struct Field {
float h(float2 p){
 float3 q=frac(p.xyx*.1031);
 q+=dot(q,q.yzx+33.33);
 return frac((q.x+q.y)*q.z);
}
float grain(float2 p){
 float2 i=floor(p),f=frac(p);f=f*f*(3.-2.*f);
 return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1.),f.x),f.y);
}
};
Field f;
float2 uv=(Pos.xy+Pos.z*float2(.583,.827))*.026;
float a=f.grain(uv*.22);
float b=f.grain(uv+1.8*a);
float c=f.grain(uv*3.7+b*.8);
float d=f.grain(uv*12.1+c*.55);
float grit=f.grain(uv*30.);
float scratch=1.-smoothstep(.01,.044,abs(.50-f.grain(uv*float2(2.,29.)+b*.42)));
float fracture=1.-smoothstep(.0,.028,abs(.54-b*.76-c*.17-d*.07));
float height=.38*b+.22*c+.095*d+.024*grit-.105*fracture-.025*scratch;
float3 n=normalize(Nrm);
float3 dx=ddx(Pos),dy=ddy(Pos);
float3 r1=cross(dy,n),r2=cross(n,dx);
float det=dot(dx,r1);
float3 grad=(ddx(height)*r1+ddy(height)*r2)*sign(det)/max(.0001,abs(det));
float3 adjusted=normalize(n-grad*GAIN);
float tone=clamp(.62+.67*(a-.5)+.55*(b-.5)+.34*(c-.5)+.32*(d-.5)+.26*(grit-.5)-.36*fracture+.14*scratch,.08,1.25);
return float4(adjusted,tone);
"""
    shader.set_editor_property('code',code.replace('GAIN','1.05'))
    def mask(rgb):
        node=add(u.MaterialExpressionComponentMask)
        for ch in 'rgba':
            node.set_editor_property(ch,rgb if ch!='a' else not rgb)
        lib.connect_material_expressions(shader,'',node,'')
        return node
    normals=mask(True)
    tone=mask(False)
    def scalar(val):
        n=add(u.MaterialExpressionConstant)
        n.set_editor_property('r',val)
        return n
    def math(cls,a,b):
        n=add(cls)
        lib.connect_material_expressions(a,'',n,'A')
        lib.connect_material_expressions(b,'',n,'B')
        return n
    p=u.MaterialProperty
    # Compress chalky flecks and pool moisture in the lower areas of stone.
    rock=add(u.MaterialExpressionCustom)
    rock.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    rock.set_editor_property('inputs',[port('Base'),port('Tone'),port('Slate'),port('Pos')])
    assert lib.connect_material_expressions(color,'',rock,'Base')
    assert lib.connect_material_expressions(tone,'',rock,'Tone')
    assert lib.connect_material_expressions(add(u.MaterialExpressionVertexColor),'',rock,'Slate')
    assert lib.connect_material_expressions(pos,'',rock,'Pos')
    rock.set_editor_property('code',"""
float l=dot(Base,float3(.21,.72,.07));
float r=length(Pos.xy);
float disc=1.-smoothstep(500.,529.,r);
// The engraved metal centre retains the relief of the source map. Derive
// bare slate from the field so a painted crack cannot cross a stone joint.
float3 mineral=lerp(float3(.067,.075,.083),float3(.176,.189,.194),Tone);
float3 bed=min(.13,l)*float3(.24,.26,.26)+min(Base,.11)*.17;
float3 slate=(mineral+bed)*(.5+2.93*Slate);
float3 relief=Base*float3(1.52,1.48,1.42)/(1.+.87*l);
return lerp(slate,relief,disc)*(.49+.78*Tone);
""")
    result=rock
    lib.connect_material_property(result,'',p.MP_BASE_COLOR)
    lib.connect_material_property(normals,'',p.MP_NORMAL)
    lib.connect_material_property(scalar(.13 if name=='Weather' else .16),'',p.MP_METALLIC)
    rough=math(u.MaterialExpressionAdd,scalar(.26),math(u.MaterialExpressionMultiply,tone,scalar(.39)))
    lib.connect_material_property(rough,'',p.MP_ROUGHNESS)
    # Cool reflected light follows sunken bevels. The Rift below is visible
    # only through real openings in the masonry.
    cracks=add(u.MaterialExpressionCustom)
    cracks.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    cracks.set_editor_property('inputs',[port('Pos'),port('Rock')])
    assert lib.connect_material_expressions(pos,'',cracks,'Pos')
    assert lib.connect_material_expressions(result,'',cracks,'Rock')
    cracks.set_editor_property('code',code.split('float2 uv=')[0]+"""
float2 q=Pos.xy*.00265;
float coarse=f.grain(q+float2(6.7,-3.2));
float frost=f.grain(q*5.+coarse);
float edge=smoothstep(2.9,10.8,-Pos.z);
float pool=smoothstep(.23,.83,coarse+.19*frost);
return Rock*float3(.137,.172,.20)+edge*pool*float3(.004,.176,.153)*(.46+.74*frost);
""")
    lib.connect_material_property(cracks,'',p.MP_EMISSIVE_COLOR)
    lib.layout_material_expressions(m)
    lib.recompile_material(m)
    asset.save_loaded_asset(m)
    u.log('SAVED: '+name)
