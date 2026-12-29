// Zeichnet Rechtecke über das fertige Spielbild (Direct3D 12).
#pragma once
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include "leinwand.h"

class Zeichner {
public:
    bool bereit() const { return pso_ != nullptr; }
    // Wirft bei Fehlern std::runtime_error
    void einrichten(IDXGISwapChain3* kette, ID3D12CommandQueue* schlange);
    void zeichnen(IDXGISwapChain3* kette, const Leinwand& l, bool unscharf);
    void fragen(int x, int y) { frage_ = {true, x, y}; }  // Liegt dort der Knopf „Basalt Client“ aus dem Pack?
    int knopfGefunden();      // einmal je Frage: 1 = Knopf „Basalt Client“, 2 = Löschfeld, 3 = „Quick Leave“, 0 = nichts
    void warten();        // bis die Grafikkarte fertig ist
    void groesseNeu();    // vor ResizeBuffers
    ID3D12CommandQueue* schlange() const { return schlange_.Get(); }

private:
    template <class T> using Ptr = Microsoft::WRL::ComPtr<T>;
    static constexpr UINT kMax = 6000, kBilder = 4;
    struct Bild { Ptr<ID3D12CommandAllocator> speicher; Ptr<ID3D12Resource> daten, karte; void *ziel = nullptr, *karteZiel = nullptr; UINT64 marke = 0; };
    void texturen(UINT b, UINT h);
    void atlasLaden();
    Ptr<ID3D12Device> geraet_;
    Ptr<ID3D12CommandQueue> schlange_;
    Ptr<ID3D12RootSignature> wurzel_;
    Ptr<ID3D12PipelineState> pso_, psoUnscharf_;
    Ptr<ID3D12DescriptorHeap> srv_, rtv_;
    Ptr<ID3D12GraphicsCommandList> liste_;
    Ptr<ID3D12Fence> zaun_;
    HANDLE ereignis_ = nullptr;
    UINT64 marke_ = 0;
    Bild bilder_[kBilder];
    UINT nr_ = 0, breite_ = 0, hoehe_ = 0, srvSchritt_ = 0, rtvSchritt_ = 0;
    DXGI_FORMAT format_ = DXGI_FORMAT_UNKNOWN;
    static constexpr UINT kFrage = 32, kZeile = 256;  // Kantenlänge des Ausschnitts, Bytes je Zeile
    struct { bool offen; int x, y; } frage_{};
    Ptr<ID3D12Resource> probe_;
    UINT64 probeMarke_ = 0;
    Ptr<ID3D12Resource> atlas_, kopie_, weich_[2], karte_, darunter_;
    static constexpr UINT kDarunter = 512;  // Kantenlänge, reicht für das größte Fadenkreuz
    static constexpr UINT kKarte = 256, kGrossB = 1024, kGrossH = 640;  // oben links Minimap, daneben Itembilder, darunter das große Bild
    unsigned karteNr_ = 0, kachelnNr_ = 0, grossNr_ = 0;  // zuletzt hochgeladen
};
