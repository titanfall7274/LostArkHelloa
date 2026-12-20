"""Run through UE's Python commandlet. Assets are private to the boss."""
import unreal as u
import os

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
prop = u.MaterialProperty
types = u.CustomMaterialOutputType


def start(name, unlit=False, blend=None):
    global mat
    path = '/Game/Forge/' + name
    mat = (assets.load_asset(path) if assets.does_asset_exist(path) else
           tools.create_asset(name, '/Game/Forge', u.Material, u.MaterialFactoryNew()))
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided', True)
    mat.set_editor_property('tangent_space_normal', False)
    if unlit:
        mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    if blend is not None:
        mat.set_editor_property('blend_mode', blend)


def finish():
    lib.layout_material_expressions(mat)
    lib.recompile_material(mat)
    assets.save_loaded_asset(mat)
    u.log('VALTAN MATERIAL ' + mat.get_name())


def node(cls, **fields):
    n = lib.create_material_expression(mat, cls, 0, 0)
    for key, val in fields.items():
        n.set_editor_property(key, val)
    return n


def program(code, kind=types.CMOT_FLOAT3, **fields):
    inputs = []
    for name in fields:
        port = u.CustomInput()
        port.set_editor_property('input_name', name)
        inputs.append(port)
    n = node(u.MaterialExpressionCustom, inputs=inputs, output_type=kind, code=code)
    for name, val in fields.items():
        assert lib.connect_material_expressions(val, '', n, name)
    return n


def assign(n, dest):
    assert lib.connect_material_property(n, '', dest)


def coords():
    return dict(ST=node(u.MaterialExpressionTextureCoordinate, coordinate_index=0),
                ZM=node(u.MaterialExpressionTextureCoordinate, coordinate_index=1))


noise = """
struct GrainField {
    float hash(float2 p){
        float3 q=frac(p.xyx*.1031);
        q+=dot(q,q.yzx+33.33);
        return frac((q.x+q.y)*q.z);
    }
    float n(float2 p){
        float2 i=floor(p),f=frac(p);
        f=f*f*(3.-2.*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
    }
    float layer(float2 p) {
        float v=.56*n(p);
        p=mul(float2x2(1.63,1.23,-1.23,1.63),p);
        v+=.27*n(p+.22);
        return v+.13*n(p*2.13)+.06*n(p*4.47);
    }
};
GrainField g;
"""

# ST and ZM.x are the coordinates of the unposed sculpt in metres.
# ZM.y identifies flesh, horn, hide, steel or brass, independent of colour and AO.
relief = noise + """
float3 p=float3(ST,ZM.x);
float2 a=p.xy+float2(.683,-1.34)*p.z;
float2 b=p.yz+float2(.81,.37)*p.x;
float hard=smoothstep(.54,.67,ZM.y);
float large=.65*g.layer(a*2.4)+.35*g.layer(b*2.8);
float mid=g.layer(b*10.3+1.6*large);
float2 xy=(a+1.73*b)*.51;
float fine=g.n(xy*61.)-.5;
float mask=1.-smoothstep(.012,.066,fwidth(xy.x)+fwidth(xy.y));
float score=abs(g.n(float2(a.x*5.3+a.y*7.3,a.y*97.2)+.73*mid)-.53);
float cut=(1.-smoothstep(.018,.068,score))*smoothstep(.44,.73,mid)*mask;
float pit=smoothstep(.56,.74,mid+.15*fine*mask);
float veins=(1.-smoothstep(.0,.047,abs(.483-mid*.71-large*.29)))*smoothstep(.36,.57,large);
float etch=lerp(.24*veins+.23*pit,.29*cut+.36*pit,hard);
float height=.44*mid+.16*large+.107*fine*mask-etch*.53;
return float4(height,large,mid,lerp(veins,cut,hard)*.69+pit*.57);
"""
spirit_only = os.getenv('BALTAN_SPIRIT_ONLY') == '1'
for name, glow in [('ValtanSpirit','float3(.023,.31,.255)'),
                   ('ValtanAlloy','float3(.024,.068,.072)'),
                   ('ValtanWound','float3(1.77,1.57,1.28)'),
                   ('ValtanCounter','float3(.066,.82,2.24)')]:
    if spirit_only and name!='ValtanSpirit':
        continue
    start(name)
    uv = coords()
    kind = uv['ZM']
    tex = program(relief, types.CMOT_FLOAT4, **uv)
    normal = node(u.MaterialExpressionVertexInterpolator)
    assert lib.connect_material_expressions(node(u.MaterialExpressionVertexNormalWS),'',normal,'')
    pos = node(u.MaterialExpressionWorldPosition)
    eye = node(u.MaterialExpressionCameraVectorWS)
    base = node(u.MaterialExpressionVertexColor)
    nrm = program("""
float3 n=normalize(Nrm);
float3 dx=ddx(Pos),dy=ddy(Pos);
float3 du=cross(dy,n),dv=cross(n,dx);
float det=dot(dx,du);
float3 slope=(ddx(Tex.x)*du+ddy(Tex.x)*dv)*sign(det)/max(.001,abs(det));
return normalize(n-clamp(slope,-.45,.45)*lerp(.87,1.32,smoothstep(.52,.68,ZM.y)));
""", Nrm=normal, Pos=pos, Tex=tex, ZM=kind)
    albedo = program("""
float m=ZM.y;
float armor=smoothstep(.54,.68,m);
float skin=1.-smoothstep(.08,.16,m);
float brass=smoothstep(.86,.92,m);
float3 tint=Base*lerp(float3(1.02,.97,.94),float3(1.24,1.31,1.36),armor);
tint=lerp(tint,dot(tint,float3(.32,.55,.13))*float3(1.16,1.,.78),brass*.55);
tint*=1.+(Tex.y-.5)*1.04+(Tex.z-.49)*.94;
tint*=lerp(1.,float3(.69,.79,.83),smoothstep(.26,.68,Tex.w)*armor);
tint*=lerp(1.,float3(.74,.54,.62),skin*Tex.w);
float bevel=armor*pow(1.-saturate(abs(dot(Nrm,Eye))),3.);
return max(.003,tint+armor*.052*saturate(Tex.w)+bevel*.047);
""", ZM=kind, Tex=tex, Base=base, Nrm=nrm, Eye=eye)
    if name=='ValtanSpirit':
        albedo = program("""
float3 cold=Alb*float3(.47,.93,.89)+float3(.005,.028,.029);
return lerp(cold,Alb*float3(.61,.82,.83),smoothstep(.54,.73,ZM.y));
""", Alb=albedo, ZM=kind)
    assign(albedo,prop.MP_BASE_COLOR)
    assign(nrm,prop.MP_NORMAL)
    assign(program("return .025+.72*smoothstep(.54,.71,ZM.y);",types.CMOT_FLOAT1,ZM=kind),prop.MP_METALLIC)
    assign(program("""
float m=ZM.y;
float r=.53+.147*smoothstep(.12,.43,m)-.32*smoothstep(.54,.79,m);
return clamp(r+.39*(Tex.y-.49)+.22*Tex.w-.087*Tex.z,.22,.83);
""",types.CMOT_FLOAT1,ZM=kind,Tex=tex),prop.MP_ROUGHNESS)
    assign(program("""
float3 n=normalize(Nrm);
float3 light=normalize(float3(.64,-.42,.76));
float grazing=1.-saturate(abs(dot(Eye,n)));
float metal=smoothstep(.54,.73,ZM.y);
float sky=smoothstep(-.17,.83,dot(reflect(-Eye,n),light));
float lit=saturate(.3+.72*n.z-.23*n.y);
float3 sheen=float3(.57,.78,.89)*metal*(.013+.17*pow(sky,3.))*lit;
float3 rim=EDGE*pow(grazing,2.61)*(.39+lit*1.24);
float3 bounce=Alb*(.13+lit*.17)+float3(.008,.016,.021)*(.35+lit);
return .54*bounce+rim+.55*sheen;
""".replace('EDGE',glow), Alb=albedo, ZM=kind, Nrm=nrm, Eye=eye),prop.MP_EMISSIVE_COLOR)
    finish()

if not spirit_only:
    start('ValtanEmber',True)
    assign(program(noise+"""
    float2 p=ST+ZM.x*float2(.765,.342);
    float x=g.layer(p*4.4);
    float ridge=g.n(p*26.5+.55*x);
    // Preserve the painted value of the cutting edge, horn tips and pupils.
    if (ZM.y>.5) return Tint*(.57+.21*x+.17*ridge);
    float pulse=.94+.10*sin(T*3.3+p.x*2.35);
    float3 chroma=lerp(float3(.026,.53,.41),float3(.25,1.,.78),smoothstep(.3,.79,x+.18*ridge));
    return (.69+.96*smoothstep(.60,.87,x+ridge*.16))*chroma*pulse*(.8+3.85*Tint.r+1.3*Tint.g);
    """,Tint=node(u.MaterialExpressionVertexColor),T=node(u.MaterialExpressionTime),**coords()),prop.MP_EMISSIVE_COLOR)
    finish()

    for haze in [False, True]:
        start('ValtanMist' if haze else 'ValtanFlame',True,
              u.BlendMode.BLEND_TRANSLUCENT if haze else u.BlendMode.BLEND_ADDITIVE)
        # Sprite coordinates, strength and phase come from the animation clock.
        opacity = program(noise+"""
    float2 p=ST*2.-1.;
    float2 uv=p*float2(1.87,1.34)+float2(-.17,ZM.y*.72);
    float billow=g.layer(uv+g.layer(uv*.89+9.));
    float wisps=g.layer(uv*2.71+billow*3.);
    float envelope=saturate(1.-dot(p,p));
    float smoke=smoothstep(.22,.8,billow*.66+wisps*.44);
    return ZM.x*envelope*envelope*(.085+smoke*smoke*1.63);
    """,types.CMOT_FLOAT1,**coords())
        tint = node(u.MaterialExpressionVertexColor)
        assign(tint if haze else program('return Tint*2.25;', Tint=tint),prop.MP_EMISSIVE_COLOR)
        assign(opacity,prop.MP_OPACITY)
        finish()
