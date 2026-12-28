// M_FX_DarkSmoke, Custom node (Float4: rgb = glow, a = how much it covers the background). A copy of M_FX_NebulaSprite's graph with this code; Tex is not used.
// Inputs: UV, Col (particle color, a = how solid), Mix (w = random spot in the noise), WispTex (T_FX_Wisp), BodyOpacity.
float life = saturate(Col.a);
float2 p = UV * 2 - 1;
float r = length(p);
float2 o = float2(Mix.w * 7.31, Mix.w * 3.77);
float n1 = Texture2DSample(WispTex, WispTexSampler, UV * 0.42 + o).r;
float2 warp = (float2(n1, frac(n1 * 3.1)) - 0.5) * 0.10;
float n2 = Texture2DSample(WispTex, WispTexSampler, UV * 0.95 + o.yx + warp).r;
float n = n1 * 0.6 + n2 * 0.4;
float a = smoothstep(0.0, 0.42, n * 1.15 + 0.30 - r) * smoothstep(1.0, 0.75, r) * life * BodyOpacity;
return float4(Col.rgb * a, a);
