// M_FX_HitMesh, Custom node (Float4: rgb = glow, a = how much it covers the background). For the 3D needles, shockwave ring and chips.
// Inputs: UV, Col (particle color, a = life left), Mix (x = white-hot, y = 1: root lets go first / 0: breaks up like mist, z = brightness, w = wisp offset),
// Tex (not used), WispTex, BodyOpacity (darkest facet, 0 to 1), Nrm (surface direction), Cam (direction to the camera).
float life = saturate(Col.a);
float gone = pow(1.0 - life, 1.4);
float3 c = Col.rgb;
float3 white = max(c.r, max(c.g, c.b)).xxx;
float3 n = Texture2DSample(WispTex, WispTexSampler, UV * float2(0.5, 0.25) + Mix.w).rgb;
float3 N = normalize(Nrm);
float3 V = normalize(Cam);
// a made-up lamp above and beside the camera: every facet gets its own shade, also in dark rooms
float3 side = normalize(cross(V, float3(0, 0, 1)) + 0.0001);
float lit = saturate(dot(N, normalize(V * 0.45 + float3(0, 0, 0.8) + side * 0.55)) * 0.6 + 0.4);
float face = saturate(abs(dot(N, V)));
float3 e = c * lerp(BodyOpacity, 1.15, lit * lit) * (0.75 + 0.5 * n.g);
e = lerp(e, lerp(c, white, 0.3) * 2.2, saturate(Mix.x * lit * pow(face, 1.5) * 1.3));
e += c * pow(1.0 - face, 2.0) * 0.8;                                   // glowing outline
// strong colors turn pink when they are too bright, so they glow less than white does
e *= lerp(1.0, 0.5, 1.0 - min(c.r, min(c.g, c.b)) / max(white.r, 0.001));
float slide = smoothstep(gone * 1.25 - 0.3, gone * 1.25, UV.y + 0.001);
float mist = saturate((n.r * 0.8 + UV.y * 0.6 + 0.35 - gone * 1.7) * 5.0);
float keep = lerp(mist, slide, Mix.y) * smoothstep(0.0, 0.25, life);
keep *= lerp(UV.y * UV.y, 1.0, Mix.y);                                   // the ring fades out toward its inner edge
return float4(e * Mix.z * keep, keep * 0.96);
