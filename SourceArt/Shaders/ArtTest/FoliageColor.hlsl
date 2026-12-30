// Plants. VC: R root to tip, G occlusion, B patch or random tone, A wind weight.
float M = smoothstep(0.30, 0.62, VC.b) * UsePatches;
float3 C = lerp(lerp(RootA.rgb, TipA.rgb, smoothstep(0.0, 0.85, VC.r)), lerp(RootB.rgb, TipB.rgb, smoothstep(0.0, 0.85, VC.r)), M);
float Tone = lerp(VC.b, frac(VC.b * 5.0), UsePatches);
C *= 0.86 + 0.28 * Tone;
return C * lerp(0.55, 1.0, VC.g);
