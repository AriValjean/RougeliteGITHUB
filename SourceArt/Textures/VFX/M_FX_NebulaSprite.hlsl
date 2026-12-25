// M_FX_NebulaSprite, Custom node (Float4: rgb = glow, a = how much it covers the background).
// Inputs: UV, Col (particle color, a = life left), Mix (x = star, y = round glow, z = wisp puff), Tex, WispTex, BodyOpacity.
float life = saturate(Col.a);
float3 t = Texture2DSample(Tex, TexSampler, UV).rgb;
float3 n = Texture2DSample(WispTex, WispTexSampler, UV * 0.6 + Mix.w).rgb;
float3 c = Col.rgb;
float3 hot = lerp(c, max(c.r, max(c.g, c.b)).xxx, 0.45);
float puff = saturate(t.b * (0.6 + 0.8 * n.r) * 1.4 - (1 - life) * 0.9) * smoothstep(0.0, 0.3, life);
// red points with a white-hot ridge down the middle, like the starseed logo
float3 e = lerp(c * 1.6, max(c.r, max(c.g, c.b)).xxx * 2.2, smoothstep(0.68, 0.98, t.r) * 0.9) * smoothstep(0.0, 0.6, t.r) * Mix.x * life;
e += c * t.g * Mix.y * life;
e += lerp(c, hot, puff * 0.4) * puff * Mix.z * (0.5 + n.g * 1.5);
return float4(e, saturate(puff * Mix.z * BodyOpacity + smoothstep(0.0, 0.6, t.r) * Mix.x * life * 0.9));
