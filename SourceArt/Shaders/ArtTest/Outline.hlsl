// Lines around marked objects (Custom Depth Stencil 1-9), plus fine inner lines where parts overlap.
// Px / InnerPx = line width in pixels at 1080p. A line thinner than one pixel gets lighter instead of vanishing.
// WorldLines > 0 also draws lines on everything else (off: user's pick, 2026-12-30).
float2 uv = GetDefaultSceneTextureUV(Parameters, 14); float2 tx = GetSceneTextureViewSize(14).zw; float sc = GetSceneTextureViewSize(14).y / 1080.0;
float3 Scene = SceneTextureLookup(uv, 14, false).rgb;
float sd = SceneTextureLookup(uv, 1, false).r;
float st0 = SceneTextureLookup(uv, 25, false).r, cd0 = SceneTextureLookup(uv, 13, false).r;
float me = (st0 > 0.5 && cd0 <= sd * 1.004 + 3) ? st0 : 0;
float wi = InnerPx * sc * lerp(1, MinFar, saturate((sd - 600) / 3500));
static const float2 K[8] = { float2(1,0), float2(-1,0), float2(0,1), float2(0,-1), float2(.707,.707), float2(-.707,.707), float2(.707,-.707), float2(-.707,-.707) };
float outer = 0, id = me, inner = 0, world = 0; float3 n0 = SceneTextureLookup(uv, 8, false).rgb;
for (int i = 0; i < 8; i++) {
  float c = SceneTextureLookup(uv + K[i] * tx * max(1, Px * sc), 13, false).r;
  float w = Px * sc * lerp(1, MinFar, saturate((c - 600) / 3500));                        // thinner on far characters
  float2 q = uv + K[i] * tx * max(1, w);
  float s = SceneTextureLookup(q, 25, false).r; c = SceneTextureLookup(q, 13, false).r; float ds = SceneTextureLookup(q, 1, false).r;
  if (s > 0.5 && c <= ds * 1.004 + 3 && me < 0.5 && c < sd + 5) { outer = max(outer, saturate(w)); id = max(id, s); }   // just outside a marked, visible object
  float2 qi = uv + K[i] * tx * max(1, wi); float di = SceneTextureLookup(qi, 1, false).r; float3 ni = SceneTextureLookup(qi, 8, false).rgb;
  if (me > 0.5) { inner = max(inner, smoothstep(4, 9, di - sd)); inner = max(inner, smoothstep(.55, .85, 1 - dot(n0, ni)) * .8); }
  else world = max(world, max(smoothstep(.03, .07, (di - sd) / sd), smoothstep(.35, .7, 1 - dot(n0, ni))));
}
inner *= saturate(wi) * InnerStrength;
float3 Col = id > 2.5 ? ColorLoot.rgb : (id > 1.5 ? ColorEnemy.rgb : ColorHero.rgb);
float a = max(outer, inner);
float3 C = lerp(Scene, outer > 0 ? Col : ColorHero.rgb, saturate(a));
return lerp(C, ColorHero.rgb, world * WorldLines * (1 - saturate((sd - 3000) / 6000)) * (1 - a));
