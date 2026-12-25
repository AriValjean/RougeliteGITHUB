// M_FX_NebulaTrail, Custom node (Float4: rgb = glow, a = how much it covers the background).
// Inputs: UV (x: 0 blade now, 1 old end; y: 0 tip, 1 hilt), WorldUV, Col (particle color, a = life left), Time, MaskTex, WispTex,
// The graph multiplies the glow by EyeAdaptationInverse, so it looks the same in bright and dark rooms.
// BodyOpacity, WispGlow, EdgeGlow, StarGlow.
float life = saturate(Col.a);
float4 m = Texture2DSample(MaskTex, MaskTexSampler, float2(saturate(1 - UV.x), saturate(UV.y * 0.6)));
float3 n1 = Texture2DSample(WispTex, WispTexSampler, WorldUV * float2(0.55, 0.45) + Time * float2(0.10, 0.03)).rgb;
float3 n2 = Texture2DSample(WispTex, WispTexSampler, WorldUV * float2(0.9, 0.8) - Time * float2(0.06, 0.05) + n1.r * 0.08).rgb;
float cloud = saturate(n1.r * 0.6 + n2.r * 0.5);
float fil = max(n1.g, n2.g);
// the nebula eats the slash away as it gets older, so it breaks into wisps instead of just fading
float a = saturate(m.r * (0.35 + 1.25 * cloud + 0.5 * fil) * 1.3 - (1 - life) * 1.15);
a *= smoothstep(0.0, 0.25, life);
float edge = m.g * smoothstep(0.15, 0.7, life);
float3 c = Col.rgb;
float3 hot = lerp(c, max(c.r, max(c.g, c.b)).xxx, 0.35);
float3 e = c * a * (0.12 + 1.0 * cloud * cloud);
e += lerp(c, hot, 0.5) * fil * fil * a * WispGlow;
e += c * m.b * a * 0.35;
e += hot * n1.b * saturate(a * 2) * StarGlow;
e += hot * edge * EdgeGlow;
return float4(e, saturate(a * BodyOpacity + edge * 0.8));
