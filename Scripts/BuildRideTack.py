"""Generate just the two adjustable tack materials from the field handoff.

War Horse by vinish.dev, CC BY 4.0. The Studio textures, all M_Wet*
materials and any already staged M_Ride* assets are left untouched.
"""
import unreal

folder = '/Game/BBAEBIUS/Generated'
horse = folder + '/Warhorse/Warhorse/Textures/'
assets = unreal.EditorAssetLibrary
lib = unreal.MaterialEditingLibrary
mp = unreal.MaterialProperty
ct = unreal.CustomMaterialOutputType
st = unreal.MaterialSamplerType


def expression(mat, kind, x, y, **attributes):
    obj = lib.create_material_expression(mat, kind, x, y)
    for key, value in attributes.items():
        obj.set_editor_property(key, value)
    return obj


def connect(source, channel, target, socket):
    if not lib.connect_material_expressions(source, channel, target, socket):
        raise RuntimeError('Failed to connect material expression at ' + str(socket))


def output(source, pin):
    if not lib.connect_material_property(source, '', pin):
        raise RuntimeError('Failed to connect material output ' + str(pin))


def calc(mat, formula, sources, kind, pin, y):
    inputs = []
    for name in sources:
        item = unreal.CustomInput()
        item.set_editor_property('input_name', name)
        inputs.append(item)
    obj = expression(mat, unreal.MaterialExpressionCustom, -350, y,
                     inputs=inputs, output_type=kind, code=formula)
    for name, (source, channel) in sources.items():
        connect(source, channel, obj, name)
    output(obj, pin)


parts = [
    ('Harness', 'hide', .55, .03, 'float3(.086,.038,.019)'),
    ('Stirrup', 'plate', .39, .77, 'float3(.27,.23,.19)'),
]
textures = {}
for source in {part[1] for part in parts}:
    for suffix in ('', '_normal'):
        path = horse + source + suffix
        textures[path] = assets.load_asset(path)
        if not textures[path]:
            raise RuntimeError('Missing War Horse texture ' + path)

for key, source, rough, metal, tone in parts:
    name = 'M_Ride' + key
    if assets.does_asset_exist(folder + '/' + name):
        continue
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError('Cannot create ' + name)
    mat.set_editor_property('two_sided', True)
    mat.set_editor_property('used_with_skeletal_mesh',True)
    def sample(path,kind,y):
        tex=textures[path]
        return expression(mat,unreal.MaterialExpressionTextureSample,-890,y,texture=tex,sampler_type=kind)
    tint=sample(horse+source,st.SAMPLERTYPE_COLOR,0)
    bumps=sample(horse+source+'_normal',st.SAMPLERTYPE_NORMAL,340)
    uv=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1200,0)
    bind=expression(mat,unreal.MaterialExpressionPreSkinnedPosition,-1380,820)
    stable=expression(mat,unreal.MaterialExpressionVertexInterpolator,-1050,820)
    connect(bind, '', stable, '')
    wet=expression(mat,unreal.MaterialExpressionScalarParameter,-1140,-245,parameter_name='Wetness',default_value=0.)
    inputs={'D':(tint,'RGB'),'N':(bumps,'RGB'),'Wet':(wet,''),'UV':(uv,''),'P':(stable,'')}
    head='''
        float2 q=P.xy+P.zz*float2(.34,.78);
        float veins=sin(q.x*.164+sin(q.y*.34)+.98*sin(q.y*.17))*sin(q.y*.238);
        float fleck=sin(q.y*.66+sin(q.x*.36))*sin(q.x*.311+.73*sin(q.y*.89));
        float spots=lerp(veins,fleck,.36);
        float damp=saturate(Wet*(1.05+spots*.26+N.y*.21));
        float3 base=D*'''+tone+';'
    special=''
    if key=='Stirrup':
        special='''
            float oxidation=smoothstep(.41,.77,.46*spots+.36*veins+.32*(1.-D.g));
            base=lerp(base*.89,float3(.083,.079,.046),oxidation);
            base*=.83+.18*D.r+.21*spots;
        '''
    calc(mat,head+special+'return base*(1.-.47*damp);',inputs,ct.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
    calc(mat,head+'return lerp(saturate('+str(rough)+'+.087*spots+.13*N.x),.125+.071*fleck+.084*abs(N.y),damp);',
         inputs,ct.CMOT_FLOAT1,mp.MP_ROUGHNESS,360)
    calc(mat,head+'''
        float2 seed=UV*float2(158.,197.);
        float2 xy=frac(seed)-.5;
        float bead=(1.-smoothstep(.04,.128,length(xy)))*Wet;
        float groove=sin(UV.y*2548.+sin(59.*UV.x)*11.)*.045*(1.+damp);
        return normalize(float3(N.xy*(.86-.23*damp)+xy*bead*4.+float2(groove,0),max(.45,N.z)));
    ''',inputs,ct.CMOT_FLOAT3,mp.MP_NORMAL,680)
    value=expression(mat,unreal.MaterialExpressionConstant,-500,1080,r=metal)
    output(value, mp.MP_METALLIC)
    adjust=expression(mat,unreal.MaterialExpressionScalarParameter,-1220,1370,parameter_name='Shortening',default_value=0.)
    motion={'Amount':(adjust,'')}
    wpo='return float3(0,0,Amount);'
    if key=='Harness':
        # The measured strap UV islands sit above v=.998. Do not shorten
        # the belly girth that crosses the same region in bind space.
        motion.update({'BindPos':(bind,''),'MapCoord':(uv,'')})
        wpo="""
            float strap=step(35.6,abs(BindPos.x))*step(abs(BindPos.y),5.01)
                        *step(MapCoord.x,.125)*step(.99,MapCoord.y);
            return float3(0,0,Amount*strap*saturate((129.-BindPos.z)/29.5));
        """
    calc(mat,wpo,motion,ct.CMOT_FLOAT3,mp.MP_WORLD_POSITION_OFFSET,1240)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError('Failed to save ' + name)
    unreal.log('ARENA_BAKE ' + name)
