#include "zeichner.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include "erzeugt/shader_ps.h"
#include "erzeugt/shader_psUnscharf.h"
#include "erzeugt/shader_vs.h"
#include "erzeugt/shader_vsVoll.h"

using design::Farbe;
extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace {
void pruefe(HRESULT h, const char* was) {
    if (SUCCEEDED(h)) return;
    char b[96]; std::snprintf(b, sizeof b, "%s (0x%08lX)", was, static_cast<unsigned long>(h));
    throw std::runtime_error(b);
}
D3D12_RESOURCE_BARRIER wechsel(ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b) {
    D3D12_RESOURCE_BARRIER x{}; x.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    x.Transition = {r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, a, b}; return x;
}
}  // namespace

void Zeichner::einrichten(IDXGISwapChain3* kette, ID3D12CommandQueue* schlange) {
    pruefe(kette->GetDevice(IID_PPV_ARGS(&geraet_)), "Game does not use DirectX 12");
    schlange_ = schlange;
    DXGI_SWAP_CHAIN_DESC1 d; pruefe(kette->GetDesc1(&d), "Swap chain");
    format_ = d.Format;

    D3D12_DESCRIPTOR_RANGE bereich[4]{};
    for (UINT i = 0; i < 4; ++i) bereich[i] = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, i, 0, 0};
    D3D12_ROOT_PARAMETER p[5]{};
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; p[0].Constants = {0, 0, 4};
    for (int i = 0; i < 4; ++i) { p[i + 1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; p[i + 1].DescriptorTable = {1, &bereich[i]}; p[i + 1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL; }
    D3D12_STATIC_SAMPLER_DESC s[2]{};
    for (UINT i = 0; i < 2; ++i) {
        s[i].Filter = i ? D3D12_FILTER_MIN_MAG_MIP_LINEAR : D3D12_FILTER_MIN_MAG_MIP_POINT;
        s[i].AddressU = s[i].AddressV = s[i].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        s[i].MaxLOD = D3D12_FLOAT32_MAX; s[i].ShaderRegister = i; s[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        s[i].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    }
    D3D12_ROOT_SIGNATURE_DESC w{5, p, 2, s, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
    using Fn = HRESULT(WINAPI*)(const D3D12_ROOT_SIGNATURE_DESC*, D3D_ROOT_SIGNATURE_VERSION, ID3DBlob**, ID3DBlob**);
    auto f = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12SerializeRootSignature"));
    if (!f) throw std::runtime_error("d3d12.dll incomplete");
    Ptr<ID3DBlob> blob, fehler;
    pruefe(f(&w, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &fehler), "Root signature");
    pruefe(geraet_->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&wurzel_)), "Root signature");

    D3D12_INPUT_ELEMENT_DESC ein[6]{};
    const char* namen[6]{"ORT", "UV", "FARBE", "RAND", "SCHNITT", "EXTRA"};
    for (UINT i = 0; i < 6; ++i) ein[i] = {namen[i], 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, i * 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1};
    D3D12_GRAPHICS_PIPELINE_STATE_DESC g{};
    g.pRootSignature = wurzel_.Get();
    g.VS = {g_vs, sizeof g_vs}; g.PS = {g_ps, sizeof g_ps};
    g.InputLayout = {ein, 6};
    g.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    g.NumRenderTargets = 1; g.RTVFormats[0] = format_; g.SampleDesc.Count = 1; g.SampleMask = ~0u;
    g.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; g.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    auto& m = g.BlendState.RenderTarget[0];
    m.BlendEnable = TRUE; m.SrcBlend = D3D12_BLEND_SRC_ALPHA; m.DestBlend = D3D12_BLEND_INV_SRC_ALPHA; m.BlendOp = D3D12_BLEND_OP_ADD;
    m.SrcBlendAlpha = D3D12_BLEND_ZERO; m.DestBlendAlpha = D3D12_BLEND_ONE; m.BlendOpAlpha = D3D12_BLEND_OP_ADD;
    m.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL; m.LogicOp = D3D12_LOGIC_OP_NOOP;
    Ptr<ID3D12PipelineState> haupt;
    pruefe(geraet_->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&haupt)), "Pipeline");
    g.VS = {g_vsVoll, sizeof g_vsVoll}; g.PS = {g_psUnscharf, sizeof g_psUnscharf}; g.InputLayout = {}; m.BlendEnable = FALSE;
    pruefe(geraet_->CreateGraphicsPipelineState(&g, IID_PPV_ARGS(&psoUnscharf_)), "Blur");

    D3D12_DESCRIPTOR_HEAP_DESC h{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 6, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
    pruefe(geraet_->CreateDescriptorHeap(&h, IID_PPV_ARGS(&srv_)), "Memory");
    h = {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, kBilder + 2, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
    pruefe(geraet_->CreateDescriptorHeap(&h, IID_PPV_ARGS(&rtv_)), "Memory");
    srvSchritt_ = geraet_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    rtvSchritt_ = geraet_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    pruefe(geraet_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&zaun_)), "Fence");
    ereignis_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    for (auto& b : bilder_) {
        pruefe(geraet_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&b.speicher)), "Command memory");
        D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_UPLOAD};
        D3D12_RESOURCE_DESC rd{D3D12_RESOURCE_DIMENSION_BUFFER, 0, kMax * sizeof(Leinwand::Stueck), 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR};
        pruefe(geraet_->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&b.daten)), "Memory");
        D3D12_RANGE nichts{}; pruefe(b.daten->Map(0, &nichts, &b.ziel), "Memory");
        rd.Width = (kKarte * kKarte * 2 + kGrossB * kGrossH) * 4;
        pruefe(geraet_->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&b.karte)), "Memory");
        pruefe(b.karte->Map(0, &nichts, &b.karteZiel), "Memory");
    }
    pruefe(geraet_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, bilder_[0].speicher.Get(), nullptr, IID_PPV_ARGS(&liste_)), "Command list");
    atlasLaden();
    D3D12_HEAP_PROPERTIES hk{D3D12_HEAP_TYPE_DEFAULT};
    D3D12_RESOURCE_DESC kd{D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, kGrossB, kKarte + kGrossH, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN};
    pruefe(geraet_->CreateCommittedResource(&hk, D3D12_HEAP_FLAG_NONE, &kd, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&karte_)), "Map");
    auto platz = srv_->GetCPUDescriptorHandleForHeapStart(); platz.ptr += static_cast<SIZE_T>(srvSchritt_) * 4;
    geraet_->CreateShaderResourceView(karte_.Get(), nullptr, platz);
    kd.Width = kd.Height = kDarunter; kd.Format = format_;
    pruefe(geraet_->CreateCommittedResource(&hk, D3D12_HEAP_FLAG_NONE, &kd, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&darunter_)), "Crosshair");
    platz.ptr += srvSchritt_;
    geraet_->CreateShaderResourceView(darunter_.Get(), nullptr, platz);
    pso_ = haupt;
}

void Zeichner::atlasLaden() {  // Befehlsliste ist offen
    constexpr UINT g = atlas::kGroesse, zeile = g * 4;
    static_assert(zeile % D3D12_TEXTURE_DATA_PITCH_ALIGNMENT == 0);
    HMODULE ich = reinterpret_cast<HMODULE>(&__ImageBase);
    HRSRC r = FindResourceW(ich, L"ATLAS", RT_RCDATA);
    if (!r || SizeofResource(ich, r) != zeile * g) throw std::runtime_error("Images missing in client.dll");
    D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT}, hu{D3D12_HEAP_TYPE_UPLOAD};
    D3D12_RESOURCE_DESC td{D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, g, g, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN};
    D3D12_RESOURCE_DESC bd{D3D12_RESOURCE_DIMENSION_BUFFER, 0, zeile * g, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR};
    pruefe(geraet_->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &td, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&atlas_)), "Atlas");
    Ptr<ID3D12Resource> hoch; void* z = nullptr; D3D12_RANGE nichts{};
    pruefe(geraet_->CreateCommittedResource(&hu, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&hoch)), "Atlas");
    pruefe(hoch->Map(0, &nichts, &z), "Atlas");
    std::memcpy(z, LockResource(LoadResource(ich, r)), zeile * g);
    hoch->Unmap(0, nullptr);
    D3D12_TEXTURE_COPY_LOCATION nach{atlas_.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, von{hoch.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    von.PlacedFootprint = {0, {DXGI_FORMAT_R8G8B8A8_UNORM, g, g, 1, zeile}};
    liste_->CopyTextureRegion(&nach, 0, 0, 0, &von, nullptr);
    auto w = wechsel(atlas_.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    liste_->ResourceBarrier(1, &w);
    pruefe(liste_->Close(), "Atlas");
    ID3D12CommandList* l[]{liste_.Get()};
    schlange_->ExecuteCommandLists(1, l);
    pruefe(schlange_->Signal(zaun_.Get(), ++marke_), "Atlas");
    bilder_[0].marke = marke_;
    warten();
    geraet_->CreateShaderResourceView(atlas_.Get(), nullptr, srv_->GetCPUDescriptorHandleForHeapStart());
}

void Zeichner::warten() {
    if (zaun_ && zaun_->GetCompletedValue() < marke_ && SUCCEEDED(zaun_->SetEventOnCompletion(marke_, ereignis_))) WaitForSingleObject(ereignis_, 2000);
}
void Zeichner::groesseNeu() { warten(); kopie_.Reset(); weich_[0].Reset(); weich_[1].Reset(); breite_ = hoehe_ = 0; }

void Zeichner::texturen(UINT b, UINT h) {
    groesseNeu();
    auto srv = srv_->GetCPUDescriptorHandleForHeapStart(); auto rtv = rtv_->GetCPUDescriptorHandleForHeapStart(); rtv.ptr += static_cast<SIZE_T>(rtvSchritt_) * kBilder;
    D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT};
    for (int i = 0; i < 3; ++i) {
        const bool voll = i == 0;
        D3D12_RESOURCE_DESC d{D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, voll ? b : std::max(1u, b / 4), voll ? h : std::max(1u, h / 4), 1, 1, format_, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN,
                              voll ? D3D12_RESOURCE_FLAG_NONE : D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET};
        auto& t = voll ? kopie_ : weich_[i - 1];
        pruefe(geraet_->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&t)), "Blur");
        srv.ptr += srvSchritt_; geraet_->CreateShaderResourceView(t.Get(), nullptr, srv);
        if (!voll) { geraet_->CreateRenderTargetView(t.Get(), nullptr, rtv); rtv.ptr += rtvSchritt_; }
    }
    breite_ = b; hoehe_ = h;
}

int Zeichner::knopfGefunden() {
    if (!probeMarke_ || zaun_->GetCompletedValue() < probeMarke_) return 0;
    probeMarke_ = 0;
    const bool zehn = format_ == DXGI_FORMAT_R10G10B10A2_UNORM, bgr = format_ == DXGI_FORMAT_B8G8R8A8_UNORM || format_ == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    if (!zehn && !bgr && format_ != DXGI_FORMAT_R8G8B8A8_UNORM && format_ != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) return 0;
    void* z = nullptr; const D3D12_RANGE alles{0, kZeile * kFrage}, nichts{};
    if (FAILED(probe_->Map(0, &alles, &z))) return 0;
    UINT treffer = 0, eimer = 0, raus = 0;
    for (UINT y = 0; y < kFrage; ++y) for (UINT x = 0; x < kFrage; ++x) {
        UINT32 w; std::memcpy(&w, static_cast<const BYTE*>(z) + y * kZeile + x * 4, 4);
        int f[3];
        for (int i = 0; i < 3; ++i) f[i] = zehn ? static_cast<int>((w >> (10 * i) & 1023) * 255 + 511) / 1023 : static_cast<int>(w >> (8 * (bgr ? 2 - i : i)) & 255);
        auto ist = [&](unsigned marke) { for (int i = 0; i < 3; ++i) if (std::abs(f[i] - static_cast<int>(marke >> (16 - 8 * i) & 255)) > 1) return false; return true; };
        eimer += ist(design::kMarkeEimer); raus += ist(design::kMarkeRaus);
        for (const unsigned marke : {design::kMarke, design::kMarkeDunkel, design::g_marken[0], design::g_marken[1], design::g_marken[2], design::g_marken[3]}) {
            if (ist(marke)) { ++treffer; break; }
        }
    }
    probe_->Unmap(0, &nichts);
    return treffer > kFrage * kFrage / 8 ? 1 : eimer > kFrage * kFrage / 8 ? 2 : raus > kFrage * kFrage / 8 ? 3 : 0;  // der Rest ist Schrift und Rand, in einer Ecke auch der Nachbar
}

void Zeichner::zeichnen(IDXGISwapChain3* kette, const Leinwand& l, bool unscharf) {
    if (l.stuecke.empty() && !frage_.offen) return;
    Ptr<ID3D12Resource> ziel;
    pruefe(kette->GetBuffer(kette->GetCurrentBackBufferIndex(), IID_PPV_ARGS(&ziel)), "Game picture");
    const auto d = ziel->GetDesc();
    if (d.Format != format_) throw std::runtime_error("Picture format changed");
    if (unscharf) frage_.offen = false;
    if (unscharf && (breite_ != d.Width || hoehe_ != d.Height)) texturen(static_cast<UINT>(d.Width), d.Height);

    nr_ = (nr_ + 1) % kBilder;
    auto& b = bilder_[nr_];
    if (zaun_->GetCompletedValue() < b.marke) {
        pruefe(zaun_->SetEventOnCompletion(b.marke, ereignis_), "Fence");
        if (WaitForSingleObject(ereignis_, 2000) != WAIT_OBJECT_0) throw std::runtime_error("Graphics card not responding");
    }
    pruefe(b.speicher->Reset(), "Command memory"); pruefe(liste_->Reset(b.speicher.Get(), pso_.Get()), "Command list");
    const UINT n = static_cast<UINT>(std::min<size_t>(l.stuecke.size(), kMax));
    std::memcpy(b.ziel, l.stuecke.data(), n * sizeof(Leinwand::Stueck));

    auto rtv = [&](UINT i) { auto h = rtv_->GetCPUDescriptorHandleForHeapStart(); h.ptr += static_cast<SIZE_T>(rtvSchritt_) * i; return h; };
    auto srv = [&](UINT i) { auto h = srv_->GetGPUDescriptorHandleForHeapStart(); h.ptr += static_cast<UINT64>(srvSchritt_) * i; return h; };
    const auto kRT = D3D12_RESOURCE_STATE_RENDER_TARGET, kLesen = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    auto barriere = [&](ID3D12Resource* r, D3D12_RESOURCE_STATES x, D3D12_RESOURCE_STATES y) { auto w = wechsel(r, x, y); liste_->ResourceBarrier(1, &w); };
    auto flaeche = [&](UINT w, UINT h) {
        D3D12_VIEWPORT v{0, 0, static_cast<float>(w), static_cast<float>(h), 0, 1}; D3D12_RECT r{0, 0, static_cast<LONG>(w), static_cast<LONG>(h)};
        liste_->RSSetViewports(1, &v); liste_->RSSetScissorRects(1, &r);
    };
    ID3D12DescriptorHeap* heaps[]{srv_.Get()};
    liste_->SetDescriptorHeaps(1, heaps); liste_->SetGraphicsRootSignature(wurzel_.Get());
    liste_->SetGraphicsRootDescriptorTable(1, srv(0));
    liste_->SetGraphicsRootDescriptorTable(3, srv(4));
    liste_->SetGraphicsRootDescriptorTable(4, srv(5));
    auto hochladen = [&](const std::uint32_t* bild, unsigned nr, unsigned& schon, UINT ab, UINT w, UINT h, UINT x, UINT y) {
        if (!bild || nr == schon) return;
        std::memcpy(static_cast<char*>(b.karteZiel) + ab, bild, static_cast<size_t>(w) * h * 4);
        D3D12_TEXTURE_COPY_LOCATION nach{karte_.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, von{b.karte.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
        von.PlacedFootprint = {ab, {DXGI_FORMAT_R8G8B8A8_UNORM, w, h, 1, w * 4}};
        barriere(karte_.Get(), kLesen, D3D12_RESOURCE_STATE_COPY_DEST);
        liste_->CopyTextureRegion(&nach, x, y, 0, &von, nullptr);
        barriere(karte_.Get(), D3D12_RESOURCE_STATE_COPY_DEST, kLesen);
        schon = nr;
    };
    hochladen(l.karte, l.karteNr, karteNr_, 0, kKarte, kKarte, 0, 0);
    hochladen(l.kacheln, l.kachelnNr, kachelnNr_, kKarte * kKarte * 4, kKarte, kKarte, kKarte, 0);
    hochladen(l.gross, l.grossNr, grossNr_, kKarte * kKarte * 8, kGrossB, kGrossH, 0, kKarte);

    if (unscharf) {
        barriere(ziel.Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE); barriere(kopie_.Get(), kLesen, D3D12_RESOURCE_STATE_COPY_DEST);
        liste_->CopyResource(kopie_.Get(), ziel.Get());
        barriere(kopie_.Get(), D3D12_RESOURCE_STATE_COPY_DEST, kLesen); barriere(ziel.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, kRT);
        const UINT w = std::max(1u, breite_ / 4), h = std::max(1u, hoehe_ / 4);
        flaeche(w, h); liste_->SetPipelineState(psoUnscharf_.Get()); liste_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        UINT quelle = 1;
        for (int i = 0; i < 4; ++i) {  // zweimal waagerecht + senkrecht
            auto* t = weich_[i & 1].Get();
            barriere(t, kLesen, kRT);
            auto r = rtv(kBilder + (i & 1)); liste_->OMSetRenderTargets(1, &r, FALSE, nullptr);
            const float k[4]{1.f * breite_, 1.f * hoehe_, i & 1 ? 0.f : 1.f / w, i & 1 ? 1.f / h : 0.f};
            liste_->SetGraphicsRoot32BitConstants(0, 4, k, 0); liste_->SetGraphicsRootDescriptorTable(2, srv(quelle));
            liste_->DrawInstanced(3, 1, 0, 0);
            barriere(t, kRT, kLesen);
            quelle = 2 + (i & 1);
        }
        liste_->SetPipelineState(pso_.Get());
        liste_->SetGraphicsRootDescriptorTable(2, srv(3));
    } else if (frage_.offen && !probeMarke_ && d.Width > kFrage && d.Height > kFrage) {
        // Kleinen Ausschnitt um den Klick lesen, bevor wir selbst etwas zeichnen
        if (!probe_) {
            D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_READBACK};
            D3D12_RESOURCE_DESC rd{D3D12_RESOURCE_DIMENSION_BUFFER, 0, kZeile * kFrage, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR};
            pruefe(geraet_->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&probe_)), "Memory");
        }
        const UINT px = static_cast<UINT>(std::clamp(frage_.x - static_cast<int>(kFrage / 2), 0, static_cast<int>(d.Width - kFrage)));
        const UINT py = static_cast<UINT>(std::clamp(frage_.y - static_cast<int>(kFrage / 2), 0, static_cast<int>(d.Height - kFrage)));
        barriere(ziel.Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE);
        D3D12_TEXTURE_COPY_LOCATION von{ziel.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, nach{probe_.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
        nach.PlacedFootprint = {0, {format_, kFrage, kFrage, 1, kZeile}};
        const D3D12_BOX stelle{px, py, 0, px + kFrage, py + kFrage, 1};
        liste_->CopyTextureRegion(&nach, 0, 0, 0, &von, &stelle);
        barriere(ziel.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, kRT);
        liste_->SetGraphicsRootDescriptorTable(2, srv(0));
        frage_.offen = false; probeMarke_ = marke_ + 1;
    } else {
        barriere(ziel.Get(), D3D12_RESOURCE_STATE_PRESENT, kRT);
        liste_->SetGraphicsRootDescriptorTable(2, srv(0));
    }
    UINT dx = 0, dy = 0;
    if (l.darunter.b > 0) {  // das Spielbild unter dem Fadenkreuz merken, bevor wir selbst etwas zeichnen
        auto von = [](float v, UINT64 ende) { return static_cast<UINT>(std::clamp(v, 0.f, static_cast<float>(ende))); };
        dx = von(l.darunter.x, d.Width); dy = von(l.darunter.y, d.Height);
        const D3D12_BOX stelle{dx, dy, 0, std::min(dx + kDarunter, von(l.darunter.x + l.darunter.b, d.Width)), std::min(dy + kDarunter, von(l.darunter.y + l.darunter.h, d.Height)), 1};
        if (stelle.right > dx && stelle.bottom > dy) {
            barriere(ziel.Get(), kRT, D3D12_RESOURCE_STATE_COPY_SOURCE); barriere(darunter_.Get(), kLesen, D3D12_RESOURCE_STATE_COPY_DEST);
            const D3D12_TEXTURE_COPY_LOCATION her{ziel.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, hin{darunter_.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
            liste_->CopyTextureRegion(&hin, 0, 0, 0, &her, &stelle);
            barriere(darunter_.Get(), D3D12_RESOURCE_STATE_COPY_DEST, kLesen); barriere(ziel.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, kRT);
        }
    }
    geraet_->CreateRenderTargetView(ziel.Get(), nullptr, rtv(nr_));
    auto r = rtv(nr_); liste_->OMSetRenderTargets(1, &r, FALSE, nullptr);
    flaeche(static_cast<UINT>(d.Width), d.Height);
    const float k[4]{static_cast<float>(d.Width), static_cast<float>(d.Height), static_cast<float>(dx), static_cast<float>(dy)};
    liste_->SetGraphicsRoot32BitConstants(0, 4, k, 0);
    liste_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    D3D12_VERTEX_BUFFER_VIEW v{b.daten->GetGPUVirtualAddress(), n * static_cast<UINT>(sizeof(Leinwand::Stueck)), sizeof(Leinwand::Stueck)};
    liste_->IASetVertexBuffers(0, 1, &v);
    liste_->DrawInstanced(4, n, 0, 0);
    barriere(ziel.Get(), kRT, D3D12_RESOURCE_STATE_PRESENT);
    pruefe(liste_->Close(), "Command list");
    ID3D12CommandList* ls[]{liste_.Get()};
    schlange_->ExecuteCommandLists(1, ls);
    pruefe(schlange_->Signal(zaun_.Get(), ++marke_), "Fence");
    b.marke = marke_;
}
