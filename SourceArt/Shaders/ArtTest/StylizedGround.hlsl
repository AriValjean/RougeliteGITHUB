// Ground. VC: R path, G occlusion, B plant color patch, A slope.
float2 P = LWCToFloat(WP).xy * 0.01 * PaintScale;
float3 T = Texture2DSample(Tex, TexSampler, P).rgb;
float3 T2 = Texture2DSample(Tex, TexSampler, P * 0.23 + 0.37).rgb;
float Tone = lerp(T.r, T2.r, 0.5);
float3 Plants = lerp(ColorDark.rgb, ColorTop.rgb, smoothstep(0.35, 0.65, VC.b + (T.r - 0.5) * 0.4));
Plants *= 0.80 + 0.40 * Tone;
float3 Path = lerp(ColorLight.rgb, ColorEdge.rgb, smoothstep(0.35, 0.75, Tone)) * (1 + (T.g - 0.5) * 0.18);
float M = smoothstep(0.38, 0.55, VC.r + (T.r - 0.5) * 0.35);
return lerp(Plants, Path, M);
