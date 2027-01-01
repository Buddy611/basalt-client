; Nachbau der beiden Minecraft-Stellen fuer probebild: gleiche Bytes wie in signaturen.h, dahinter nie ausgefuehrt
EXTERN attrappeRichtung:QWORD, attrappeAnzahl:QWORD
EXTERN attrappeBiom:PROC, attrappeGueltig:PROC, attrappeSchaden:PROC, attrappeFest:PROC, attrappeTon:PROC
EXTERN kisteText:PROC, kisteHinweis:PROC, kisteByte:PROC, kisteName:PROC, kisteListe:PROC
EXTERN handelEintrag:PROC, chatEintrag:PROC, chatOrtEintrag:PROC, itemText:PROC, itemAnhang:PROC, itemHoechstens:PROC
PUBLIC tabelleItem
PUBLIC tabelleHandel, tabelleHud
PUBLIC frageRahmen, rufeRahmen, dingRahmen
EXTERN stiftBeginn:PROC, stiftPunkt:PROC, stiftAus:PROC
EXTERN kameraOrt:PROC, kameraStrahl:PROC
PUBLIC tabelleKamera, tabelleRealm
PUBLIC tabelleAnsicht, tabelleFigur, tabelleKiste, tabelleHinweis, wertAnsicht, zaehlFigur
PUBLIC attrappeItems, attrappeWelt
PUBLIC tabelleKreuz, zaehlKreuz, attrappeKreuz, tabelleSicht, tabelleHell, attrappeSicht, attrappeHell, wertSicht, wertHell
.const
grad REAL4 0.0174532924
nameKreuz DB "textures/ui/cross_hair",0
ALIGN 8
tabelleKamera DQ 0, 0, attrappeOrt, 0, 0, 0
tabelleSicht DQ attrappeSicht
DQ 0, 0, 0, 0, 0, 0, 0, attrappeStrahl
tabelleRealm DQ 102 DUP(0), attrappeRealm
tabelleKreuz DQ attrappeKreuz
tabelleHell DQ attrappeHell
DQ 0
DQ attrappeHell
tabelleItem DQ 35 DUP(0), itemHoechstens, 17 DUP(0), attrappeItemText, 45 DUP(0)
tabelleHandel DQ attrappeHandel
tabelleHud DQ attrappeHud
tabelleAnsicht DQ attrappeAnsicht
tabelleFigur DQ attrappeFigur
DQ 0
tabelleRahmen DQ 93 DUP(0), attrappeNein, 230 DUP(0), attrappeRahmen
zeigerSprung DQ sprungRax
tabelleKiste DQ attrappeKiste
tabelleHinweis DQ attrappeHinweis
.data
dingRahmen DQ tabelleRahmen
wertAnsicht DWORD 0
zaehlFigur DWORD 0
wertSicht REAL4 1.0471976
wertHell REAL4 0.5
zaehlKreuz DWORD 0
ALIGN 8
.code
attrappeSicht PROC FRAME
    .endprolog
    movss xmm0, wertSicht
    movss REAL4 PTR [rdx], xmm0
    mov BYTE PTR [rdx+4], 1
    mov rax, rdx
    ret
    mov rcx, QWORD PTR [rcx+8]
    mov rax, QWORD PTR [rcx]
    minss xmm0, xmm1
    mulss xmm0, xmm6
    mulss xmm0, grad
    movss REAL4 PTR [rsi], xmm0
    mov al, 1
    mov BYTE PTR [rsi+4], al
    ret
attrappeSicht ENDP
attrappeRealm PROC FRAME
    .endprolog
    DB 056h,057h,048h,083h,0ECh,028h,048h,08Bh,081h,088h,016h,0,0,048h,085h,0C0h,074h,009h,080h,0B8h,098h,001h,0,0,0,074h,004h,031h,0C0h,0EBh,02Bh
    DB 048h,08Bh,070h,068h,048h,089h,0F1h,0E8h,0,0,0,0,085h,0C0h,075h,022h,081h,07Eh,04Ch,0FFh,0FFh,0FFh,07Fh,074h,023h,083h,07Eh,058h,0,040h,00Fh,095h,0C7h
    ret
attrappeRealm ENDP
attrappeOrt PROC FRAME
    .endprolog
    jmp kameraOrt
    DB 00Fh,028h,0F3h,048h,089h,0D6h,0C6h,042h,00Ch,000h
    DB 0F3h,00Fh,010h,045h,0D8h,0F2h,00Fh,010h,04Dh,0D0h,0F2h,00Fh,011h,00Eh,0F3h,00Fh,011h,046h,008h,080h,07Eh,00Ch,000h,075h,004h,0C6h,046h,00Ch,001h
    ret
attrappeOrt ENDP
attrappeStrahl PROC FRAME
    .endprolog
    jmp kameraStrahl
    DB 04Ch,089h,0CBh,04Ch,089h,0C7h,048h,089h,0D6h,048h,08Bh,049h,008h,048h,08Bh,001h,048h,08Bh,040h,060h,0FFh,015h
    DB 08Bh,084h,024h,0BCh,0,0,0,089h,046h,008h,048h,08Bh,084h,024h,0B4h,0,0,0,048h,089h,006h,0C6h,046h,00Ch,001h
    ret
attrappeStrahl ENDP
attrappeHandel PROC FRAME
    .endprolog
    mov DWORD PTR [r8], 2
    ret
    DB 044h,039h,0F3h,00Fh,09Eh,045h,0FFh,048h,08Bh,047h,010h,048h,083h,07Fh,018h,010h,072h,003h,048h,08Bh,03Fh,048h,089h,07Dh,0E0h,048h,089h,045h,0E8h,048h,08Dh,055h,0E0h,04Ch,08Dh,045h,0FFh,048h,089h,0F1h
    call handelEintrag
    ret
attrappeHandel ENDP
attrappeHud PROC FRAME
    .endprolog
    mov rax, QWORD PTR [rsp+28h]
    mov DWORD PTR [rax], 2
    mov al, 1
    ret
    DB 041h,081h,0F8h,0DBh,0C3h,0D9h,001h,00Fh,084h,0,0,0,0
    DB 041h,081h,0F8h,0ACh,0E5h,033h,059h,00Fh,084h
    DD hudOrt - ($ + 4)
    DB 04Ch,08Dh,085h,0,0,0,0,048h,089h,0F1h
    call chatEintrag
    DB 0B0h,001h
    ret
hudOrt:
    DB 048h,08Dh,095h,080h,0,0,0,048h,089h,0F1h,049h,089h,0D8h
    call chatOrtEintrag
    DB 0E9h,0,0,0,0
attrappeHud ENDP
attrappeKreuz PROC FRAME
    .endprolog
    inc zaehlKreuz
    ret
    DB 048h,08Bh,006h,048h,08Bh,080h,0E8h,003h,000h,000h,048h,089h,0F1h,0FFh,015h,000h
    DB 000h,000h,000h,084h,0C0h,075h,044h,048h,08Bh,006h,048h,08Bh,080h,0A8h,004h,000h
    DB 000h,048h,089h,0F1h,0FFh,015h,000h,000h,000h,000h,048h,08Bh,008h,048h,08Bh,091h
    DB 0E8h,002h,000h,000h,048h,089h,0C1h,048h,089h,0D0h,0FFh,015h,000h,000h,000h,000h
    DB 084h,0C0h,075h,017h,048h,08Bh,006h,048h,08Bh,080h,0B8h,005h,000h,000h,048h,089h
    DB 0F1h,0FFh,015h,000h,000h,000h,000h,084h,0C0h,074h,01Bh
    movups xmm0, XMMWORD PTR nameKreuz
    ret
    DB 048h,08Bh,006h,048h,08Bh,080h,0F0h,005h,0,0,048h,08Dh,095h,018h,004h,0,0,048h,089h,0F1h,0FFh,015h,0,0,0,0,048h,08Bh,006h,048h,08Bh,080h
    DB 0F2h,00Fh,010h,050h,050h,00Fh,059h,0D1h,00Fh,05Ch,0D0h,0F3h,00Fh,05Bh,0C2h
attrappeKreuz ENDP
attrappeHell PROC FRAME
    .endprolog
    movss xmm0, wertHell
    ret
    DB 048h,08Bh,001h,048h,08Bh,040h,008h,048h,08Dh,054h,024h,028h,041h,0B8h,032h,0,0,0,0FFh,015h,0,0,0,0
    DB 048h,08Bh,04Ch,024h,028h,048h,089h,0C8h,048h,08Bh,049h,008h,048h,08Bh,089h,038h,002h,0,0,048h,085h,0C9h,075h,0EDh,0F3h,00Fh,010h,040h,018h
    ret
attrappeHell ENDP
attrappeRest PROC FRAME
    .endprolog
    ret
    DB 048h,08Bh,086h,048h,002h,000h,000h,048h,08Bh,08Eh,050h,002h,000h,000h,0F3h,00Fh
    DB 010h,079h,01Ch,00Fh,057h,0C0h,0F3h,00Fh,010h,070h,008h
    DB 048h,08Bh,08Eh,068h,011h,000h,000h,048h,08Bh,001h,048h,08Bh,080h,098h,000h,000h
    DB 000h,0FFh,015h,000h,000h,000h,000h,048h,085h,0C0h,00Fh,084h,000h,000h,000h,000h
    DB 080h,0B8h,099h,002h,000h,000h,000h,00Fh,085h,000h,000h,000h,000h,048h,08Bh,088h
    DB 058h,002h,000h,000h,0F3h,00Fh,010h,005h,000h,000h,000h,000h,0F3h,00Fh,010h,049h
    DB 004h
    DB 048h,08Bh,09Eh,0F0h,001h,000h,000h,048h,08Bh,0B6h,0F8h,001h,000h,000h,048h,085h
    DB 0F6h,074h,02Bh,0F0h,0FFh,04Eh,008h,075h,025h,048h,08Bh,006h,048h,08Bh,000h,048h
    DB 089h,0F1h,0FFh,015h,000h,000h,000h,000h,0F0h,0FFh,04Eh,00Ch,075h,010h,048h,08Bh
    DB 006h,048h,08Bh,040h,008h,048h,089h,0F1h,0FFh,015h,000h,000h,000h,000h,048h,08Bh
    DB 003h,048h,08Bh,040h,068h,048h,089h,0D9h,0FFh,015h,000h,000h,000h,000h,048h,089h
    DB 0C6h,04Ch,08Dh,044h,024h,020h,048h,089h,0F9h,048h,089h,0C2h
    call attrappeGueltig
    DB 084h,0C0h,074h,02Eh,048h,08Dh,07Ch,024h,020h,048h,089h,0F1h,048h,089h,0FAh
    call attrappeBiom
    DB 048h,08Bh,09Eh,0F0h,001h,000h,000h,048h,08Bh,0B6h,0F8h,001h,000h,000h,048h,085h
    DB 0F6h,074h,02Bh,0F0h,0FFh,04Eh,008h,075h,025h,048h,08Bh,006h,048h,08Bh,000h,048h
    DB 089h,0F1h,0FFh,015h,000h,000h,000h,000h,0F0h,0FFh,04Eh,00Ch,075h,010h,048h,08Bh
    DB 006h,048h,08Bh,040h,008h,048h,089h,0F1h,0FFh,015h,000h,000h,000h,000h,048h,08Bh
    DB 003h,048h,08Bh,040h,068h,048h,089h,0D9h,0FFh,015h,000h,000h,000h,000h,048h,089h
    DB 0C6h,04Ch,08Dh,044h,024h,020h,048h,089h,0F9h,048h,089h,0C2h
    call attrappeGueltig
    DB 084h,0C0h,074h,02Eh,048h,08Dh,07Ch,024h,020h,048h,089h,0F1h,048h,089h,0FAh
    call attrappeBiom
    DB 048h,081h,0C1h,090h,001h,000h,000h,041h,00Fh,010h,000h,00Fh,029h,045h,0B0h,048h
    DB 08Dh,055h,0B0h,048h,089h,04Dh,0C8h
    call attrappeGueltig
    ret
attrappeRest ENDP
; Items, Effekte, Weltname, Karte
attrappeItems PROC FRAME
    .endprolog
    ret
; kFach
    DB 048h,08Bh,008h,04Ch,08Bh,041h,038h,048h,089h,0C1h,089h,0FAh,04Ch,089h,0C0h,0FFh
    DB 015h
; kSchaden
    DB 048h,089h,0F9h
    call attrappeSchaden
    DB 048h,085h,0C0h,074h,00Bh,00Fh,0BFh,040h,008h,00Fh,057h,0F6h,0F3h,00Fh,02Ah,0F0h
    ret
attrappeItems ENDP
attrappeWelt PROC FRAME
    .endprolog
    ret
; kRuestung
    DB 048h,08Bh,051h,008h,08Bh,041h,010h,048h,08Bh,04Ah,048h,04Ch,08Bh,042h,050h,049h
    DB 029h,0C8h,049h,0C1h,0E8h,003h,041h,0FFh,0C8h,041h,081h,0E0h,0A9h,041h,061h,0B0h
    DB 04Eh,08Dh,00Ch,0C1h,048h,08Bh,04Ah,068h,00Fh,01Fh,040h,000h,04Dh,08Bh,001h,049h
    DB 083h,0F8h,0FFh,00Fh,084h,000h,000h,000h,000h,049h,0C1h,0E0h,005h,04Eh,08Dh,00Ch
    DB 001h,042h,081h,07Ch,001h,008h,0A9h,041h,061h,0B0h,075h,000h,04Ch,001h,0C1h,048h
    DB 039h,04Ah,070h,074h,000h,048h,08Bh,049h,010h,048h,085h,0C9h,074h,000h,089h,0C2h
    DB 081h,0E2h,0FFh,0FFh,003h,000h,041h,089h,0D0h,041h,0C1h,0E8h,00Bh,04Ch,08Bh,049h
    DB 008h,04Ch,08Bh,051h,010h,04Dh,029h,0CAh,049h,0C1h,0FAh,003h,04Dh,039h,0D0h,073h
    DB 000h,04Fh,08Bh,004h,0C1h,04Dh,085h,0C0h,074h,000h,081h,0E2h,0FFh,007h,000h,000h
    DB 025h,000h,000h,0FCh,0FFh,041h,08Bh,014h,090h,031h,0D0h,03Dh,0FEh,0FFh,003h,000h
    DB 077h,000h,048h,08Bh,041h,050h,089h,0D1h,0C1h,0E9h,004h,081h,0E1h,0F8h,03Fh,000h
    DB 000h,048h,08Bh,004h,008h,048h,085h,0C0h,074h,000h,081h,0E2h,0FFh,0FFh,003h,000h
    DB 083h,0E2h,07Fh,0C1h,0E2h,004h,048h,08Bh,044h,010h,008h
; kHaltbarkeit
    DB 048h,08Bh,001h,048h,08Bh,080h,018h,001h,000h,000h,0FFh,015h,000h,000h,000h,000h
    DB 066h,085h,0C0h,00Fh,08Eh,000h,000h,000h,000h,048h,08Bh,04Eh,010h,048h,085h,0C9h
    DB 074h,000h,048h,08Dh,005h
; kItemName
    DB 048h,08Bh,081h,088h,001h,000h,000h,048h,085h,0C0h,074h,008h,048h,005h,090h,000h
    DB 000h,000h,0EBh,00Ah,048h,081h,0C1h,0D0h,000h,000h,000h,048h,089h,0C8h
; kHand
    DB 048h,08Bh,001h,048h,08Bh,080h,068h,002h,000h,000h,0FFh,015h,000h,000h,000h,000h
    DB 0EBh,05Eh
; kInventar
    DB 048h,08Bh,089h,0F8h,005h,000h,000h,048h,08Bh,089h,0B8h,000h,000h,000h,048h,08Bh
    DB 011h,04Ch,08Bh,082h,098h,001h,000h,000h,048h,089h,0C2h,04Ch,089h,0C0h,0FFh,015h
; kEffekte
    DB 048h,08Dh,00Ch,052h,048h,08Bh,014h,0C8h,048h,08Bh,04Ch,0C8h,008h,048h,039h,0CAh
    DB 074h,000h,044h,08Bh,005h,000h,000h,000h,000h,048h,081h,0C2h,0A8h,000h,000h,000h
; kEffektFelder
    DB 041h,089h,040h,004h,045h,089h,070h,008h,041h,0C6h,040h,00Ch,001h,041h,089h,058h
    DB 010h,041h,0C6h,040h,014h,001h,045h,089h,060h,018h,041h,0C6h,040h,01Ch,001h,08Bh
    DB 085h,000h,000h,000h,000h,041h,089h,040h,020h
; kWeltName
    DB 048h,08Bh,0B8h,000h,002h,000h,000h,048h,08Bh,007h,048h,08Bh,080h,070h,005h,000h
    DB 000h,048h,089h,0F9h,0FFh,015h,000h,000h,000h,000h,04Ch,08Dh,088h,0B0h,002h,000h
    DB 000h,048h,08Dh,09Eh,000h,000h,000h,000h,04Ch,039h,0CBh
; kGrenzen
    DB 08Bh,04Ch,024h,024h,00Fh,0BFh,050h,038h,039h,0D1h,00Fh,08Dh,000h,000h,000h,000h
    DB 00Fh,0BFh,050h,03Ah,039h,0D1h,00Fh,08Ch
; kStueck
    DB 048h,08Bh,007h,048h,08Bh,080h,048h,001h,000h,000h,048h,08Dh,054h,024h,000h,048h
    DB 089h,0F9h,0FFh,015h,000h,000h,000h,000h,048h,085h,0C0h,074h,029h,08Bh,04Ch,024h
    DB 000h,08Bh,054h,024h,000h,083h,0E1h,00Fh,083h,0E2h,00Fh,0C1h,0E2h,005h,048h,001h
    DB 0C2h,048h,08Bh,040h,058h,00Fh,0B7h,080h,0C8h,000h,000h,000h,066h,003h,084h,04Ah
    DB 068h,00Ch,000h,000h
; kGeladen
    DB 048h,08Bh,085h,000h,000h,000h,000h,048h,085h,0C0h,074h,028h,00Fh,0B6h,080h,0F0h
    DB 000h,000h,000h,03Ch,00Bh
; kFarbe
    DB 048h,08Bh,001h,048h,08Bh,040h,010h,048h,08Dh,095h,000h,000h,000h,000h,0FFh,015h
    DB 000h,000h,000h,000h,090h,048h,089h,0C6h,048h,089h,0C1h
    call attrappeFest
    DB 090h,048h,089h,0C3h,048h,085h,0C0h,074h,07Bh,00Fh,0B6h,04Bh,010h
    call attrappeTon
    DB 090h,048h,08Bh,008h,04Ch,08Bh,051h,008h
; kFarbeSelbst
    DB 048h,08Bh,04Eh,068h,048h,08Bh,001h,048h,08Bh,080h,008h,004h,000h,000h,04Ch,08Bh
    DB 015h,000h,000h,000h,000h,048h,089h,074h,024h,020h,048h,08Dh,095h,000h,000h,000h
    DB 000h,04Ch,08Bh,085h,000h,000h,000h,000h,04Ch,08Dh,08Dh
    ret
attrappeWelt ENDP
; Freelook, angesehener Block, Spielerliste, Shulkerkisten
attrappeAnsicht PROC FRAME
    .endprolog
    mov eax, wertAnsicht
    ret
; kAnsicht
    DB 048h,08Bh,001h,048h,08Bh,040h,008h,048h,08Dh,054h,024h,000h,041h,0B8h,003h,000h
    DB 000h,000h,0FFh,015h,000h,000h,000h,000h,048h,08Bh,04Ch,024h,000h,048h,089h,0C8h
    DB 048h,08Bh,049h,008h,048h,08Bh,089h,000h,000h,000h,000h,048h,085h,0C9h,075h,000h
    DB 08Bh,040h,018h
    ret
attrappeAnsicht ENDP
attrappeRahmen PROC FRAME
    .endprolog
    mov eax, 1
    ret
; kRahmenWert
    DB 041h,0B8h,013h,000h,000h,000h,0FFh,015h,000h,000h,000h,000h,048h,08Bh,044h,024h
    DB 030h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,048h,089h,0C1h
    DB 048h,08Bh,040h,008h,048h,08Bh,080h,038h,002h,000h,000h,048h,085h,0C0h,075h,000h
    DB 0B8h,002h,000h,000h,000h,080h,079h,010h,001h
    ret
attrappeRahmen ENDP
sprungRax PROC FRAME
    .endprolog
    jmp rax
sprungRax ENDP
attrappeNein PROC FRAME
    .endprolog
    xor eax, eax
    ret
attrappeNein ENDP
nichts PROC FRAME
    .endprolog
    ret
nichts ENDP
; "Hat dieser Block einen Rahmen?" (kWeltFrage). rcx = Maler, darin bei 1168h das Spiel
pruefeRahmen PROC FRAME
    push rdi
    .pushreg rdi
    push r14
    .pushreg r14
    sub rsp, 48h
    .allocstack 48h
    .endprolog
    mov rdi, rcx
    mov rcx, [rcx+1168h]
    mov rax, [rcx]
    mov rax, [rax+4A8h]
    call QWORD PTR [zeigerSprung]
    mov rcx, [rax]
    mov rdx, [rcx+2E8h]
    DB 048h,089h,0C1h,048h,089h,0D0h
    call QWORD PTR [zeigerSprung]
    DB 084h,0C0h,00Fh,085h
    DD ohne - ($+4)
    lea r14, [rdi+1170h]
    lea rcx, [rsp+38h]
    DB 04Ch,089h,0F2h
    call nichts
    mov al, 1
    jmp fertig
ohne:
    xor eax, eax
fertig:
    add rsp, 48h
    pop r14
    pop rdi
    ret
pruefeRahmen ENDP
; Minecrafts eigenes Zeichnen: hier nur die Muster
malenRahmen PROC FRAME
    .endprolog
    mov eax, 1
    ret
    DB 048h,08Bh,07Ah,028h,048h,08Bh,005h,000h,000h,000h,000h
    DB 048h,08Bh,09Fh,0B0h,000h,000h,000h,04Ch,08Dh,0A3h,0CCh,001h,000h,000h,0F2h,00Fh,010h,086h,060h,006h,000h,000h,00Fh,057h,005h,000h,000h,000h,000h
    DB 0F3h,00Fh,010h,08Dh,05Ch,001h,000h,000h,048h,089h,0D9h
    call stiftPunkt
    DB 048h,08Bh,047h,030h,00Fh,010h,005h,000h,000h,000h,000h,00Fh,011h,000h,0C6h,040h,010h,001h,0C6h,085h,048h,001h,000h,000h,000h,048h,081h,0C6h,0F0h,010h,000h,000h,04Ch,08Dh,08Dh,030h,001h,000h,000h,048h,089h,0F9h,048h,089h,0DAh,049h,089h,0F0h
    call stiftAus
    ret
malenRahmen ENDP
; rcx = Maler, rdx = Kontext. 1 = Minecraft hat seinen Rahmen gezeichnet
rufeRahmen PROC FRAME
    push rbx
    .pushreg rbx
    push rdi
    .pushreg rdi
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    mov rbx, rcx
    mov rdi, rdx
    call pruefeRahmen
    movzx eax, al
    test al, al
    je weg
    mov [rsp+20h], r14
    DB 048h,089h,0D9h,048h,089h,0FAh,04Dh,089h,0F8h,049h,089h,0F1h
    call malenRahmen
weg:
    add rsp, 38h
    pop rdi
    pop rbx
    ret
rufeRahmen ENDP
; kWeltBeginn, laeuft wirklich
ALIGN 16
beginnRahmen PROC FRAME
    push rsi
    .pushreg rsi
    push rdi
    .pushreg rdi
    push rbp
    .pushreg rbp
    push rbx
    .pushreg rbx
    sub rsp, 38h
    .allocstack 38h
    .endprolog
    DB 048h,08Bh,005h,000h,000h,000h,000h,048h,031h,0E0h,048h,089h,044h,024h,030h,080h,0B9h,0A0h,002h,000h,000h,000h,00Fh,085h,000h,000h,000h,000h
    DB 048h,089h,0CEh,080h,0B9h,055h,002h,000h,000h,000h,00Fh,085h,000h,000h,000h,000h,044h,089h,0CFh,044h,089h,0C3h,00Fh,0B6h,0ACh,024h,080h,000h,000h,000h
    mov rcx, rsi
    mov edx, ebx
    mov r8d, edi
    call stiftBeginn
    add rsp, 38h
    pop rbx
    pop rbp
    pop rdi
    pop rsi
    ret
beginnRahmen ENDP
; Fragt wie Minecraft vor seinem eigenen Rahmen. 1 = Rahmen wird gezeichnet
frageRahmen PROC FRAME
    push rdi
    .pushreg rdi
    sub rsp, 20h
    .allocstack 20h
    .endprolog
    mov edi, 1
; kRahmenFrage
    lea rax, dingRahmen
    DB 048h,08Bh,008h,048h,08Bh,091h,020h,00Ah,000h,000h,048h,089h,0C1h,048h,089h,0D0h
    call QWORD PTR [zeigerSprung]
    DB 040h,084h,0FFh,00Fh,084h,000h,000h,000h,000h,083h,0F8h,001h,040h,00Fh,094h,0C7h
    movzx eax, dil
    add rsp, 20h
    pop rdi
    ret
frageRahmen ENDP
attrappeFigur PROC FRAME
    .endprolog
    cmp rdx, 4321h          ; zweite Angabe muss ankommen, sonst zaehlt es nicht
    jne falsch
    inc zaehlFigur
falsch:
    ret
; kFigur
    DB 080h,0B9h,088h,000h,000h,000h,000h,075h,008h,048h,089h,0F1h,0E8h,000h,000h,000h
    DB 000h,048h,08Dh,07Eh,008h,048h,089h,0F9h,0E8h,000h,000h,000h,000h,084h,0C0h,074h
    DB 000h,048h,08Bh,00Fh,0E8h,000h,000h,000h,000h,048h,08Bh,008h,048h,08Bh,001h,048h
    DB 08Bh,040h,028h,0FFh,015h,000h,000h,000h,000h,048h,085h,0C0h,074h,000h,048h,089h
    DB 0C7h,048h,08Dh,048h,008h,0E8h,000h,000h,000h,000h,084h,0C0h,074h,000h,048h,08Dh
    DB 04Eh,050h,0C6h,044h,024h,02Fh,000h
    ret
attrappeFigur ENDP
attrappeZiel PROC FRAME
    .endprolog
    ret
; kZielLevel
    DB 048h,08Bh,001h,048h,08Bh,080h,078h,004h,000h,000h,0FFh,015h,000h,000h,000h,000h
    DB 048h,085h,0C0h,00Fh,084h,000h,000h,000h,000h,049h,089h,0C7h,048h,08Bh,086h,088h
    DB 001h,000h,000h
; kZiel
    DB 049h,08Bh,007h,048h,08Bh,080h,078h,00Ah,000h,000h,04Ch,089h,0F9h,0FFh,015h,000h
    DB 000h,000h,000h,090h,048h,083h,0C0h,020h,045h,084h,0E4h,00Fh,095h,044h,024h,020h
; kMaler
    DB 048h,08Bh,001h,048h,08Bh,080h,008h,005h,000h,000h,0FFh,015h,000h,000h,000h,000h
    DB 04Dh,085h,0F6h,00Fh,084h,000h,000h,000h,000h,048h,085h,0C0h,00Fh,084h,000h,000h
    DB 000h,000h,041h,080h,0BEh,099h,002h,000h,000h,000h,00Fh,085h,000h,000h,000h,000h
    DB 048h,089h,0BDh,000h,000h,000h,000h,048h,089h,085h,000h,000h,000h,000h,048h,08Bh
    DB 098h,088h,004h,000h,000h
    ret
attrappeZiel ENDP
attrappeForm PROC FRAME
    .endprolog
    ret
; kKamera
    DB 04Ch,08Dh,0A3h,000h,000h,000h,000h,0F2h,00Fh,010h,086h,060h,006h,000h,000h,00Fh
    DB 057h,005h,000h,000h,000h,000h,0B8h,000h,000h,000h,080h,033h,086h
; kForm
    DB 049h,08Bh,048h,068h,048h,08Bh,001h,048h,08Bh,040h,040h,048h,08Dh,095h,000h,000h
    DB 000h,000h,048h,089h,054h,024h,020h,04Ch,089h,0C2h,04Dh,089h,0C8h,04Dh,089h,0E1h
    DB 0FFh,015h
; kTeile
    DB 048h,083h,0ECh,038h,00Fh,028h,044h,024h,060h,048h,08Bh,001h,048h,08Bh,040h,038h
    DB 00Fh,011h,044h,024h,020h,0FFh,015h,000h,000h,000h,000h,0B0h,001h,048h,083h,0C4h
    DB 038h,0C3h
; kBeetRichtung, kBeetAnzahl
    mov r8, [r8+68h]
    mov rsi, attrappeRichtung
    mov [rbp+170h], rax
    movzx edx, word ptr [rax+128h]
    mov rax, [r8+1D8h]
    DB 04Ch,08Bh,050h,008h,045h,00Fh,0B6h,05Ah,019h,048h,089h,0C7h
    DB 041h,00Fh,0B6h,0F9h,0F3h,00Fh,02Ah,0F7h
    mov r9, attrappeAnzahl
    DB 048h,089h,0C1h,045h,084h,0DBh,075h
; kBlockName
    DB 048h,08Bh,043h,068h,048h,08Dh,0B0h,0F0h,000h,000h,000h,00Fh,0B6h,088h,000h,000h
    DB 000h,000h,085h,0C9h,04Ch,08Dh,08Dh
; kListe
    DB 048h,08Bh,08Eh,000h,002h,000h,000h,048h,08Bh,001h,048h,08Bh,080h,0F8h,009h,000h
    DB 000h,0FFh,015h,000h,000h,000h,000h,04Ch,08Bh,070h,008h,04Dh,08Bh,03Eh,0EBh
; kTagArt
    DB 04Ch,08Bh,024h,0C8h,049h,08Bh,004h,024h,048h,08Bh,040h,028h,04Ch,089h,0E1h,0FFh
    DB 015h,000h,000h,000h,000h,090h,03Ch,00Ah,075h
; kKasten
    DB 0BAh,0CFh,0B3h,0C1h,0BAh,0E8h,000h,000h,000h,000h,048h,089h,0C3h,044h,089h,0F0h
    DB 025h,0FFh,0FFh,003h,000h,089h,0C1h,0C1h,0E9h,00Bh,048h,08Bh,053h,008h,04Ch,08Bh
    DB 043h,010h,049h,029h,0D0h,049h,0C1h,0F8h,003h,04Ch,039h,0C1h,073h,000h,048h,08Bh
    DB 00Ch,0CAh,048h,085h,0C9h,074h,000h,025h,0FFh,007h,000h,000h,044h,089h,0F2h,081h
    DB 0E2h,000h,000h,0FCh,0FFh,08Bh,004h,081h,031h,0C2h,081h,0FAh,0FEh,0FFh,003h,000h
    DB 077h,000h,089h,0C1h,081h,0E1h,080h,0FFh,003h,000h,048h,08Bh,053h,050h,0C1h,0E9h
    DB 004h,083h,0E0h,07Fh,0C1h,0E0h,005h,048h,003h,004h,00Ah
; kMerkmale
    DB 0BAh,0F3h,026h,074h,0C6h,0E8h,000h,000h,000h,000h,044h,089h,0F1h,081h,0E1h,0FFh
    DB 0FFh,003h,000h,089h,0CAh,0C1h,0EAh,00Bh,04Ch,08Bh,040h,008h,04Ch,08Bh,048h,010h
    DB 04Dh,029h,0C1h,049h,0C1h,0F9h,003h,04Ch,039h,0CAh,073h,000h,049h,08Bh,014h,0D0h
    DB 048h,085h,0D2h,074h,000h,081h,0E1h,0FFh,007h,000h,000h,045h,089h,0F0h,041h,081h
    DB 0E0h,000h,000h,0FCh,0FFh,08Bh,00Ch,08Ah,041h,031h,0C8h,041h,081h,0F8h,0FEh,0FFh
    DB 003h,000h,077h,000h,089h,0CAh,081h,0E2h,080h,0FFh,003h,000h,04Ch,08Bh,040h,050h
    DB 0C1h,0EAh,004h,083h,0E1h,07Fh,048h,08Dh,004h,049h,0C1h,0E0h,003h,049h,003h,004h
    DB 010h
; kWesenArt
    DB 041h,083h,0E0h,07Fh,042h,081h,03Ch,080h,03Fh,001h,000h,000h
; kWerte
    DB 04Dh,089h,0C1h,049h,0C1h,0E1h,005h,04Fh,08Dh,004h,041h,04Ch,003h,041h,018h
; kRolle
    DD 068B75D48h
    DB 081h,0E2h,0FFh,0FFh,003h,000h,083h,0E2h,07Fh,048h,069h,0CAh,0B8h,005h,000h,000h
    DB 00Fh,0B6h,044h,008h,001h,048h,083h,0C4h,028h,0C3h
; kWeltArt
    DB 083h,0F8h,005h,075h,01Ch,048h,08Bh,089h,000h,002h,000h,000h,048h,08Bh,001h,048h
    DB 08Bh,080h,068h,004h,000h,000h,048h,08Bh,015h
; kWertJetzt
    DB 0C7h,043h,078h,000h,000h,0A0h,041h,066h,00Fh,06Fh,005h,000h,000h,000h,000h,0F3h
    DB 00Fh,07Fh,043h,068h,0F3h,00Fh,010h,04Bh,07Ch,048h,089h,0D9h
    ret
attrappeForm ENDP
attrappeItemText PROC FRAME
    .endprolog
    jmp itemText
; kItemText
    DB 048h,083h,07Dh,0C0h,000h,074h,00Dh,048h,08Dh,055h,0B0h,048h,089h,0F1h
    call itemAnhang
    ret
attrappeItemText ENDP
attrappeKiste PROC FRAME
    .endprolog
    jmp kisteText
; kKisteText
    DB 04Ch,089h,0CEh,048h,089h,0D7h,00Fh,0B6h,045h,070h,088h,044h,024h,020h,0E8h,000h
    DB 000h,000h,000h,048h,08Bh,057h,010h,048h,08Dh,07Dh,0B8h,048h,089h,0F9h,0E8h
    ret
attrappeKiste ENDP
attrappeHinweis PROC FRAME
    .endprolog
    jmp kisteHinweis
; kHinweis
    DB 049h,08Bh,041h,040h,080h,0B8h,080h,004h,000h,000h,000h,074h,007h,031h,0C0h,0E9h
    DB 000h,000h,000h,000h,048h,089h,0CEh,04Ch,089h,0C1h,04Ch,089h,0C3h,048h,089h,0D7h
    DB 04Dh,089h,0CFh,0E8h
; kHinweisText
    DB 04Ch,08Dh,07Eh,010h,04Ch,08Bh,046h,020h,048h,08Bh,07Eh,028h,04Dh,089h,0FCh,048h
    DB 083h,0FFh,010h,072h
    ret
attrappeHinweis ENDP
attrappeTagByte PROC FRAME
    .endprolog
    jmp kisteByte
; kTagByte
    DB 048h,08Dh,04Bh,040h,031h,0C0h,080h,07Bh,068h,001h,048h,00Fh,044h,0C1h
    ret
attrappeTagByte ENDP
attrappeTagText PROC FRAME
    .endprolog
    jmp kisteName
; kTagText
    DB 048h,08Dh,04Bh,040h,031h,0C0h,080h,07Bh,068h,008h,048h,00Fh,044h,0C1h
    ret
attrappeTagText ENDP
attrappeTagListe PROC FRAME
    .endprolog
    jmp kisteListe
; kTagListe
    DB 048h,08Dh,04Bh,040h,031h,0C0h,080h,07Bh,068h,009h,048h,00Fh,044h,0C1h
    ret
attrappeTagListe ENDP
END
