// Slow gusts that travel over the field, plus a small flutter. Moves tips only (VC.a).
float3 P = LWCToFloat(WP) * 0.01;
float Gust = sin(dot(P.xy, float2(0.21, 0.13)) - T * 1.1) * 0.5 + sin(dot(P.xy, float2(-0.08, 0.31)) - T * 0.7 + 1.7) * 0.5;
float Flutter = sin(P.x * 4.1 + P.y * 3.3 + P.z * 2.0 + T * 3.4);
float A = VC.a * WindStrength;
return float3((Gust * 0.75 + 0.35 + Flutter * 0.18) * A, (Gust * 0.35 + Flutter * 0.22) * A, -abs(Gust) * A * 0.22);
