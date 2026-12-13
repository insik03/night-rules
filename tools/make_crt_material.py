"""Create M_UI_CRT: the unlit CCTV monitor material (monochrome, scanlines, vignette, noise).

Keeps the runtime texture parameter name 'Feed' used by M_Display, so the game code only swaps the parent.
Run: UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript=tools/make_crt_material.py -unattended -nop4 -nosplash -stdout
"""
import unreal

PATH = '/Game/PrototypeAssets/UIProps20261214'
CODE = (
    "float l=dot(Feed,float3(.3,.59,.11));\n"
    "float2 p=UV-.5;\n"
    "float vig=saturate(1.15-dot(p,p)*1.9);\n"
    "float scan=.86+.14*sin(UV.y*904.8);\n"  # 144 lines, the recorded frame height
    "float n=frac(sin(dot(floor(UV*float2(256,144))+floor(T*20),float2(12.9898,78.233)))*43758.5453);\n"
    "float bar=1+.10*smoothstep(.06,0,abs(frac(UV.y+T*.11)-.5));\n"
    "return l*float3(.78,.90,.84)*vig*scan*bar*(.93+.14*n)*.85;"
)

assets = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
mat = unreal.load_asset(PATH + '/M_UI_CRT') or assets.create_asset('M_UI_CRT', PATH, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('two_sided', True)
lib.delete_all_material_expressions(mat)

feed = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
feed.set_editor_property('parameter_name', 'Feed')
feed.set_editor_property('texture', unreal.load_asset('/Game/PrototypeAssets/T_ResidentScreen'))
uv = lib.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -700, 260)
time = lib.create_material_expression(mat, unreal.MaterialExpressionTime, -700, 380)
crt = lib.create_material_expression(mat, unreal.MaterialExpressionCustom, -350, 120)
crt.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = []
for name in ('Feed', 'UV', 'T'):
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    inputs.append(pin)
crt.set_editor_property('inputs', inputs)
crt.set_editor_property('code', CODE)

ok = [
    lib.connect_material_expressions(feed, 'RGB', crt, 'Feed'),
    lib.connect_material_expressions(uv, '', crt, 'UV'),
    lib.connect_material_expressions(time, '', crt, 'T'),
    lib.connect_material_property(crt, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR),
]
if not all(ok):
    raise RuntimeError('M_UI_CRT wiring failed: %s' % ok)
lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_loaded_asset(mat)
# M_UI_PageInk: dark ink wherever the page texture (white paper, dark handwriting) is dark; clear elsewhere.
ink = unreal.load_asset(PATH + '/M_UI_PageInk') or assets.create_asset('M_UI_PageInk', PATH, unreal.Material, unreal.MaterialFactoryNew())
ink.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
ink.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
lib.delete_all_material_expressions(ink)
page = lib.create_material_expression(ink, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
page.set_editor_property('parameter_name', 'Page')
page.set_editor_property('texture', unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
cover = lib.create_material_expression(ink, unreal.MaterialExpressionOneMinus, -250, 0)
colour = lib.create_material_expression(ink, unreal.MaterialExpressionConstant3Vector, -250, 200)
colour.set_editor_property('constant', unreal.LinearColor(.012, .018, .07, 1))
ok = [lib.connect_material_expressions(page, 'R', cover, ''),
      lib.connect_material_property(cover, '', unreal.MaterialProperty.MP_OPACITY),
      lib.connect_material_property(colour, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)]
if not all(ok):
    raise RuntimeError('M_UI_PageInk wiring failed: %s' % ok)
lib.recompile_material(ink)
unreal.EditorAssetLibrary.save_loaded_asset(ink)
# M_UI_CCTVSoft: the same feed for the on-screen viewer software (UI domain): monochrome, light scanlines and noise.
soft = unreal.load_asset(PATH + '/M_UI_CCTVSoft') or assets.create_asset('M_UI_CCTVSoft', PATH, unreal.Material, unreal.MaterialFactoryNew())
soft.set_editor_property('material_domain', unreal.MaterialDomain.MD_UI)
soft.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
lib.delete_all_material_expressions(soft)
feed = lib.create_material_expression(soft, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
feed.set_editor_property('parameter_name', 'Feed')
feed.set_editor_property('texture', unreal.load_asset('/Game/PrototypeAssets/T_ResidentScreen'))
uv = lib.create_material_expression(soft, unreal.MaterialExpressionTextureCoordinate, -700, 260)
time = lib.create_material_expression(soft, unreal.MaterialExpressionTime, -700, 380)
look = lib.create_material_expression(soft, unreal.MaterialExpressionCustom, -350, 120)
look.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = []
for name in ('Feed', 'UV', 'T'):
    pin = unreal.CustomInput()
    pin.set_editor_property('input_name', name)
    inputs.append(pin)
look.set_editor_property('inputs', inputs)
look.set_editor_property('code', (
    "float l=dot(Feed,float3(.3,.59,.11));\n"
    "float2 p=UV-.5;\n"
    "float vig=saturate(1.12-dot(p,p)*.9);\n"
    "float scan=.94+.06*sin(UV.y*904.8);\n"
    "float n=frac(sin(dot(floor(UV*float2(512,288))+floor(T*20),float2(12.9898,78.233)))*43758.5453);\n"
    "return l*float3(.84,.92,.88)*vig*scan*(.95+.10*n)*.8;"))
ok = [lib.connect_material_expressions(feed, 'RGB', look, 'Feed'), lib.connect_material_expressions(uv, '', look, 'UV'),
      lib.connect_material_expressions(time, '', look, 'T'), lib.connect_material_property(look, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)]
if not all(ok):
    raise RuntimeError('M_UI_CCTVSoft wiring failed: %s' % ok)
lib.recompile_material(soft)
unreal.EditorAssetLibrary.save_loaded_asset(soft)
unreal.log('UI_CRT_MATERIAL_COMPLETE')
