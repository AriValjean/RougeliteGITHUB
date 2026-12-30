// Sky dome: gradient, nebula, stars, brush clouds and lit planets. D points away from the camera.
struct F {
  float h(float3 p){ p = frac(p * 0.3183099 + float3(.1,.2,.3)); p *= 17.0; return frac(p.x * p.y * p.z * (p.x + p.y + p.z)); }
  float n(float3 x){ float3 i = floor(x), f = frac(x); f = f*f*f*(f*(f*6-15)+10);
    return lerp(lerp(lerp(h(i),h(i+float3(1,0,0)),f.x),lerp(h(i+float3(0,1,0)),h(i+float3(1,1,0)),f.x),f.y),
                lerp(lerp(h(i+float3(0,0,1)),h(i+float3(1,0,1)),f.x),lerp(h(i+float3(0,1,1)),h(i+float3(1,1,1)),f.x),f.y),f.z); }
  float fbm(float3 p){ float r = 0, a = .5; for (int k = 0; k < 5; k++){ r += a*n(p); p = p*2.03 + 7.1; a *= .5; } return r / .97; }
  float3 hue(float3 c){ return c; }
  float star(float3 d, float s, float cut){ float3 p = d*s, i = floor(p), f = frac(p) - .5; float r = h(i + 3.7);
    if (r < cut) return 0; float3 o = (float3(h(i+1.1),h(i+2.2),h(i+3.3)) - .5) * .6; float q = length(f - o);
    return smoothstep(.16*(r-cut)/(1-cut)+.05, 0, q) * (.4 + .6*h(i+9.1)); }
  // rgb = lit planet, a = coverage. Dir and Size on the sky, two band colors, light direction.
  float4 planet(float3 d, float3 c, float size, float3 A, float3 B, float3 L, float seed, float ring, float px){
    c = normalize(c); float3 x = normalize(cross(float3(0,0,1), c)), y = cross(c, x);
    float2 q = float2(dot(d,x), dot(d,y)) / size; float z = dot(d,c); if (z < 0) return 0;
    float r2 = dot(q,q); float a = 1 - smoothstep(1 - px/size*1.5, 1, sqrt(r2)); float4 o = 0;
    if (a > 0){ float3 m = float3(q, sqrt(saturate(1 - r2))); float3 nW = normalize(x*m.x + y*m.y - c*m.z);
      float3 mm = m; mm.xy = float2(m.x*.94 - m.y*.34, m.x*.34 + m.y*.94);
      float w = fbm(mm*2.1 + seed); float band = fbm(float3(mm.x*.7, mm.y*4.2, mm.z*.7) + w*1.6 + seed);
      float t = smoothstep(.40,.44,band)*.5 + smoothstep(.54,.58,band)*.5;                    // flat bands with crisp edges, like ink and gouache
      float3 col = lerp(A, B, t) * (.88 + .24*fbm(mm*9 + seed));
      float l = dot(nW, L); float lit = smoothstep(-.10, .16, l);
      col *= lerp(float3(.16,.13,.34), 1, lit); col += pow(1 - m.z, 3) * lerp(A,B,.5) * .7 * (.25 + lit);
      o = float4(col, a); }
    if (ring > 0){ float2 e = float2(q.x*.95 + q.y*.32, (-q.x*.32 + q.y*.95) * 4.6); float r = length(e);
      float g = smoothstep(1.42,1.46,r) * (1 - smoothstep(2.10,2.14,r)) * (.35 + .65*smoothstep(.35,.6,n(float3(r*16,seed,0)))) * (1 - smoothstep(1.70,1.72,r)*(1-smoothstep(1.77,1.79,r)));
      if (e.y > 0 && r2 < 1) g = 0; o = lerp(o, float4(lerp(A,1,.35), 1), g * ring); }
    return o; }
} f;
float3 d = -normalize(D); float up = d.z; float3 L = normalize(SunDir.xyz);
float px = fwidth(d.x) + fwidth(d.y) + fwidth(d.z);
float3 C = lerp(Horizon.rgb, Middle.rgb, smoothstep(-.02, .22, up)); C = lerp(C, Zenith.rgb, smoothstep(.15, .85, up));
float neb = f.fbm(d*2.4 + 3 + f.fbm(d*3.1 + 11)*1.4); float neb2 = f.fbm(d*4.3 + 31 + neb*1.2);
C += NebulaA.rgb * smoothstep(.48,.80,neb) * Nebula * smoothstep(.02,.30,up); C += NebulaB.rgb * smoothstep(.52,.82,neb2) * Nebula * smoothstep(.02,.30,up);
float st = f.star(d, 62, .955) + f.star(d + .13, 118, .962)*.7 + f.star(d + .31, 210, .970)*.45;
C += st * Stars * smoothstep(.03,.35,up) * float3(1,.95,.88);
float4 p = f.planet(d, float3(.93,-.38,.50), .235, PlanetA.rgb, PlanetB.rgb, L, 4.1, 1, px);  C = lerp(C, lerp(p.rgb, C, PlanetHaze), p.a);
p = f.planet(d, float3(.86,.50,.42), .085, PlanetB.rgb, PlanetC.rgb, L, 9.3, 0, px);           C = lerp(C, lerp(p.rgb, C, PlanetHaze), p.a);
p = f.planet(d, float3(.95,.16,.66), .032, PlanetC.rgb, PlanetA.rgb, L, 17.0, 0, px);          C = lerp(C, lerp(p.rgb, C, PlanetHaze*.8), p.a);
p = f.planet(d, float3(-.75,.55,.45), .15, PlanetC.rgb, PlanetB.rgb, L, 23.0, 0, px);          C = lerp(C, lerp(p.rgb, C, PlanetHaze), p.a);
// clouds: big soft shapes with a crisp lit side
float2 cp = d.xy / (max(up,0) + .16); float t = Time1 * .004;
float cl = f.fbm(float3(cp*.95 + t, 2.0)); float cs = f.fbm(float3(cp*.95 + t + L.xy*.16, 2.0));
float cm = smoothstep(CloudCut, CloudCut + .10, cl) * smoothstep(.01,.12,up) * (1 - smoothstep(.45,.80,up));
C = lerp(C, lerp(CloudShade.rgb, CloudLit.rgb, smoothstep(-.03,.07, cl - cs)), cm * CloudAmount);
C = lerp(C, Horizon.rgb, smoothstep(.10, -.02, up) * .85);
return C;
