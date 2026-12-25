// M_BossMandala, Custom node (Float1). Inputs: UV, Progress, Opacity, Pos (camera relative world position).
float2 p = UV * 2 - 1;
float d = length(p);
float a = atan2(p.y, p.x);
float v = 0;
float w = 0.006;
// rings
float rings[5] = { 0.97, 0.90, 0.62, 0.34, 0.14 };
for (int i = 0; i < 5; i++) v = max(v, 1 - smoothstep(w, w * 2.0, abs(d - rings[i])));
// two eight-pointed stars, one turned by half a point
for (int s = 0; s < 2; s++)
{
  float outer = s == 0 ? 0.90 : 0.62; float inner = s == 0 ? 0.40 : 0.22;
  float seg = 6.2831853 / 8.0;
  float b = a + (s == 0 ? 0 : seg * 0.5) + 6.2831853;
  float t = abs(b - seg * floor(b / seg + 0.5));
  float2 q = d * float2(cos(t), sin(t));
  float2 A = float2(outer, 0); float2 B = inner * float2(cos(seg * 0.5), sin(seg * 0.5));
  float2 ab = B - A; float h = saturate(dot(q - A, ab) / dot(ab, ab));
  v = max(v, 1 - smoothstep(w, w * 2.0, length(q - A - ab * h)));
}
// small stars between the outer rings
{
  float seg = 6.2831853 / 24.0;
  float b = a + 6.2831853; float t = b - seg * floor(b / seg + 0.5);
  float2 q = float2(d * cos(t) - 0.935, d * sin(t));
  v = max(v, 1 - smoothstep(0.010, 0.018, length(q)));
}
// it spreads from the middle outward
float front = Progress * 1.05;
float shown = 1 - smoothstep(front - 0.03, front, d);
float edge = (1 - smoothstep(0.0, 0.10, abs(d - front + 0.03))) * step(Progress, 0.999) * step(0.001, Progress);
float haze = 0.10 * (1 - d) * shown;
// only on the ground, not on legs or walls
float3 n = normalize(cross(ddx(Pos), ddy(Pos)));
float ground = smoothstep(0.55, 0.75, abs(n.z)) * step(d, 1);
return ground * Opacity * saturate(max(v * shown, max(edge * 0.8, haze)));
