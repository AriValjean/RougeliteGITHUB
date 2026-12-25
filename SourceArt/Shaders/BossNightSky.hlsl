// M_BossNightSky, Custom node (Float3). Inputs: Pos (camera relative world position), Time, Brightness.
float3 dir = normalize(Pos);
float3 stars = 0;
for (int layer = 0; layer < 3; layer++)
{
  float scale = layer == 0 ? 38 : (layer == 1 ? 75 : 140);
  float3 q = dir * scale; float3 c = floor(q);
  for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++)
  {
    float3 g = c + float3(i, j, k);
    float3 r = frac(sin(float3(dot(g, float3(127.1, 311.7, 74.7)), dot(g, float3(269.5, 183.3, 246.1)), dot(g, float3(113.5, 271.9, 124.6)))) * 43758.5453);
    float3 sd = normalize(g + r);
    float m = length(dir - sd) * scale;
    float pick = step(layer == 0 ? 0.93 : 0.88, frac(r.x * 7.31 + r.y * 3.17));
    float size = layer == 0 ? 0.09 : 0.08;
    float b = (1 - smoothstep(size * 0.35, size, m)) * pick * (layer == 0 ? 3.0 : (layer == 1 ? 1.6 : 0.8));
    float tw = 0.75 + 0.25 * sin(Time * (1 + 2 * r.z) + r.y * 40);
    stars += b * tw * lerp(float3(0.65, 0.78, 1), float3(1, 0.86, 0.72), r.z * r.z);
  }
}
// soft clouds of color: a band across the sky
float3 bn = normalize(float3(0.35, 0.55, 0.75));
float bd = dot(dir, bn) * 2.6;
float band = exp(-bd * bd);
float cloud = 0; float amp = 0.5; float3 cp = dir * 2.2;
for (int o = 0; o < 4; o++)
{
  cloud += amp * (sin(cp.x * 1.7 + 1.3 * sin(cp.y * 1.9 + o)) * sin(cp.y * 1.5 + 1.1 * sin(cp.z * 1.7)) * 0.5 + 0.5);
  cp = cp.yzx * 2.03 + 1.7; amp *= 0.5;
}
cloud = smoothstep(0.30, 0.85, cloud) * band;
float3 neb = lerp(float3(0.05, 0.10, 0.42), float3(0.42, 0.12, 0.50), saturate(cloud * 1.3)) * cloud;
float up = saturate(dir.z);
float3 base = lerp(float3(0.030, 0.045, 0.130), float3(0.006, 0.010, 0.045), sqrt(up));
return (base + neb * 0.55 + stars * saturate(dir.z * 5)) * Brightness;
