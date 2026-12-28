"""Creates procedural HDR emissive Synthwave Sky-City materials in UE 5.9."""
import unreal

OUT_DIR = "/Game/Materials/Synthwave"
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()

def make_material(name, unlit=True, two_sided=False):
    path = f"{OUT_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        mat = unreal.load_asset(path)
        MEL.delete_all_material_expressions(mat)
    else:
        factory = unreal.MaterialFactoryNew()
        mat = AT.create_asset(name, OUT_DIR, unreal.Material, factory)
    if unlit:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    else:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property("two_sided", two_sided)
    return mat

def add_param_vec(mat, name, rgba, x=-500, y=0):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", unreal.LinearColor(*rgba))
    return node

def add_param_scalar(mat, name, val, x=-500, y=150):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", float(val))
    return node

def add_custom(mat, code, inputs, desc="Synthwave", x=-200, y=0):
    """inputs: list of (input_name, source_node, source_output_name)"""
    custom = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, x, y)
    custom.set_editor_property("description", desc)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("code", code)
    custom_inputs = []
    for in_name, _, _ in inputs:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", in_name)
        custom_inputs.append(ci)
    custom.set_editor_property("inputs", custom_inputs)
    for in_name, src_node, src_out in inputs:
        MEL.connect_material_expressions(src_node, src_out, custom, in_name)
    return custom

def save_mat(mat):
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log(f"SYNTH_MAT_OK: {mat.get_path_name()}")

def build_solid_neon(name, rgb, power=8.0):
    mat = make_material(name, unlit=True)
    col = add_param_vec(mat, "Color", (*rgb, 1.0))
    pwr = add_param_scalar(mat, "Power", power)
    mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -200, 0)
    MEL.connect_material_expressions(col, "", mul, "A")
    MEL.connect_material_expressions(pwr, "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save_mat(mat)

def build_neon_grid():
    mat = make_material("M_Synth_NeonGrid", unlit=False)
    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -720, 0)
    grid_col = add_param_vec(mat, "GridColor", (0.06, 0.90, 1.0, 1.0), -720, 160)
    accent_col = add_param_vec(mat, "AccentColor", (1.0, 0.14, 0.60, 1.0), -720, 320)

    # World-space grid + glossy dark indigo asphalt
    code = """
float2 p = WP.xy / 180.0;
float2 f = abs(frac(p - 0.5) - 0.5) / max(fwidth(p), 0.002);
float lineMask = 1.0 - min(min(f.x, f.y), 1.0);
// Wider glowing border stripe every 6 cells
float2 p2 = WP.xy / 1080.0;
float2 f2 = abs(frac(p2 - 0.5) - 0.5) / max(fwidth(p2), 0.002);
float majorLine = 1.0 - min(min(f2.x, f2.y), 1.0);
// Subtle pulsing center strip along Y=0
float centerGlow = saturate(1.0 - abs(WP.y) / 140.0) * 0.25;
float3 col = GridColor * (lineMask * 4.5 + centerGlow) + AccentColor * (majorLine * 7.5);
return col;
"""
    emissive = add_custom(mat, code.replace("lineMask * 4.5 + centerGlow", "lineMask * 1.25 + centerGlow").replace("majorLine * 7.5", "majorLine * 1.9").replace("* 0.25", "* 0.08"), [("WP", wp, ""), ("GridColor", grid_col, ""), ("AccentColor", accent_col, "")], "NeonGrid")
    base = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, -180)
    base.set_editor_property("constant", unreal.LinearColor(0.03, 0.035, 0.08, 1.0))
    rough = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 180)
    rough.set_editor_property("r", 0.68)
    metal = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 260)
    metal.set_editor_property("r", 0.15)
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save_mat(mat)

def build_cloud_sea():
    mat = make_material("M_Synth_CloudSea", unlit=True)
    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -720, 0)
    grid_col = add_param_vec(mat, "GridColor", (1.0, 0.14, 0.62, 1.0), -720, 160)
    code = """
float2 p = WP.xy / 600.0;
float2 f = abs(frac(p - 0.5) - 0.5) / max(fwidth(p), 0.008);
float grid = 1.0 - min(min(f.x, f.y), 1.0);
float distFade = saturate(1.0 - length(WP.xy - float2(2500.0, 0.0)) / 18000.0);
float3 base = float3(0.04, 0.02, 0.10);
return base + GridColor * (grid * 0.85 * distFade);
"""
    emissive = add_custom(mat, code, [("WP", wp, ""), ("GridColor", grid_col, "")], "OutrunSea")
    MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save_mat(mat)

def build_skyscraper():
    mat = make_material("M_Synth_Skyscraper", unlit=False)
    wp = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -720, 0)
    wn = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, -720, 120)
    win_a = add_param_vec(mat, "WindowColorA", (0.08, 0.90, 1.0, 1.0), -720, 240)
    win_b = add_param_vec(mat, "WindowColorB", (1.0, 0.22, 0.65, 1.0), -720, 380)
    code = """
// Pick horizontal axis depending on which wall face normal points along
float useX = step(0.5, abs(WN.y));
float u = lerp(WP.y, WP.x, useX);
float v = WP.z;
float sideMask = 1.0 - step(0.65, abs(WN.z)); // no windows on roofs

float cellX = floor(u / 95.0);
float cellZ = floor(v / 140.0);
float fu = frac(u / 95.0);
float fv = frac(v / 140.0);

float pane = step(0.18, fu) * step(fu, 0.82) * step(0.26, fv) * step(fv, 0.78);
float hash = frac(sin(dot(float2(cellX, cellZ), float2(12.9898, 78.233))) * 43758.5453);
float lit = step(0.52, hash) * pane * sideMask;

float3 winCol = lerp(WindowColorA, WindowColorB, step(0.80, hash));
// Warm amber rare penthouses
float amber = step(0.93, hash);
winCol = lerp(winCol, float3(1.0, 0.72, 0.22), amber);

return winCol * (lit * 1.15);
"""
    emissive = add_custom(
        mat, code,
        [("WP", wp, ""), ("WN", wn, ""), ("WindowColorA", win_a, ""), ("WindowColorB", win_b, "")],
        "CyberWindows"
    )
    base = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, -180)
    base.set_editor_property("constant", unreal.LinearColor(0.025, 0.025, 0.06, 1.0))
    rough = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 180)
    rough.set_editor_property("r", 0.72)
    metal = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 260)
    metal.set_editor_property("r", 0.25)
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save_mat(mat)

def build_synth_sun():
    mat = make_material("M_Synth_Sun", unlit=True, two_sided=True)
    # Local vertical coordinate using UV.y (Sphere UVs run 0..1 top to bottom)
    uv = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -720, 0)
    code = """
float y = saturate(1.0 - UV.y); // 1 = top, 0 = bottom
// Bright warm gold -> orange -> hot magenta gradient
float3 topCol = float3(1.0, 0.92, 0.25);
float3 midCol = float3(1.0, 0.35, 0.12);
float3 botCol = float3(1.0, 0.08, 0.58);
float3 grad = (y > 0.5) ? lerp(midCol, topCol, (y - 0.5) * 2.0) : lerp(botCol, midCol, y * 2.0);
// Classic retro horizontal sun stripes on lower half
float inLower = step(y, 0.58);
float band = frac(y * 16.0);
float gapWidth = lerp(0.46, 0.12, y / 0.58);
float stripeMask = (inLower > 0.5) ? step(gapWidth, band) : 1.0;
return grad * (stripeMask * 2.8 + (1.0 - stripeMask) * 0.15);
"""
    # Use a 2-float custom input (UV)
    custom = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -220, 0)
    custom.set_editor_property("description", "SynthSun")
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("code", code)
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", "UV")
    custom.set_editor_property("inputs", [ci])
    MEL.connect_material_expressions(uv, "", custom, "UV")
    MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    save_mat(mat)

def build_all():
    if not unreal.EditorAssetLibrary.does_directory_exist(OUT_DIR):
        unreal.EditorAssetLibrary.make_directory(OUT_DIR)
    build_solid_neon("M_Synth_NeonCyan", (0.08, 0.85, 0.96), 2.1)
    build_solid_neon("M_Synth_NeonMagenta", (0.95, 0.14, 0.50), 2.3)
    build_solid_neon("M_Synth_NeonGold", (1.0, 0.78, 0.16), 2.7)
    build_solid_neon("M_Synth_NeonGreen", (0.14, 0.94, 0.48), 2.5)
    build_solid_neon("M_Synth_NeonViolet", (0.58, 0.28, 0.96), 2.1)
    build_neon_grid()
    build_cloud_sea()
    build_skyscraper()
    build_synth_sun()
    unreal.log("ALL_SYNTHWAVE_MATERIALS_READY")

if __name__ == "__main__":
    build_all()
