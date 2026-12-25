// M_FX_Spike, Custom node (Float4: rgb = glow, a = how much it covers the background).
// Inputs: UV, Col (particle color, a = life left), Mix (x = white-hot core, y = colored body, z = halo glow, w = wisp offset), Tex, WispTex, BodyOpacity.
float life = saturate(Col.a);
float3 t = Texture2DSample(Tex, TexSampler, UV).rgb;
float3 n = Texture2DSample(WispTex, WispTexSampler, UV * float2(0.12, 0.5) + Mix.w).rgb;
float3 c = Col.rgb;
float3 white = max(c.r, max(c.g, c.b)).xxx;
// the root lets go first, so the spike flies outward and thins out
float gone = pow(1.0 - life, 1.6);
float keep = smoothstep(gone * 1.25 - 0.3, gone * 1.25, 1.0 - UV.y + 0.001) * smoothstep(0.0, 0.35, life);
float3 e = c * t.g * Mix.y * (0.8 + 0.7 * n.g);
e = lerp(e, white * 2.2, saturate(t.r * Mix.x));
e += c * t.b * Mix.z;
// the halo covers more than it glows: a soft dark edge, so white spikes still show on bright floors
return float4(e * keep, saturate(max(t.r, t.g) * 0.95 + t.b * BodyOpacity) * keep);
