import unreal as u
asset=u.EditorAssetLibrary
if not asset.does_asset_exist('/Game/Forge/Caldera'):
    scene=u.get_editor_subsystem(u.LevelEditorSubsystem)
    u.log('LEVEL CREATED: '+str(scene.new_level('/Game/Forge/Caldera')))
lib=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
for name in ['Hide','Hit','Frost']:
    path='/Game/Forge/'+name
    m=asset.load_asset(path) if asset.does_asset_exist(path) else tools.create_asset(name,'/Game/Forge',u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('tangent_space_normal',False)
    def add(cls):
        return lib.create_material_expression(m,cls,0,0)
    color=add(u.MaterialExpressionVertexColor)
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
float scratch=1.-smoothstep(.01,.066,abs(.50-f.grain(uv*float2(2.,29.)+b*.42)));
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
    shader.set_editor_property('code',code.replace('GAIN','2.0' if name=='Weather' else '.74'))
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
    result=math(u.MaterialExpressionMultiply,color,tone)
    lib.connect_material_property(result,'',p.MP_BASE_COLOR)
    lib.connect_material_property(normals,'',p.MP_NORMAL)
    lib.connect_material_property(scalar(.13 if name=='Weather' else .39),'',p.MP_METALLIC)
    rough=math(u.MaterialExpressionSubtract,scalar(.86 if name=='Weather' else .77),math(u.MaterialExpressionMultiply,tone,scalar(.295)))
    lib.connect_material_property(rough,'',p.MP_ROUGHNESS)
    fresnel=add(u.MaterialExpressionFresnel)
    fresnel.set_editor_property('exponent',3.7)
    fresnel.set_editor_property('base_reflect_fraction',.018)
    rim=add(u.MaterialExpressionConstant3Vector)
    hue={'Hide':(.037,.083,.102),'Hit':(1.6,1.49,1.23),'Frost':(.055,.72,1.6)}
    rim.set_editor_property('constant',u.LinearColor(*hue[name],1.))
    add_light=math(u.MaterialExpressionMultiply,result,scalar(.28 if name=='Hide' else .68))
    edge=math(u.MaterialExpressionMultiply,rim,fresnel)
    lib.connect_material_property(math(u.MaterialExpressionAdd,add_light,edge),'',p.MP_EMISSIVE_COLOR)
    lib.layout_material_expressions(m)
    lib.recompile_material(m)
    asset.save_loaded_asset(m)
    u.log('SAVED: '+name)
