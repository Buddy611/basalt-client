// Ein Rechteck-Shader für alles (Flächen, Rahmen, Schrift, Symbole) und einer für die Unschärfe.
cbuffer C : register(b0) { float2 bild; float2 schritt; };
Texture2D tAtlas : register(t0);
Texture2D tHinten : register(t1);
Texture2D tKarte : register(t2);
Texture2D tDarunter : register(t3);  // Spielbild genau unter durchsichtigen Flächen, linke obere Ecke = schritt
SamplerState sPunkt : register(s0);
SamplerState sWeich : register(s1);

struct E {
    float4 ort : ORT; float4 uv : UV; float4 farbe : FARBE; float4 rand : RAND; float4 schnitt : SCHNITT;
    float4 extra : EXTRA;  // Eckenradius, Rahmenbreite, Art (0 Fläche, 1 Atlas, 2 unscharfes Spielbild, 3 Minimap, 4 Pfeil, 5 Linie, 6 Itembild, 7 großes Bild, 8 Farbrad, 9 durchsichtig; tKarte: oben links Minimap, daneben Itembilder, darunter das große Bild), weich oder Drehung
};
struct V { float4 pos : SV_Position; float2 p : P; float2 uv : UV; nointerpolation float2 halb : H; nointerpolation float4 farbe : FARBE;
           nointerpolation float4 rand : RAND; nointerpolation float4 schnitt : SCHNITT; nointerpolation float4 extra : EXTRA; };

V vs(E e, uint i : SV_VertexID) {
    float2 k = float2(i & 1, i >> 1);
    V v; float2 px = e.ort.xy + k * e.ort.zw;
    if (e.extra.z > 4.5 && e.extra.z < 5.5) {  // Linie: Rechteck um seine Mitte gedreht
        float2 q = (k - 0.5) * e.ort.zw; float a = sin(e.extra.w), c = cos(e.extra.w);
        px = e.ort.xy + e.ort.zw * 0.5 + float2(c * q.x - a * q.y, a * q.x + c * q.y);
    }
    v.pos = float4(px / bild * float2(2, -2) + float2(-1, 1), 0, 1);
    v.halb = e.ort.zw * 0.5; v.p = (k - 0.5) * e.ort.zw; v.uv = lerp(e.uv.xy, e.uv.zw, k);
    if (e.extra.z > 2.5 && e.extra.z < 3.5) {  // Minimap um ihre Mitte gedreht
        float2 q = k - 0.5; float a = sin(e.extra.w), c = cos(e.extra.w);
        v.uv = (e.uv.xy + e.uv.zw) * 0.5 + float2(c * q.x - a * q.y, a * q.x + c * q.y) * (e.uv.zw - e.uv.xy);
    }
    v.farbe = e.farbe; v.rand = e.rand; v.schnitt = e.schnitt; v.extra = e.extra;
    return v;
}
float abstand(float2 p, float2 halb, float r) { float2 q = abs(p) - halb + r; return length(max(q, 0)) + min(max(q.x, q.y), 0) - r; }

float4 ps(V v) : SV_Target {
    clip(v.pos.xy - v.schnitt.xy); clip(v.schnitt.zw - v.pos.xy);
    float4 f = v.farbe;
    if (v.extra.z > 8.5) {  // kehrt um, was dahinter ist. Weiß genau wie Minecrafts Fadenkreuz, kräftige Farben bleiben auch vor Hellem zu erkennen. Gleiche Rechnung wie durchFarbe in menue.cpp
        float3 h = tDarunter.Load(int3(v.pos.xy - schritt, 0)).rgb;
        float s = max(f.r, max(f.g, f.b)) - min(f.r, min(f.g, f.b));
        return float4(f.rgb * (1 - saturate(h) * (1 - 0.5 * s)), f.a);
    }
    if (v.extra.z > 7.5) {  // Farbrad: Richtung = Farbton, Abstand = Sättigung, extra.w = Helligkeit. Gleiche Rechnung wie ausHsv in menue.cpp
        float2 q = v.p / v.halb; float s = length(q), d = (s - 1) * v.halb.x;
        float3 c = saturate(abs(frac(atan2(q.y, q.x + 1e-5) / 6.2831853 + float3(1, 2.0 / 3, 1.0 / 3)) * 6 - 3) - 1);
        f.rgb = d > -v.extra.y ? v.rand.rgb : lerp(float3(1, 1, 1), c, saturate(s)) * v.extra.w;
        f.a *= saturate(0.5 - d); return f;
    }
    if (v.extra.z > 6.5) { float4 t = all(v.uv > 0 && v.uv < 1) ? tKarte.SampleLevel(sPunkt, v.uv * float2(1, 640.0 / 896) + float2(0, 256.0 / 896), 0) : float4(0, 0, 0, 0); return float4(lerp(f.rgb, t.rgb, t.a), lerp(f.a, max(f.a, t.a), t.a)); }
    if (v.extra.z > 5.5) return f * tKarte.SampleLevel(sPunkt, v.uv, 0);
    if (v.extra.z > 4.5) { f.a *= saturate(0.5 - abstand(v.p, v.halb - 1, 0)); return f; }  // ringsum 1 Punkt größer, für glatte Kanten
    if (v.extra.z > 3.5) {  // Pfeil, zeigt bei Drehung 0 nach oben
        float a = sin(v.extra.w), c = cos(v.extra.w);
        float2 q = float2(c * v.p.x + a * v.p.y, c * v.p.y - a * v.p.x) / v.halb; q.x = abs(q.x);
        float t = max((2.4 * q.x - 1 - q.y) / 2.6, (q.y - 0.4 - 0.53 * q.x) / 1.13) * v.halb.x;
        clip(0.5 - t);
        if (t > -v.extra.y) f = v.rand;
        f.a *= saturate(0.5 - t); return f;
    }
    if (v.extra.z > 2.5) { float4 t = all(v.uv > 0 && v.uv < 1) ? tKarte.SampleLevel(sPunkt, v.uv * float2(0.25, 256.0 / 896), 0) : float4(0, 0, 0, 0); f = float4(lerp(f.rgb, t.rgb, t.a), lerp(f.a, v.farbe.a > 0 ? 1 : 0, t.a)); }
    else if (v.extra.z > 1.5) { f.rgb *= tHinten.SampleLevel(sWeich, v.pos.xy / bild, 0).rgb; return f; }
    else if (v.extra.z > 0.5) { float4 t = v.extra.w > 0.5 ? tAtlas.SampleLevel(sWeich, v.uv, 0) : tAtlas.SampleLevel(sPunkt, v.uv, 0); return f * t; }
    float r = min(v.extra.x, min(v.halb.x, v.halb.y));
    float d = abstand(v.p, v.halb, r);
    if (v.extra.y > 0 && d > -v.extra.y) f = v.rand;
    if (r > 0.5) f.a *= saturate(0.5 - d);
    return f;
}

struct U { float4 pos : SV_Position; float2 uv : UV; };
U vsVoll(uint i : SV_VertexID) { U u; u.uv = float2((i << 1) & 2, i & 2); u.pos = float4(u.uv * float2(2, -2) + float2(-1, 1), 0, 1); return u; }
float4 psUnscharf(U u) : SV_Target {
    static const float g[5] = { 0.2042, 0.1802, 0.1238, 0.0663, 0.0276 };
    float3 s = tHinten.SampleLevel(sWeich, u.uv, 0).rgb * g[0];
    for (int i = 1; i < 5; ++i) s += (tHinten.SampleLevel(sWeich, u.uv + schritt * i, 0).rgb + tHinten.SampleLevel(sWeich, u.uv - schritt * i, 0).rgb) * g[i];
    return float4(s, 1);
}
