"""
Builds /Game/VFX/Skills/Dash/M_NebulaDash, the one material of the nebula dash: the cast effect on the character,
the after images and the gas around them. The game sets Color from the weapon's FX Color (Skills/DashNebulaComponent).

Run it in the Unreal editor: Tools > Execute Python Script... Safe to run again, it rebuilds the material.
"""
import unreal

FOLDER = "/Game/VFX/Skills/Dash"

PIXEL_CODE = r"""
struct FNebula
{
float Hash(float3 p) { p = frac(p * 0.3183099 + 0.1); p *= 17.0; return frac(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float Noise(float3 x)
{
    float3 i = floor(x); float3 f = frac(x); f = f * f * (3.0 - 2.0 * f);
    float a = lerp(lerp(Hash(i), Hash(i + float3(1,0,0)), f.x), lerp(Hash(i + float3(0,1,0)), Hash(i + float3(1,1,0)), f.x), f.y);
    float b = lerp(lerp(Hash(i + float3(0,0,1)), Hash(i + float3(1,0,1)), f.x), lerp(Hash(i + float3(0,1,1)), Hash(i + float3(1,1,1)), f.x), f.y);
    return lerp(a, b, f.z);
}
float Fbm(float3 p) { return Noise(p) * 0.55 + Noise(p * 2.03 + 11.3) * 0.29 + Noise(p * 4.1 + 27.1) * 0.16; }
float Stars(float3 p, float cell, float amount, float t)
{
    float3 q = p / cell; float3 i = floor(q); float3 f = frac(q) - 0.5;
    float r = Hash(i + 3.7);
    float3 o = (float3(Hash(i + 1.3), Hash(i + 7.9), Hash(i + 5.1)) - 0.5) * 0.5;
    float size = lerp(0.14, 0.30, Hash(i + 9.4)) * step(1.0 - amount, r);
    float twinkle = 0.65 + 0.35 * sin(t * 9.0 + r * 90.0);
    return (1.0 - smoothstep(size * 0.45, size + 0.0001, length(f - o))) * step(0.001, size) * twinkle;
}
};
FNebula Neb;
float NoV = saturate(dot(normalize(Normal), normalize(CamVec)));
// 0. Dark, main and light colors, all worked out from the weapon's FX Color (same idea as M_FX_Radiant)
float mx = max(Color.r, max(Color.g, Color.b));
float mn = min(Color.r, min(Color.g, Color.b));
float sat = smoothstep(0.15, 0.6, 1.0 - mn / max(mx, 0.001));   // 0 = white and silver weapons, 1 = strong colors
float3 Deep = lerp(Color * float3(0.05, 0.06, 0.12), Color * 0.10 + mx * float3(0.012, 0.0, 0.07), sat);
float3 Main = lerp(Color * float3(0.50, 0.60, 0.78), Color, sat);
float3 Bright = min(Color + mx * float3(0.50, 0.46, 0.30), 1.0);

// 1. Nebula clouds: warped noise cut into soft colour bands (stylized, not smoky)
float3 q = P / CloudScale + Seed * float3(7.1, 3.3, 5.7) + float3(0.0, 0.0, -Time * 0.45);
float3 warp = float3(Neb.Noise(q + 2.1), Neb.Noise(q + 15.2), Neb.Noise(q + 31.7)) - 0.5;
float n = Neb.Fbm(q + warp * 1.9);
float bandMain = smoothstep(0.43, 0.53, n);
float bandBright = smoothstep(0.61, 0.69, n);
float3 col = lerp(Deep, Main * 1.1, bandMain);
col = lerp(col, lerp(Main, Bright, 0.6) * 1.3, bandBright);

// 2. Bright silhouette and stars
float rim = pow(saturate(1.0 - NoV), 2.4);
float star = Neb.Stars(P + Seed * 31.0, 6.5, StarAmount, Time);
col += Main * rim * 1.6 + Bright * smoothstep(0.55, 0.95, rim) * 0.9;
col += Bright * star * 4.0;

// 3. Cast: the nebula floods up the body, with a hot front edge
float e = saturate((Neb.Fbm(P / 15.0 + Seed * 3.0 + float3(0.0, 0.0, -Time * 0.6)) - 0.22) * 1.75);
float front = lerp(-45.0, Height + 45.0, Fill) - P.z + (e - 0.5) * 42.0;
float inside = smoothstep(0.0, 2.5, front);
float frontGlow = inside * (1.0 - smoothstep(4.0, 30.0, front));

// 4. Dissolve: eaten away by the same noise, with a hot burning edge
float left = e - Dissolve * 1.12 + 0.04;
float alive = smoothstep(0.0, 0.03, left);
float burn = alive * (1.0 - smoothstep(0.03, 0.17, left)) * saturate(Dissolve * 6.0);
col += (Main * 1.5 + Bright * 1.1) * max(frontGlow, burn);

float solid = saturate(rim * 0.8 + bandBright * 0.45 + star + frontGlow + burn);
float alpha = lerp(BodyOpacity, 1.0, solid) * inside * alive * (1.0 - Dissolve * 0.35);

// 5. Gas shell: a second, puffed-out layer that is only soft cloud, no silhouette
float gas = smoothstep(0.40, 0.68, n) * pow(saturate(NoV), 1.6) * 0.75 + star * saturate(NoV * 2.0);
col = lerp(col, lerp(Deep * 1.6, Main * 1.2, bandMain) + Bright * star * 4.0, Shell);
alpha = lerp(alpha, gas * inside * (1.0 - smoothstep(0.35, 1.0, Dissolve)), Shell);

// 6. Fade out after images that end up between the camera and the player
alpha *= lerp(1.0, smoothstep(170.0, 420.0, Depth), CameraFade);
return float4(col * Intensity * Exposure, saturate(alpha));
"""

VERTEX_CODE = r"""
struct FNebula
{
float Hash(float3 p) { p = frac(p * 0.3183099 + 0.1); p *= 17.0; return frac(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float Noise(float3 x)
{
    float3 i = floor(x); float3 f = frac(x); f = f * f * (3.0 - 2.0 * f);
    float a = lerp(lerp(Hash(i), Hash(i + float3(1,0,0)), f.x), lerp(Hash(i + float3(0,1,0)), Hash(i + float3(1,1,0)), f.x), f.y);
    float b = lerp(lerp(Hash(i + float3(0,0,1)), Hash(i + float3(1,0,1)), f.x), lerp(Hash(i + float3(0,1,1)), Hash(i + float3(1,1,1)), f.x), f.y);
    return lerp(a, b, f.z);
}
float Fbm(float3 p) { return Noise(p) * 0.55 + Noise(p * 2.03 + 11.3) * 0.29 + Noise(p * 4.1 + 27.1) * 0.16; }
float Stars(float3 p, float cell, float amount, float t)
{
    float3 q = p / cell; float3 i = floor(q); float3 f = frac(q) - 0.5;
    float r = Hash(i + 3.7);
    float3 o = (float3(Hash(i + 1.3), Hash(i + 7.9), Hash(i + 5.1)) - 0.5) * 0.5;
    float size = lerp(0.14, 0.30, Hash(i + 9.4)) * step(1.0 - amount, r);
    float twinkle = 0.65 + 0.35 * sin(t * 9.0 + r * 90.0);
    return (1.0 - smoothstep(size * 0.45, size + 0.0001, length(f - o))) * step(0.001, size) * twinkle;
}
};
FNebula Neb;
float3 offset = (Normal * (0.3 + Neb.Noise(P / 22.0 + Seed * 5.0)) + float3(0.0, 0.0, 0.5)) * Dissolve * Dissolve * Swell;
offset += Normal * Shell * (4.0 + 15.0 * Neb.Noise(P / 20.0 + Seed * 3.0 - float3(0.0, 0.0, Time * 0.8))) * (1.0 + Dissolve * 1.4);
return offset;
"""

SCALARS = {
    "Fill": 1.0, "Dissolve": 0.0, "Seed": 1.0, "BodyOpacity": 0.42, "CameraFade": 0.0, "Shell": 0.0,
    "Intensity": 1.35, "CloudScale": 34.0, "StarAmount": 0.24, "Height": 182.0, "Swell": 14.0,
}
VECTORS = {"Color": (0.36, 0.04, 0.9)}

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def connect(source, output, target, target_input):
    if not mel.connect_material_expressions(source, output, target, target_input):
        raise RuntimeError("Could not connect %s to input '%s'" % (source.get_name(), target_input))


def custom_node(material, code, description, output_type, inputs, x, y):
    node = mel.create_material_expression(material, unreal.MaterialExpressionCustom, x, y)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    node.set_editor_property("inputs", pins)
    node.set_editor_property("code", code.strip())
    node.set_editor_property("description", description)
    node.set_editor_property("output_type", output_type)
    for name, source in inputs.items():
        connect(source, "", node, name)
    return node


def build_material():
    path = FOLDER + "/M_NebulaDash"
    if eal.does_asset_exist(path):
        material = eal.load_asset(path)
        mel.delete_all_material_expressions(material)
    else:
        material = tools.create_asset("M_NebulaDash", FOLDER, unreal.Material, unreal.MaterialFactoryNew())

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("used_with_skeletal_mesh", True)

    def node(cls, x, y):
        return mel.create_material_expression(material, cls, x, y)

    params = {}
    for i, (name, value) in enumerate(SCALARS.items()):
        p = node(unreal.MaterialExpressionScalarParameter, -1100, i * 90)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", value)
        params[name] = p
    for i, (name, value) in enumerate(VECTORS.items()):
        p = node(unreal.MaterialExpressionVectorParameter, -1100, -700 + i * 220)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", unreal.LinearColor(value[0], value[1], value[2], 1.0))
        params[name] = p

    # Rest-pose position: the clouds stick to the body instead of swimming when it animates.
    rest = node(unreal.MaterialExpressionPreSkinnedPosition, -1500, 200)
    rest_pixel = node(unreal.MaterialExpressionVertexInterpolator, -1300, 200)
    connect(rest, "", rest_pixel, "")
    normal = node(unreal.MaterialExpressionVertexNormalWS, -1500, 350)
    camera = node(unreal.MaterialExpressionCameraVectorWS, -1500, 450)
    depth = node(unreal.MaterialExpressionPixelDepth, -1500, 550)
    time = node(unreal.MaterialExpressionTime, -1500, 650)
    # Same as the weapon effects: looks equally bright in dark caves and in daylight.
    exposure = node(unreal.MaterialExpressionEyeAdaptationInverse, -1500, 750)

    pixel_inputs = {"P": rest_pixel, "Normal": normal, "CamVec": camera, "Depth": depth, "Time": time, "Exposure": exposure}
    for name in ("Color", "Fill", "Dissolve", "Seed", "BodyOpacity", "CameraFade",
                 "Shell", "Intensity", "CloudScale", "StarAmount", "Height"):
        pixel_inputs[name] = params[name]
    pixel = custom_node(material, PIXEL_CODE, "Nebula color and opacity",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT4, pixel_inputs, -500, 0)

    color = node(unreal.MaterialExpressionComponentMask, -200, 0)
    opacity = node(unreal.MaterialExpressionComponentMask, -200, 150)
    for channel in "rgba":
        color.set_editor_property(channel, channel != "a")
        opacity.set_editor_property(channel, channel == "a")
    connect(pixel, "", color, "")
    connect(pixel, "", opacity, "")

    vertex_inputs = {"P": rest, "Normal": normal, "Time": time}
    for name in ("Dissolve", "Seed", "Shell", "Swell"):
        vertex_inputs[name] = params[name]
    vertex = custom_node(material, VERTEX_CODE, "Nebula puff",
                         unreal.CustomMaterialOutputType.CMOT_FLOAT3, vertex_inputs, -500, 700)

    for source, prop in ((color, unreal.MaterialProperty.MP_EMISSIVE_COLOR),
                         (opacity, unreal.MaterialProperty.MP_OPACITY),
                         (vertex, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)):
        if not mel.connect_material_property(source, "", prop):
            raise RuntimeError("Could not connect %s" % prop)

    mel.recompile_material(material)
    eal.save_asset(path)
    unreal.log("Nebula dash: built " + path)


build_material()
