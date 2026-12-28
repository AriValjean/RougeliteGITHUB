// M_FX_StrikeBolt, Custom node (Float4: rgb = glow, a = how much it covers the background).
// Inputs: UV, Col (particle color, a = life left), Mix (x = picture 0-3, y = brightness, z = nebula, w = 0 or 1: mirrored), Tex (T_FX_StrikeBolt: R white bolt, G tight glow, B nebula).
float2 uv = UV;
if (Mix.w > 0.5) uv.x = 1.0 - uv.x;
uv.x = (clamp(uv.x, 0.02, 0.98) + floor(Mix.x + 0.5)) * 0.25;
float3 t = Texture2DSampleGrad(Tex, TexSampler, uv, ddx(UV) * float2(0.25, 1), ddy(UV) * float2(0.25, 1)).rgb;
float life = saturate(Col.a);
float3 c = Col.rgb;
float mx = max(c.r, max(c.g, c.b));
float3 e = c * (t.g * 1.5 + t.b * Mix.z);
e = lerp(e, lerp(c, mx.xxx, 0.85) * 3.0, t.r);
return float4(e * life * Mix.y, saturate(max(t.r, t.g * 0.75 + t.b * 0.4)) * life);
