// Rock, bone, bark, path stones. VC: R worn edge, G occlusion, B crack line, A tone.
float3 P = LWCToFloat(WP) * 0.01 * PaintScale;
float3 N = normalize(WN);
float3 W = pow(abs(N), 6); W /= (W.x + W.y + W.z);
float3 T = Texture2DSample(Tex, TexSampler, P.yz).rgb * W.x + Texture2DSample(Tex, TexSampler, P.xz).rgb * W.y + Texture2DSample(Tex, TexSampler, P.xy).rgb * W.z;
float Tone = lerp(VC.a, T.r, 0.55);
float Lift = saturate(N.z * 0.34 + 0.46 + (Tone - 0.5) * PaintStrength);
float3 C = lerp(ColorDark.rgb, ColorLight.rgb, Lift);
C *= 1 + (T.g - 0.5) * 0.22 * PaintStrength;
float Top = smoothstep(0.62, 0.80, N.z + (T.r - 0.5) * 0.55 + (VC.a - 0.5) * 0.3) * TopAmount * smoothstep(0.25, 0.7, VC.g);
C = lerp(C, ColorTop.rgb * (0.78 + 0.44 * T.r), Top);
C = lerp(C, ColorEdge.rgb, saturate(VC.r * EdgeStrength) * (1 - Top * 0.7));
C = lerp(C, ColorLine.rgb, saturate(VC.b * LineStrength) * (1 - Top * 0.6));
C = lerp(C, C * lerp(ColorLine.rgb, 1, 0.25) * 1.3, saturate(1 - VC.g) * 0.8);
return C;
