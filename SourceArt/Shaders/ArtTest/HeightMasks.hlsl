// Plants without painted masks: bottom to top of the mesh stands in for root to tip and for how much the wind moves it.
float H = saturate((LP.z - BMin.z) / max(1.0, BMax.z - BMin.z));
return float4(H, 1, 0.5, H * H);
