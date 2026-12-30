// M_FX_Crescent, Custom node (Float4: rgb = glow, a = how much it covers the background). The Wizard's star crescent, on SM_FX_Crescent.
// Inputs: UV (x along the crescent, tip to tip; y: 0 inner edge, 1 cutting edge), Col (particle color, a = life left), Mix (y = 0..1 how old, z = brightness, w = random offset),
// Tex (not used), WispTex (R clouds, G threads, B stars), BodyOpacity, Nrm and Cam (not used). Copy of M_FX_HitMesh with this code and CameraOffset 0.
float life = saturate(Col.a);
float u = UV.x;
float v = saturate(UV.y);
float3 n1 = Texture2DSample(WispTex, WispTexSampler, float2(u * 0.9, v * 0.45 + Mix.y * 0.30) + Mix.w).rgb;
float3 n2 = Texture2DSample(WispTex, WispTexSampler, float2(u * 1.7 + n1.r * 0.10, v * 0.8 + Mix.y * 0.55) + Mix.w * 1.7).rgb;
float cloud = saturate(n1.r * 0.6 + n2.r * 0.5);
float fil = max(n1.g, n2.g);
float tip = smoothstep(0.0, 0.14, u) * smoothstep(0.0, 0.14, 1.0 - u);
float3 c = Col.rgb;
float mx = max(c.r, max(c.g, c.b));
// silver has no strong color, so its dark parts go blue and violet: that is what makes it read as starlight and not as smoke
float3 deep = c * float3(0.10, 0.15, 0.42);
float3 mid = c * float3(0.42, 0.55, 0.95);
// the body is thick behind the cutting edge and breaks into wisps toward the back; with age the wisps eat it away
float a = saturate(pow(v, 1.3) * (0.30 + 1.15 * cloud + 0.55 * fil) * 1.5 - (1.0 - life) * 1.2) * tip;
float edge = smoothstep(0.74, 0.90, v) * tip * smoothstep(0.0, 0.35, life);
float line_ = smoothstep(0.90, 0.955, v) * (1.0 - smoothstep(0.985, 1.0, v)) * tip * smoothstep(0.0, 0.25, life);
float3 e = lerp(deep, mid, saturate(cloud * 1.3)) * a;
e += c * fil * fil * a * 1.1;
e += mx * n2.b * saturate(a * 2.5) * 5.0;
e += lerp(mid, c, 0.5) * edge * 1.1;
e += mx * line_ * 3.6;
return float4(e * Mix.z, saturate(a * BodyOpacity + edge * 0.45 + line_));
