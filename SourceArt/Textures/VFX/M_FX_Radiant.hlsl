// M_FX_Radiant, Custom node (Float4: rgb = glow, a = how much it covers the background). Turns HEAT into a blend of colors:
// weakest = dark edge, then deep color, main color, light color, hottest = white. The whole blend is worked out from one color.
// Inputs: UV, Col (particle color, a = life left), Mix (x = shape, y = heat, z = brightness, w = random), Tex (T_FX_Star), WispTex, Sheet (T_FX_Radiant), BodyOpacity.
// Shapes: 0 burst, 1 energy ring, 2 curling wisps (these three play the 16 pictures of the sheet), 3 starseed star, 4 spark, 5 round glow, 6 mist
float life = saturate(Col.a);
float kind = floor(Mix.x + 0.5);
float2 dx = ddx(UV) * 0.25;
float2 dy = ddy(UV) * 0.25;
float fr = (1.0 - life) * 15.0;
float f0 = floor(fr);
float f1 = min(f0 + 1.0, 15.0);
float2 cell0 = float2(fmod(f0, 4.0), floor(f0 / 4.0));
float2 cell1 = float2(fmod(f1, 4.0), floor(f1 / 4.0));
float3 s0 = Texture2DSampleGrad(Sheet, SheetSampler, (cell0 + UV) * 0.25, dx, dy).rgb;
float3 s1 = Texture2DSampleGrad(Sheet, SheetSampler, (cell1 + UV) * 0.25, dx, dy).rgb;
float3 s = lerp(s0, s1, fr - f0) * 1.35;
float3 t = Texture2DSample(Tex, TexSampler, UV).rgb;
float3 n = Texture2DSample(WispTex, WispTexSampler, UV * 0.6 + Mix.w).rgb;
float2 p = abs(UV * 2.0 - 1.0);
float h = s.r;
if (kind > 0.5) h = s.g;
if (kind > 1.5) h = s.b;
if (kind > 2.5) h = smoothstep(0.0, 0.5, t.r) * (0.62 + 0.8 * smoothstep(0.45, 0.95, t.r)) * smoothstep(0.0, 0.45, life);
if (kind > 3.5) h = pow(saturate(1.0 - p.x / max(1.0 - p.y, 0.03)), 0.8) * lerp(0.35, 1.45, life) * smoothstep(0.0, 0.2, life);
if (kind > 4.5) h = pow(saturate(1.0 - length(UV * 2.0 - 1.0)), 2.0) * life;
if (kind > 5.5) h = saturate(t.b * (0.6 + 0.8 * n.r) * 1.4 - (1.0 - life) * 0.9) * smoothstep(0.0, 0.3, life) * (0.45 + 0.5 * n.g);
h *= Mix.y;
// the blend
float3 c = Col.rgb;
float mx = max(c.r, max(c.g, c.b));
float mn = min(c.r, min(c.g, c.b));
float sat = smoothstep(0.15, 0.6, 1.0 - mn / max(mx, 0.001));      // 0 = white and silver weapons, 1 = strong colors
float3 deep = lerp(c * float3(0.30, 0.42, 0.68), c * float3(0.45, 0.38, 0.60) + mx * float3(0.02, 0.0, 0.14), sat);
float3 mid = lerp(c * float3(0.66, 0.82, 1.0), c, sat);
float3 light = min(c + mx * float3(0.45, 0.42, 0.16), 1.0);
float3 e = lerp(deep * 0.35, deep, saturate(h / 0.25));
e = lerp(e, mid, smoothstep(0.25, 0.55, h));
e = lerp(e, light, smoothstep(0.55, 0.88, h));
e = lerp(e, 1.0, smoothstep(0.88, 1.2, h));
e *= (1.0 + 1.6 * h * h) * Mix.z;
float glowOnly = step(4.5, kind) * step(kind, 5.5);
float a = saturate(h * 2.6);
return float4(lerp(e * a, e * h, glowOnly), a * (1.0 - glowOnly) * lerp(1.0, BodyOpacity, step(5.5, kind)));
