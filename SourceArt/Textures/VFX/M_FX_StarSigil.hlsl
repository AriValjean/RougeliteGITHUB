// M_FX_StarSigil, Custom node (Float4: rgb = glow, a = how much it covers the ground). The material is a decal: it is projected on the floor, so it follows slopes and stairs.
// Inputs: UV, Col (Decal Color), Fade (Decal Lifetime Opacity), WPos (Absolute World Position), Tex (T_FX_StarSigil: R ring + star, G glow, B nebula).
// Unreal multiplies the glow of a decal by its opacity, so the glow is not faded here. Base Color = the weapon color, dark: it paints over bright floors, where glow alone can't be seen.
float3 t = Texture2DSample(Tex, TexSampler, UV).rgb;
// floors only: no star on legs and walls that stand in the circle
float3 n = normalize(cross(ddx(WPos), ddy(WPos)));
float flat = saturate((abs(n.z) - 0.35) * 5.0);
float3 c = Col.rgb;
float mx = max(c.r, max(c.g, c.b));
float3 e = lerp(c * 2.6, lerp(c, mx.xxx, 0.25) * 4.0, t.r);
return float4(e, saturate(max(t.r, t.g * 0.85 + t.b * 0.6)) * Fade * flat);
