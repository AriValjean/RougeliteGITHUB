// Landscape. Painted layers: Grass (also where nothing is painted), Meadow (second plant color), Path, Rock. Steep ground turns to rock by itself.
float3 P3 = LWCToFloat(WP) * 0.01 * PaintScale; float2 P = P3.xy; float3 N = normalize(WN);
float3 T = Texture2DSample(Tex, TexSampler, P).rgb;
float3 T2 = Texture2DSample(Tex, TexSampler, P * 0.23 + 0.37).rgb;
float Tone = lerp(T.r, T2.r, 0.5);
float Rag = (T.r - 0.5) * 0.35;                                             // ragged edges between layers, like the painted ground mesh
float Sum = max(WGrass + WMeadow + WPath + WRock, 0.001);
float3 C = lerp(ColorGrass.rgb, ColorMeadow.rgb, smoothstep(0.35, 0.65, WMeadow / Sum + (T.r - 0.5) * 0.4)) * (0.80 + 0.40 * Tone);
float3 Path = lerp(ColorPathDark.rgb, ColorPathLight.rgb, smoothstep(0.35, 0.75, Tone)) * (1 + (T.g - 0.5) * 0.18);
C = lerp(C, Path, smoothstep(0.38, 0.55, WPath / Sum + Rag));
float3 W = pow(abs(N), 6); W /= (W.x + W.y + W.z);
float TR = Texture2DSample(Tex, TexSampler, P3.yz).r * W.x + Texture2DSample(Tex, TexSampler, P3.xz).r * W.y + T.r * W.z;
float3 Rock = lerp(ColorRockDark.rgb, ColorRockLight.rgb, saturate(N.z * 0.34 + 0.46 + (TR - 0.5) * 0.55));
float Steep = smoothstep(SteepStart - 0.06, SteepStart + 0.06, 1 - N.z + (TR - 0.5) * 0.12) * SteepRock;
return lerp(C, Rock, max(smoothstep(0.38, 0.55, WRock / Sum + Rag), Steep));
