# Master materials plus one instance for every material of the old street. Run inside the editor.
import unreal, json
D = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + '.cache/import/'
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); U = unreal
MP = U.MaterialProperty; CT = U.CustomMaterialOutputType; only = ARGS
tex = lambda n: EAL.load_asset('/Game/Tex/' + n) if n else None
def lin(c): return [(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for x in c[:3]]
def new(n):
    p = '/Game/Mat/' + n
    if EAL.does_asset_exist(p): m = EAL.load_asset(p); MEL.delete_all_material_expressions(m); return m
    return AT.create_asset(n, '/Game/Mat', U.Material, U.MaterialFactoryNew())
class B:
    def __init__(s, n): s.m = new(n); s.y = 0; s.name = n
    def e(s, c, **k):
        s.y += 90; x = MEL.create_material_expression(s.m, c, -900, s.y)
        for a, v in k.items(): x.set_editor_property(a, v)
        return x
    def tex(s, n, d):
        t = tex(d); lin_ = not t.get_editor_property('srgb')
        return s.e(U.MaterialExpressionTextureObjectParameter, parameter_name=n, texture=t, sampler_type=U.MaterialSamplerType.SAMPLERTYPE_MASKS if lin_ else U.MaterialSamplerType.SAMPLERTYPE_COLOR)
    def tsam(s, n, d, uv=None):
        t = tex(d); lin_ = not t.get_editor_property('srgb')
        x = s.e(U.MaterialExpressionTextureSampleParameter2D, parameter_name=n, texture=t, sampler_type=U.MaterialSamplerType.SAMPLERTYPE_MASKS if lin_ else U.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if uv: MEL.connect_material_expressions(uv, '', x, 'UVs')
        return x
    def f(s, n, v): return s.e(U.MaterialExpressionScalarParameter, parameter_name=n, default_value=v)
    def c(s, n, v): return s.e(U.MaterialExpressionVectorParameter, parameter_name=n, default_value=U.LinearColor(*v, 1.) if len(v) == 3 else U.LinearColor(*v))
    def custom(s, code, ins, outs, ot=CT.CMOT_FLOAT3):
        x = MEL.create_material_expression(s.m, U.MaterialExpressionCustom, -350, 0); I = []
        for n in ins: q = U.CustomInput(); q.set_editor_property('input_name', n); I.append(q)
        O = []
        for n, t in outs: q = U.CustomOutput(); q.set_editor_property('output_name', n); q.set_editor_property('output_type', t); O.append(q)
        for k, v in dict(code=code, inputs=I, additional_outputs=O, include_file_paths=['/DeadHook/DeadHook.ush'], output_type=ot, description=s.name).items(): x.set_editor_property(k, v)
        for n, v in ins.items():
            a, p = v if isinstance(v, tuple) else (v, '')
            if not MEL.connect_material_expressions(a, p, x, n): raise Exception('%s: cannot connect %s' % (s.name, n))
        return x
    def out(s, x, p, to):
        if not MEL.connect_material_property(x, p, to): raise Exception('%s: cannot connect output %s' % (s.name, p))
    def flat(s, x):  # large-world position down to a plain float3 (the street is small)
        t = s.e(U.MaterialExpressionTruncateLWC); MEL.connect_material_expressions(x, '', t, ''); return t
    def world(s):
        w = s.flat(s.e(U.MaterialExpressionWorldPosition)); dx = s.e(U.MaterialExpressionDDX); dy = s.e(U.MaterialExpressionDDY)
        MEL.connect_material_expressions(w, '', dx, ''); MEL.connect_material_expressions(w, '', dy, '')
        return dict(W=w, DX=dx, DY=dy, N=s.e(U.MaterialExpressionVertexNormalWS), VCol=s.e(U.MaterialExpressionVertexColor), CamDist=s.e(U.MaterialExpressionPixelDepth), T=s.e(U.MaterialExpressionTime))
    def rain(s): return dict(Wet=s.f('Wet', 1.), Rain=s.f('Rain', 1.))
    def done(s, usage=()):
        for u in usage: MEL.set_material_usage(s.m, u)
        MEL.recompile_material(s.m); EAL.save_loaded_asset(s.m, False); return s.m
F1, F3 = CT.CMOT_FLOAT1, CT.CMOT_FLOAT3; US = U.MaterialUsage
SOLID = (US.MATUSAGE_NANITE, US.MATUSAGE_INSTANCED_STATIC_MESHES)
OUTS = [('Rough', F1), ('Metal', F1), ('AO', F1), ('Nrm', F3), ('Mask', F1)]
GIVE = 'Rough = o.Rough; Metal = o.Metal; AO = o.AO; Nrm = o.Normal; Mask = o.Mask; return o.Color;'
def wire(b, x, mask=False):
    b.m.set_editor_property('tangent_space_normal', False)
    b.out(x, '', MP.MP_BASE_COLOR); b.out(x, 'Rough', MP.MP_ROUGHNESS); b.out(x, 'Metal', MP.MP_METALLIC); b.out(x, 'AO', MP.MP_AMBIENT_OCCLUSION); b.out(x, 'Nrm', MP.MP_NORMAL)
    if mask: b.m.set_editor_property('blend_mode', U.BlendMode.BLEND_MASKED); b.out(x, 'Mask', MP.MP_OPACITY_MASK)
def surface(along=False):
    b = B('M_SurfaceAlong' if along else 'M_Surface'); i = dict(TC=b.tex('t_c', 'T_brickRed_c'), TN=b.tex('t_n', 'T_brickRed_n'), TR=b.tex('t_r', 'T_brickRed_r'), TG=b.tex('t_grime', 'T_smudge_c'), **b.world())
    i.update(Scale=b.f('scale', 2.), Tint=b.c('tint', (1, 1, 1)), Desat=b.f('desat', 0.), NormalPower=b.f('normal_power', 1.), RoughMul=b.f('rough_mul', 1.), Metalness=b.f('metal', 0.), Grime=b.f('grime', .6), Expose=b.f('expose', 1.), **b.rain())
    if along:  # laid by the thing itself, so that it goes along when the thing moves; the relief is turned back into the world
        t = b.e(U.MaterialExpressionTransformPosition, transform_source_type=U.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=U.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL); MEL.connect_material_expressions(b.e(U.MaterialExpressionWorldPosition), '', t, ''); w0 = b.flat(t); MEL.connect_material_expressions(w0, '', i['DX'], ''); MEL.connect_material_expressions(w0, '', i['DY'], '')
        ln = b.e(U.MaterialExpressionTransform, transform_source_type=U.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=U.MaterialVectorCoordTransform.TRANSFORM_LOCAL); MEL.connect_material_expressions(b.e(U.MaterialExpressionVertexNormalWS), '', ln, ''); i['W'] = w0; i['N'] = ln
    wire(b, b.custom('FDhOut o = DhSurface(TC, TCSampler, TN, TNSampler, TR, TRSampler, TG, TGSampler, W, DX, DY, N, VCol.rgb, CamDist * .01, T, Scale, Tint.rgb, Desat, NormalPower, RoughMul, Metalness, Grime, Expose, Wet, Rain); ' + GIVE, i, OUTS)); w = b.e(U.MaterialExpressionMultiply); MEL.connect_material_expressions(b.e(U.MaterialExpressionVertexNormalWS), '', w, 'A'); MEL.connect_material_expressions(b.f('push', 0.), '', w, 'B'); b.out(w, '', MP.MP_WORLD_POSITION_OFFSET)
    if along: x = MEL.get_material_property_input_node(b.m, MP.MP_NORMAL); t = b.e(U.MaterialExpressionTransform, transform_source_type=U.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=U.MaterialVectorCoordTransform.TRANSFORM_WORLD); MEL.connect_material_expressions(x, 'Nrm', t, ''); b.out(t, '', MP.MP_NORMAL)
    return b.done(SOLID)
def ground(paint):
    b = B('M_RoadPaint' if paint else 'M_Road'); i = dict(TC=b.tex('t_c', 'T_asphalt_c'), TN=b.tex('t_n', 'T_asphalt_n'), TR=b.tex('t_r', 'T_asphalt_r'), TC2=b.tex('t2_c', 'T_asphaltWorn_c'), TN2=b.tex('t2_n', 'T_asphaltWorn_n'), TG=b.tex('t_grime', 'T_smudge_c'), **b.world())
    i.update(PaintColor=b.c('paint_color', (.52, .49, .39)), **b.rain())
    wire(b, b.custom('FDhOut o = DhGround(TC, TCSampler, TN, TNSampler, TR, TRSampler, TC2, TC2Sampler, TN2, TN2Sampler, TG, TGSampler, W, DX, DY, N, VCol.rgb, CamDist * .01, T, %d., PaintColor.rgb, Wet, Rain); ' % paint + GIVE, i, OUTS), paint); return b.done(SOLID)
def window():
    b = B('M_Window'); TS = U.MaterialPositionTransformSource
    def loc(x): t = b.e(U.MaterialExpressionTransformPosition, transform_source_type=TS.TRANSFORMPOSSOURCE_WORLD, transform_type=TS.TRANSFORMPOSSOURCE_INSTANCE); MEL.connect_material_expressions(x, '', t, ''); return b.flat(t)
    i = dict(TW=b.tex('t_wall', 'T_interior_c'), P=loc(b.e(U.MaterialExpressionWorldPosition)), C=loc(b.e(U.MaterialExpressionCameraPositionWS)), Seed=b.e(U.MaterialExpressionPerInstanceCustomData, const_default_value=.3, data_index=0), Lit=b.e(U.MaterialExpressionPerInstanceCustomData, const_default_value=0., data_index=1), T=b.e(U.MaterialExpressionTime), CamDist=b.e(U.MaterialExpressionPixelDepth), Power=b.f('Power', 1.))
    x = b.custom('return DhWindow(TW, TWSampler, P.xzy * .01, C.xzy * .01, Seed, Lit, T, CamDist * .01, Rough, Base) * Power;', i, [('Rough', F1), ('Base', F3)])
    b.out(x, '', MP.MP_EMISSIVE_COLOR); b.out(x, 'Rough', MP.MP_ROUGHNESS); b.out(x, 'Base', MP.MP_BASE_COLOR); b.out(b.f('Spec', .7), '', MP.MP_SPECULAR); return b.done(SOLID)
def panes():  # old factory glass: small panes in iron bars, some cleaner than others, lit from inside
    b = B('M_Panes'); x = b.custom('''float3 p = W * .01; float u = abs(N.x) > .7 ? p.y : p.x; float2 g = float2(u / .43, p.z / .36), c = floor(g), f = abs(frac(g) - .5); float bar = step(.462, max(f.x, f.y)); float h = frac(sin(dot(c, float2(12.99, 78.23))) * 43758.5), h2 = frac(h * 57.3);
float dirt = lerp(.30, 1., h) * lerp(.55, 1., saturate(frac(p.z * .37) * 1.6)); float lamp = .35 + .65 * exp(-pow(frac(u * .16) - .5, 2.) * 14.); Rough = lerp(.18, .7, bar); Base = lerp(float3(.03, .03, .035), float3(.02, .017, .015), bar); return (1. - bar) * (h2 > .93 ? .06 : 1.) * dirt * lamp * lerp(float3(1., .55, .22), float3(1., .72, .42), h2) * Power;''', dict(W=b.flat(b.e(U.MaterialExpressionWorldPosition)), N=b.e(U.MaterialExpressionVertexNormalWS), Power=b.f('Power', .30)), [('Rough', F1), ('Base', F3)])
    b.out(x, '', MP.MP_EMISSIVE_COLOR); b.out(x, 'Rough', MP.MP_ROUGHNESS); b.out(x, 'Base', MP.MP_BASE_COLOR); return b.done(SOLID)
def std(kind):
    b = B({'solid': 'M_Std', 'mask': 'M_StdMask', 'clear': 'M_StdClear'}[kind]); uv = b.e(U.MaterialExpressionTextureCoordinate)
    c = b.tsam('t_c', 'T_utility_box_02_diff_1k', uv); r = b.tsam('t_r', 'T_utility_box_02_arm_1k', uv); n = b.tsam('t_n', 'T_utility_box_02_nor_gl_1k', uv); mask = b.tsam('t_a', 'T_utility_box_02_diff_1k', uv); vc = b.e(U.MaterialExpressionVertexColor)
    i = dict(Tex=(c, 'RGBA'), Arm=(r, 'RGB'), Nm=(n, 'RGB'), Al=(mask, 'A'), VCol=vc, VA=(vc, 'A'), Albedo=b.c('albedo', (.5, .5, .5)), Opacity=b.f('opacity', 1.), Emit=b.c('emit', (0, 0, 0)), Energy=b.f('energy', 0.), RoughV=b.f('rough', .6), MetalV=b.f('metal', 0.), HasC=b.f('has_c', 0.), HasR=b.f('has_r', 0.), HasN=b.f('has_n', 0.), HasV=b.f('has_v', 0.), WetV=b.f('Wet', 1.))
    x = b.custom('''float3 c = Albedo.rgb * lerp(1., Tex.rgb, HasC) * lerp(1., VCol.rgb, HasV); float3 a = lerp(float3(1, 1, 1), Arm, HasR); Rough = saturate(RoughV * lerp(1., a.g, HasR)); Metal = MetalV * lerp(1., a.b, HasR); AO = lerp(1., a.r, HasR);
c *= lerp(1., .72, WetV * HasC * (1. - Metal)); Rough = lerp(Rough, Rough * .55 + .05, WetV * HasC); float2 q = (Nm.xy * 2. - 1.) * HasN; Nrm = normalize(float3(q.x, -q.y, sqrt(max(.05, 1. - dot(q, q))))); Em = Emit.rgb * Energy; Mask = lerp(1., Al, HasC) * Opacity * lerp(1., VA, HasV); return c;''', i, [('Rough', F1), ('Metal', F1), ('AO', F1), ('Nrm', F3), ('Em', F3), ('Mask', F1)])
    b.out(x, '', MP.MP_BASE_COLOR); b.out(x, 'Rough', MP.MP_ROUGHNESS); b.out(x, 'Metal', MP.MP_METALLIC); b.out(x, 'Nrm', MP.MP_NORMAL); b.out(x, 'Em', MP.MP_EMISSIVE_COLOR)
    if kind != 'clear': b.out(x, 'AO', MP.MP_AMBIENT_OCCLUSION)
    if kind == 'mask': b.m.set_editor_property('blend_mode', U.BlendMode.BLEND_MASKED); b.out(x, 'Mask', MP.MP_OPACITY_MASK)
    if kind == 'clear': b.m.set_editor_property('blend_mode', U.BlendMode.BLEND_TRANSLUCENT); b.m.set_editor_property('translucency_lighting_mode', U.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); b.out(x, 'Mask', MP.MP_OPACITY)
    b.m.set_editor_property('two_sided', kind != 'solid'); return b.done(SOLID if kind != 'clear' else SOLID[1:])
def carpaint():
    b = B('M_CarPaint'); TS = U.MaterialPositionTransformSource
    def loc(x): t = b.e(U.MaterialExpressionTransformPosition, transform_source_type=TS.TRANSFORMPOSSOURCE_WORLD, transform_type=TS.TRANSFORMPOSSOURCE_LOCAL); MEL.connect_material_expressions(x, '', t, ''); return b.flat(t)
    i = dict(P=loc(b.e(U.MaterialExpressionWorldPosition)), N=b.e(U.MaterialExpressionVertexNormalWS), LN=b.e(U.MaterialExpressionTransform, transform_source_type=U.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=U.MaterialVectorCoordTransform.TRANSFORM_LOCAL), TS=b.tex('t_scr', 'T_smudge_c'), CamDist=b.e(U.MaterialExpressionPixelDepth), T=b.e(U.MaterialExpressionTime), Col=b.c('col', (.02, .03, .05)), Col2=(b.c('col2', (0, 0, 0, 0)), 'RGBA'), Doors=(b.c('doors', (0, 1, 99, 99)), 'RGBA'), Shape=(b.c('shape', (.95, .24, .97, .42)), 'RGBA'), Ends=(b.c('ends', (-1, 50, -1.5, 1.4)), 'RGBA'), Dirt=b.f('dirt', .5), Age=b.f('age', .35), Wet=b.f('Wet', 1.))
    MEL.connect_material_expressions(b.e(U.MaterialExpressionVertexNormalWS), '', i['LN'], '')
    x = b.custom('return DhCarPaint(P.xzy * .01, LN.xzy, N, TS, TSSampler, CamDist * .01, T, Col.rgb, Col2, Doors, Shape, Ends, Dirt, Age, Wet, Rough, Metal, Coat, CoatRough, Nrm);', i, [('Rough', F1), ('Metal', F1), ('Coat', F1), ('CoatRough', F1), ('Nrm', F3)])
    b.m.set_editor_property('shading_model', U.MaterialShadingModel.MSM_CLEAR_COAT); b.m.set_editor_property('tangent_space_normal', False)
    b.out(x, '', MP.MP_BASE_COLOR); b.out(x, 'Rough', MP.MP_ROUGHNESS); b.out(x, 'Metal', MP.MP_METALLIC); b.out(x, 'Coat', MP.MP_CUSTOM_DATA0); b.out(x, 'CoatRough', MP.MP_CUSTOM_DATA1); b.out(x, 'Nrm', MP.MP_NORMAL); return b.done(SOLID)
def carpart(kind='solid'):
    b = B({'solid': 'M_CarPart', 'glass': 'M_CarGlass'}[kind]); TS = U.MaterialPositionTransformSource
    t = b.e(U.MaterialExpressionTransformPosition, transform_source_type=TS.TRANSFORMPOSSOURCE_WORLD, transform_type=TS.TRANSFORMPOSSOURCE_LOCAL); MEL.connect_material_expressions(b.e(U.MaterialExpressionWorldPosition), '', t, ''); ln = b.e(U.MaterialExpressionTransform, transform_source_type=U.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=U.MaterialVectorCoordTransform.TRANSFORM_LOCAL); MEL.connect_material_expressions(b.e(U.MaterialExpressionVertexNormalWS), '', ln, '')
    i = dict(P=b.flat(t), LN=ln, TC=b.tex('t_c', 'T_leather_c'), CamDist=b.e(U.MaterialExpressionPixelDepth), T=b.e(U.MaterialExpressionTime), Tint=b.c('tint', (.2, .2, .2)), Uv=b.f('uv', 2.), HasC=b.f('has_c', 0.), RoughV=b.f('rough', .5), MetalV=b.f('metal', 0.), Mottle=b.f('mottle', 0.), Glow=b.c('glow_color', (0, 0, 0)), GlowV=b.f('glow', 0.), OpacityV=b.f('opacity', 1.), Wet=b.f('Wet', 1.))
    x = b.custom('return DhCarPart(P.xzy * .01, LN.xzy, TC, TCSampler, CamDist * .01, T, Tint.rgb, Uv, HasC, RoughV, MetalV, Mottle, Wet, Rough, Metal, Nrm) + 0. * (Em = Glow.rgb * GlowV) + 0. * (Op = OpacityV);', i, [('Rough', F1), ('Metal', F1), ('Nrm', F3), ('Em', F3), ('Op', F1)])
    b.out(x, '', MP.MP_BASE_COLOR); b.out(x, 'Rough', MP.MP_ROUGHNESS); b.out(x, 'Metal', MP.MP_METALLIC); b.out(x, 'Em', MP.MP_EMISSIVE_COLOR); b.m.set_editor_property('two_sided', True)
    if kind == 'glass': b.m.set_editor_property('blend_mode', U.BlendMode.BLEND_TRANSLUCENT); b.m.set_editor_property('translucency_lighting_mode', U.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); b.m.set_editor_property('screen_space_reflections', True); b.out(x, 'Op', MP.MP_OPACITY)
    return b.done(SOLID if kind == 'solid' else ())
def rain():
    b = B('M_Rain'); m = b.m; m.set_editor_property('blend_mode', U.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode', U.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL); m.set_editor_property('two_sided', True)
    uv = [b.e(U.MaterialExpressionTextureCoordinate, coordinate_index=i) for i in range(3)]; cam = b.flat(b.e(U.MaterialExpressionCameraPositionWS)); w = b.flat(b.e(U.MaterialExpressionWorldPosition))
    x = b.custom('float4 r = DhRain(UV0, float4(UV1, UV2), Cam * .01, T, Rain); float3 q = r.xyz * 100.; Fade = all(q > float3(440., -372., -60.)) && all(q < float3(5540., 2400., 440.)) ? 0. : r.w; if (InAt.w > .5) { float3 k = q - InAt.xyz; if (abs(dot(k, InFw.xyz)) < InFw.w && abs(dot(k, InRt.xyz)) < InRt.w && abs(dot(k, cross(InFw.xyz, InRt.xyz))) < InUp) Fade = 0.; } return q - W;'  # none under the garage's own roof
       , dict(UV0=uv[0], UV1=uv[1], UV2=uv[2], Cam=cam, W=w, T=b.e(U.MaterialExpressionTime), Rain=b.f('Rain', 1.), InAt=(b.c('in_at', (0, 0, 0, 0)), 'RGBA'), InFw=(b.c('in_fw', (1, 0, 0, 0)), 'RGBA'), InRt=(b.c('in_rt', (0, 1, 0, 0)), 'RGBA'), InUp=b.f('in_up', 0.)), [('Fade', F1)])
    v = b.e(U.MaterialExpressionVertexInterpolator); MEL.connect_material_expressions(x, 'Fade', v, '')
    o = b.custom('return A * (1. - abs(UV0.x * 2. - 1.)) * smoothstep(0., .3, UV0.y) * smoothstep(1., .6, UV0.y) * Strength;', dict(A=v, UV0=uv[0], Strength=b.f('strength', 1.1)), [], F1)
    b.out(x, '', MP.MP_WORLD_POSITION_OFFSET); b.out(o, '', MP.MP_OPACITY); b.out(b.c('tint', (.9, .93, 1.)), '', MP.MP_BASE_COLOR); b.out(b.f('rough', 1.), '', MP.MP_ROUGHNESS); b.out(b.c('floor', (.05, .055, .06)), '', MP.MP_EMISSIVE_COLOR); return b.done()
def cloth(cut=False):
    b = B('M_ClothCut' if cut else 'M_Cloth'); uv = b.e(U.MaterialExpressionTextureCoordinate); c = b.tsam('t_c', 'T_leather_c', uv); n = b.tsam('t_n', 'T_brickRed_n', uv)
    x = b.custom('float3 c = lerp(Tex.rgb, dot(Tex.rgb, float3(.3, .59, .11)).xxx, Desat) * Tint.rgb; float up = saturate(WN.z); c *= lerp(1., .62, Wet * (.45 + .55 * up) * Cloth); Rough = lerp(RoughV, .38, Wet * (.25 + .6 * up)); float2 q = (Nm.xy * 2. - 1.) * HasN; Nrm = normalize(float3(q.x, -q.y, sqrt(max(.05, 1. - dot(q, q))))); return c;', dict(Tex=(c, 'RGB'), Nm=(n, 'RGB'), Tint=b.c('tint', (1, 1, 1)), WN=b.e(U.MaterialExpressionVertexNormalWS), Wet=b.f('Wet', 1.), Cloth=b.f('cloth', 1.), Desat=b.f('desat', 0.), RoughV=b.f('rough', .8), HasN=b.f('has_n', 1.)), [('Rough', F1), ('Nrm', F3)])
    b.out(x, '', MP.MP_BASE_COLOR); b.out(x, 'Rough', MP.MP_ROUGHNESS); b.out(x, 'Nrm', MP.MP_NORMAL)
    if cut: b.m.set_editor_property('blend_mode', U.BlendMode.BLEND_MASKED); b.m.set_editor_property('two_sided', True); b.out(c, 'A', MP.MP_OPACITY_MASK)
    return b.done((US.MATUSAGE_SKELETAL_MESH,))
def decal():
    b = B('M_Decal'); b.m.set_editor_property('material_domain', U.MaterialDomain.MD_DEFERRED_DECAL); b.m.set_editor_property('blend_mode', U.BlendMode.BLEND_TRANSLUCENT); t = b.tsam('t_c', 'T_leak_0')
    x = b.custom('Op = Tex.a * Tint.a; return Tex.rgb * Tint.rgb;', dict(Tex=(t, 'RGBA'), Tint=(b.c('tint', (1, 1, 1, 1)), 'RGBA')), [('Op', F1)]); b.out(x, '', MP.MP_BASE_COLOR); b.out(x, 'Op', MP.MP_OPACITY); b.out(b.f('rough', .55), '', MP.MP_ROUGHNESS); return b.done()
M = {'surface': surface, 'along': lambda: surface(True), 'road': lambda: ground(0), 'paint': lambda: ground(1), 'window': window, 'panes': panes, 'std': lambda: std('solid'), 'mask': lambda: std('mask'), 'clear': lambda: std('clear'), 'decal': decal, 'carpaint': carpaint, 'rain': rain, 'cloth': cloth, 'clothcut': lambda: cloth(True), 'carpart': carpart, 'carglass': lambda: carpart('glass')}
made = {k: f() for k, f in M.items() if not only or k in only}
path = {'surface': 'M_Surface', 'road': 'M_Road', 'paint': 'M_RoadPaint', 'window': 'M_Window', 'std': 'M_Std', 'mask': 'M_StdMask', 'clear': 'M_StdClear', 'decal': 'M_Decal'}
DEEP = 'deep' in only; CITY = DEEP or 'city' in only; P = json.load(open(D + ('deep_mats.json' if DEEP else 'city_mats.json' if CITY else 'place.json'))); n = 0
def inst(name, parent, sc={}, ve={}, te={}, folder='/Game/Mat/I'):
    p = folder + '/' + name; i = EAL.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset(name, folder, U.MaterialInstanceConstant, U.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(i, EAL.load_asset('/Game/Mat/' + parent))
    for k, v in sc.items(): MEL.set_material_instance_scalar_parameter_value(i, k, v)
    for k, v in ve.items(): MEL.set_material_instance_vector_parameter_value(i, k, U.LinearColor(*(v if len(v) == 4 else list(v) + [1.])))
    for k, v in te.items():
        if v: MEL.set_material_instance_texture_parameter_value(i, k, v)
    return i
if not only or 'inst' in only or CITY:
    for k, m in P['materials'].items():
        q = m['params'] if 'params' in m else {}; s = m['shader']; nm = ('K%s' if CITY else 'M%s_I') % k; T = lambda a: tex((q.get(a) or {}).get('tex'))
        if s == 'surface.gdshader': inst(nm, 'M_Surface', {a: float(q[a]) for a in ('scale', 'desat', 'normal_power', 'rough_mul', 'metal', 'grime', 'expose') if a in q}, {'tint': lin(q['tint'])} if 'tint' in q else {}, {a: T(a) for a in ('t_c', 't_n', 't_r')})
        elif s == 'ground.gdshader': inst(nm, 'M_RoadPaint' if q.get('paint') else 'M_Road', {}, {'paint_color': lin(q['paint_color'])} if 'paint_color' in q else {})
        elif s == 'window.gdshader': inst(nm, 'M_Window')
        elif s == 'standard':
            tc = T('t_c'); al = q['alpha']; par = 'M_Std' if al == 0 else 'M_StdMask' if al in (2, 3, 4) and tc else 'M_StdClear'
            inst(nm, par, dict(opacity=q['albedo'][3], energy=float(q['energy']) if q.get('emit') else 0., rough=q['rough'], metal=q['metal'], has_c=1. if tc else 0., has_r=1. if T('t_r') else 0., has_n=1. if T('t_n') and tc else 0., has_v=1. if q.get('vcol') else 0.), {'albedo': lin(q['albedo']), 'emit': lin(q['emit']) if q.get('emit') else [0, 0, 0]}, {'t_c': tc, 't_a': tc, 't_r': T('t_r'), 't_n': T('t_n')})
        elif s == 'harbor.gdshader': inst(nm, 'M_Std', dict(rough=.1, metal=0., energy=0.), {'albedo': [.004, .007, .009]})
        elif s == 'monitor.gdshader': inst(nm, 'M_Std', dict(rough=.4, metal=0., energy=.6), {'albedo': [.01, .012, .015], 'emit': [.10, .13, .16]})
        else: continue
        n += 1
    for t in (P['decals'] if CITY else {d['tex']['tex'] for d in P['decals']}): inst('D_' + t, 'M_Decal', {}, {}, {'t_c': tex(t)})
if 'panes' in only: MEL.set_material_instance_parent(EAL.load_asset('/Game/Mat/I/K1106'), EAL.load_asset('/Game/Mat/M_Panes'))
EAL.save_directory('/Game/Mat', False, True); R = {'made': list(made), 'instances': n}
