// Wird beim Laden an die Ore-UI-Seite (index.html) angehängt, siehe oreui.cpp. Hier steht das ganze Aussehen des Play-Bildschirms.
// Grau und Schwarz wie im Social-Menü, Weiß nur als Akzent. Es werden nur Farben geändert, Aufbau und Funktion bleiben original.
// Minecraft benennt seine Farbflächen lesbar (vanilla-<rolle>-<teil>). Gibt es eine Rolle nicht mehr, bleibt dort einfach das Original.
// Ansehen ohne Minecraft: python client/test/oreui/server.py
#pragma once

constexpr char kOreuiAnhang[] = R"BASALT(<style>
/* Kopfleiste: dunkel statt weiß */
.basalt .vanilla-neutral20-background,.basalt .vanilla-neutral20-background-interactive{background-color:#1e1e1f}
.basalt .vanilla-neutral20-background-interactive.hovered,.basalt .hovered .vanilla-neutral20-background-interactive{background-color:#48494a}
.basalt .vanilla-neutral20-background-interactive.pressed,.basalt .pressed .vanilla-neutral20-background-interactive{background-color:#242425}
.basalt .vanilla-neutral20-text,.basalt .vanilla-neutral20-text-interactive{color:#ffffff}
.basalt .vanilla-neutral20-shadow,.basalt .vanilla-neutral20-shadow-interactive{background-color:#000000}
.basalt .vanilla-neutral20-specular,.basalt .vanilla-neutral20-specular-interactive{border-color:rgba(255,255,255,.12)}
.basalt [data-testid="navigation-bar-layout-back-button"] img{filter:invert(1)}
/* Hauptknopf: weiß statt grün, der einzige helle Knopf */
.basalt .vanilla-primary-background-interactive{background-color:#e6e8eb}
.basalt .vanilla-primary-background-interactive.hovered,.basalt .hovered .vanilla-primary-background-interactive{background-color:#ffffff}
.basalt .vanilla-primary-background-interactive.pressed,.basalt .pressed .vanilla-primary-background-interactive{background-color:#b1b2b5}
.basalt .vanilla-primary-background-interactive.disabled,.basalt .disabled .vanilla-primary-background-interactive{background-color:#8c8d90}
.basalt .vanilla-primary-shadow-interactive{background-color:#8c8d90}
.basalt .vanilla-primary-text-interactive{color:#1e1e1f}
/* Was an oder ausgewählt ist (Schalter, Auswahl, Fortschritt): hell statt grün */
.basalt .vanilla-primary-background,.basalt .vanilla-primaryTint-background{background-color:#d0d1d4}
.basalt .vanilla-primary-text{color:#1e1e1f}
/* Nebenknöpfe: grau mit weißer Schrift */
.basalt .vanilla-secondary-background-interactive{background-color:#6f6f6f}
.basalt .vanilla-secondary-background-interactive.hovered,.basalt .hovered .vanilla-secondary-background-interactive{background-color:#858585}
.basalt .vanilla-secondary-background-interactive.pressed,.basalt .pressed .vanilla-secondary-background-interactive{background-color:#313233}
.basalt .vanilla-secondary-background-interactive.disabled,.basalt .disabled .vanilla-secondary-background-interactive{background-color:#313233}
.basalt .vanilla-secondary-shadow-interactive{background-color:#545454}
.basalt .vanilla-secondary-text-interactive{color:#ffffff}
.basalt .vanilla-secondary-text-interactive.disabled,.basalt .disabled .vanilla-secondary-text-interactive{color:#8c8d90}
.basalt .vanilla-secondary-specular-interactive{border-color:#aaaaaa}
/* Schwarze Symbole werden weiß. Bei den Welten gibt es in Knöpfen nur solche, sonst nur die bekannten (sonst würden Profilbilder verfärbt) */
.basalt-welten .vanilla-secondary-background-interactive img,.basalt .vanilla-secondary-background-interactive .basalt-dunkel,.basalt .vanilla-neutral20-background-interactive .basalt-dunkel,.basalt .vanilla-primary-background .basalt-an{filter:invert(1)}
.basalt .vanilla-secondary-icon{background-color:#ffffff}
.basalt .vanilla-primary-icon{background-color:#1e1e1f}
/* Große Flächen: genau die Farben des Originals. Sie stehen hier nur, damit Farbthemen sie mitfärben */
.basalt .vanilla-neutral-background,.basalt .vanilla-neutral-background-interactive,.basalt .vanilla-neutral80-background-select{background-color:#48494a}
.basalt .vanilla-neutral-background-interactive.hovered,.basalt .hovered .vanilla-neutral-background-interactive{background-color:#58585a}
.basalt .vanilla-neutral80-background,.basalt .vanilla-neutral-shadow{background-color:#313233}
.basalt .vanilla-secondary-shadow{background-color:#58585a}
.basalt .vanilla-neutral100-background{background-color:#1e1e1f}
/* Reiter und Weltkarten wie die Knöpfe im Hauptmenü: grau, helle Kante oben links, dunkle unten rechts */
.basalt .basalt-kante,.basalt .basalt-eintrag,.basalt .basalt-reihe,.basalt .basalt-server{transition:none}
.basalt .basalt-kante{border-width:.4rem;border-image-source:none;border-style:solid;border-color:#aaaaaa #545454 #545454 #aaaaaa;background-color:#6f6f6f}
.basalt .basalt-kante:hover{border-color:#ffffff;background-color:#7d7d7d}
.basalt .basalt-reiter{background-color:#1e1e1f!important;border-color:#000000!important}
/* Realms ohne Reklame: alles unter den Knöpfen oben ist Werbung für ein Abo */
.basalt-werbung{display:none}
/* Weltliste wie in Java */
.basalt .basalt-reihe{width:66rem;align-self:center;margin-bottom:.4rem;border-image-source:none;border:.2rem solid rgba(0,0,0,0);background-color:rgba(0,0,0,.45)}
.basalt .basalt-reihe:hover{border-color:#ffffff;background-color:#000000}
.basalt .basalt-eintrag{border-image-source:none;border-color:rgba(0,0,0,0);background-color:rgba(0,0,0,0)}
.basalt .basalt-reihe .vanilla-neutral80-background{background-color:rgba(0,0,0,0);border-color:rgba(0,0,0,0);padding-left:0}
.basalt .basalt-reihe .vanilla-neutral80-text{color:#a8a8a8}
/* Serverliste: jede Zeile bekommt beim Draufzeigen den weißen Rahmen */
.basalt .basalt-server{border:.2rem solid rgba(0,0,0,0)}
.basalt .basalt-server:hover{border-color:#ffffff}
.basalt-vorlagen{text-align:center}
/* Servers: zugeklappte Zeile für die vorgegebenen Server */
.basalt-klappe{margin:.8rem 1.6rem 0 1.6rem;padding:.9rem .8rem;background-color:#6f6f6f;border:.2rem solid;border-color:#aaaaaa #545454 #545454 #aaaaaa;color:#ffffff;font-size:1.4rem;cursor:pointer}
.basalt-klappe:hover{background-color:#7d7d7d;border-color:#ffffff}
</style><script>
(function(){
  var ohneWerbung=@OHNE_WERBUNG@, engine=window.engine, realms=false, servers=false;
  // Minecrafts Browser kann weniger als Chrome: kein :not(), keine Nachbar-Eigenschaften (nextElementSibling …), kein getAttribute("style").
  // Deshalb nur Befehle benutzen, die die Originalseite selbst benutzt (children, parentElement, classList, style.xyz).
  var welt=false, vorlagen=null, takt=0, alt={}, neueSeite=false;
  var offen=false, letzte=null, paare=[];  // vorgegebene Server: ausgeklappt?, echte Daten, Empfänger der Seite
  // Alle Menüs grau: Einstellungen, Erfolge, Profil, Social, Benachrichtigungen, Realms, Marketplace-Suche …
  // Original bleiben alle Seiten, auf denen man kauft oder ein Abo wählt, und die Seiten vor der Anmeldung.
  function setze(pfad){
    var b=document.body, an=!/purchase|gifting|plan-picker|pdp|\/redeem|subscription|sign-in|msa-profile|account-unlink/.test(pfad);
    realms=/^\/play\/realms/.test(pfad); servers=/^\/play\/servers/.test(pfad);
    welt=/^\/(create-new-world|edit-world)(\/|$)/.test(pfad);
    b.classList[an?"add":"remove"]("basalt");
    b.classList[/^\/(play|create-new-world|edit-world|start-from-template)(\/|$)/.test(pfad)?"add":"remove"]("basalt-welten");
  }
  function anzahl(d){ return d&&d.featuredExperiences&&d.creatorExperiences?d.featuredExperiences.length+d.creatorExperiences.length:0; }
  // Servers: die vorgegebenen Listen („Featured“, „Creator“) zugeklappt leer weitergeben. Eigene Server kommen aus einer anderen Liste.
  function leeren(d){
    try{
      if(offen||!anzahl(d)) return d;
      var n={};
      for(var k in d) n[k]=typeof d[k]==="function"?d[k].bind(d):d[k];
      // Bei Länge 0 meldet die Seite „Something went wrong“. Länge -1 zählt überall als leer, löst die Meldung aber nicht aus.
      n.featuredExperiences={length:-1}; n.creatorExperiences={length:-1};
      return n;
    }catch(x){ return d; }
  }
  // Worlds: Minecraft zeigt dort auch große Server als „LAN world“. Echte Welten im Heimnetz haben höchstens ein paar Dutzend Plätze.
  function ohneServer(d){
    try{
      if(!d||!d.lanWorlds) return d;
      var n={}, k, i, w=[];
      for(i=0;i<d.lanWorlds.length;i++) if(d.lanWorlds[i]&&!(d.lanWorlds[i].capacity>100)) w.push(d.lanWorlds[i]);
      if(w.length===d.lanWorlds.length) return d;
      for(k in d) n[k]=typeof d[k]==="function"?d[k].bind(d):d[k];
      n.lanWorlds=w;
      return n;
    }catch(x){ return d; }
  }
  function listenLeeren(){
    // Die neue Server-Seite versteckt eigene Server hinter „My servers“. Schalter auf „aus“ beantworten -> ältere Seite mit eigenen Servern in der Liste.
    var trigger=engine.trigger;
    engine.trigger=function(n,id,schalter){
      if(n==="query:subscribe/core.flightingToggle"&&schalter==="mc-servers-tab-v2") alt[id]=alt[id]||{};
      // „Create new world“ führt sonst erst auf die Marketplace-Seite „Create from…“. Die ist jetzt über „Templates & Marketplace“ erreichbar.
      if(n==="core:router:push"&&/^\/start-from-template/.test(String(id&&id.pathname||id))) return trigger.call(engine,n,"/create-new-world");
      return trigger.apply(engine,arguments);
    };
    vorlagen=function(){ trigger.call(engine,"core:router:push","/start-from-template/owned-by-me"); };
    var on=engine.on, off=engine.off, name="facet:updated:vanilla.thirdPartyWorldList";
    engine.on=function(n,f){
      var q=/^query:(?:subscribed|updated)\/(.*)$/.exec(n);
      if(q){
        f.basalt=function(d){ var a=alt[q[1]]; if(a){ a.f=f; d={enabled:neueSeite}; } f(d); };
        return on.call(engine,n,f.basalt);
      }
      if(n==="facet:updated:vanilla.lanWorldList"){ f.basalt=function(d){ f(ohneServer(d)); }; return on.call(engine,n,f.basalt); }
      if(n!==name) return on.apply(engine,arguments);
      var g=function(d){ letzte=d; f(leeren(d)); };
      paare.push([f,g]);
      return on.call(engine,n,g);
    };
    engine.off=function(n,f){
      if(f&&f.basalt) return off.call(engine,n,f.basalt);
      if(n===name) for(var i=0;i<paare.length;i++) if(paare[i][0]===f) return off.call(engine,n,paare.splice(i,1)[0][1]);
      return off.apply(engine,arguments);
    };
  }
)BASALT"  // geteilt: der Compiler nimmt höchstens 16 KB je Stück
R"BASALT(  // Zwischen älterer (eigene Server) und neuer Server-Seite (große Kacheln) wechseln
  function umschalten(neu){ neueSeite=neu; for(var id in alt) if(alt[id].f) try{ alt[id].f({enabled:neu}); }catch(x){} }
  function beschriften(z){ var n=z.basaltKacheln?0:anzahl(letzte); z.textContent=(offen?"- Hide":"+ Show")+" featured servers"+(n?" ("+n+")":""); }
  function zeile(kacheln,klick){
    var z=document.createElement("div"), q=document.querySelector('[data-testid="play-screen-tab-bar-servers"]');
    z.className="basalt-klappe basalt-server-klappe"; z.basaltKacheln=kacheln;
    try{ while(q&&q.children.length) q=q.children[q.children.length-1]; z.style.fontFamily=getComputedStyle(q).fontFamily; }catch(x){}
    z.addEventListener("click",function(){ offen=!offen; klick(); beschriften(z); });
    beschriften(z);
    return z;
  }
  function stelle(e){ return [].indexOf.call(e.parentElement.children,e); }
  // Knopf „Add server“: am Plus-Symbol erkannt. In der älteren Seite liegt er in einer dunklen Spalte, dann deren direktes Kind zurückgeben.
  function knopf(){
    var alle=document.querySelectorAll(".vanilla-secondary-icon"), i, e, k, erster=null;
    for(i=0;i<alle.length;i++){
      for(k=alle[i],e=k.parentElement;e&&e!==document.body;k=e,e=e.parentElement) if(/vanilla-neutralAlpha60-background( |$)/.test(e.className)) return {spalte:e,kind:k};
      if(!erster&&/plus/.test(String(alle[i].style.maskImage||alle[i].style.webkitMaskImage))) erster=alle[i];
    }
    return erster?{symbol:erster}:null;
  }
  function klappeWeg(z){
    for(var p=z.parentElement,k=p.children,i=0;i<k.length;i++){ k[i].classList.remove("basalt-werbung"); k[i].classList.remove("basalt-server"); k[i].basaltEigen=k[i].basaltKnoepfe=false; }
    p.removeChild(z);
  }
  // Minecraft lässt die Realms-Seite nach dem Wechsel versteckt stehen (Größe 0), nur die sichtbare zählt.
  function realmsSichtbar(){ var e=document.querySelector('[data-testid="pdp-header-join-realm-button"]'); return !!e&&e.getBoundingClientRect().width>0; }
  function klappeZeigen(){
    var da=document.querySelectorAll(".basalt-server-klappe"), k, e, i, h, z;
    // Minecraft verwendet beim Wechsel zu Realms manchmal Elemente der Server-Seite weiter, dann bliebe die Zeile dort stehen. Deshalb selbst entfernen.
    // Auch „Join a Realm“ zählt: gleich nach dem Wechsel zu Servers steht kurz noch die Realms-Seite da.
    if(!servers||realmsSichtbar()){
      for(i=0;i<da.length;i++) klappeWeg(da[i]);
      if(!servers&&offen){ offen=false; if(neueSeite) umschalten(false); }
      return;
    }
    if(da.length){ z=da[0]; i=anzahl(letzte); if(z.basaltZahl!==i||z.basaltOffen!==offen){ z.basaltZahl=i; z.basaltOffen=offen; beschriften(z); } if(z.basaltKacheln) kacheln(z); else ordnen(z); return; }
    k=knopf();
    if(!k) return;
    if(k.spalte){
      // Ohne gelieferte Einträge kann die ältere Seite nichts ausklappen, dann zur neuen Seite mit den Kacheln wechseln.
      z=zeile(false,function(){
        if(anzahl(letzte)) paare.slice().forEach(function(p){ p[0](leeren(letzte)); });
        else umschalten(offen);
      });
      k.spalte.insertBefore(z,k.spalte.children[stelle(k.kind)+1]||null);
      ordnen(z);
      return;
    }
    // Neue Server-Seite (ServersTabV2): große Kacheln, darunter „My servers“ und „Add server“. Alles über den Knöpfen wird zugeklappt.
    for(e=k.symbol,i=0;e.parentElement&&i<12;e=e.parentElement,i++){
      for(h=0,da=stelle(e)-1;da>=0;da--) h+=e.parentElement.children[da].getBoundingClientRect().height;
      if(h>250) break;
    }
    if(!e.parentElement||i===12) return;
    e.basaltKnoepfe=true;
    z=zeile(true,function(){ if(!offen) umschalten(false); kacheln(z); });
    e.parentElement.insertBefore(z,e.parentElement.children[0]);
    kacheln(z);
  }
  // Reihenfolge: Add server, eigene Server, Klappzeile, gesponserte. Zugeklappt sind alle Einträge eigene und werden gemerkt;
  // aufgeklappt wandert alles nicht Gemerkte hinter die Zeile. Nur innerhalb desselben Elements verschieben, sonst verliert das Spiel sie.
  function ordnen(z){
    var fokus=z.parentElement.querySelectorAll("[data-focusable-id]");
    for(var j=0;j<fokus.length;j++) if(!fokus[j].querySelectorAll(".vanilla-secondary-icon").length) fokus[j].classList.add("basalt-server");
    var p=z.parentElement, k=[].slice.call(p.children), i, ende=null, weg=[];
    for(i=k.length;i>0&&k[i-1]!==z&&!k[i-1].textContent;i--) ende=k[i-1];
    if(!offen){
      k.forEach(function(e){ if(e!==z) e.basaltEigen=true; });
      if((k[k.indexOf(z)+1]||null)!==ende) p.insertBefore(z,ende);
      return;
    }
    for(i=0;i<k.length&&k[i]!==z;i++) if(!k[i].basaltEigen) weg.push(k[i]);
    weg.forEach(function(e){ p.insertBefore(e,ende); });
  }
  function kacheln(z){
    var k=z.parentElement.children, i;
    for(i=stelle(z)+1;i<k.length&&!k[i].basaltKnoepfe;i++) k[i].classList[offen?"remove":"add"]("basalt-werbung");
  }
  // Welt erstellen/bearbeiten: Knopf fürs Realms-Abo, „Get more packs“ und die Reklame für den Marketplace Pass ausblenden.
  function weg(e){
    while(e.parentElement&&e.parentElement!==document.body&&e.parentElement.children.length===1) e=e.parentElement;
    e.classList.add("basalt-werbung");
  }
  function vorlagenKnopf(){
    var e=welt&&vorlagen&&document.querySelector('[data-testid="create-world"]'), z, k;
    if(!e||document.querySelectorAll(".basalt-vorlagen").length) return;
    while(e.parentElement&&e.parentElement!==document.body&&!/vanilla-neutral80-background( |$)/.test(e.parentElement.className)) e=e.parentElement;
    if(!e.parentElement||e.parentElement===document.body) return;
    k=e.parentElement.children;
    z=document.createElement("div");
    z.className="basalt-klappe basalt-vorlagen"; z.textContent="Templates & Marketplace";
    try{ for(e=document.querySelector('[data-testid="create-world"]');e.children.length;) e=e.children[e.children.length-1]; z.style.fontFamily="'Minecraft Seven v2',"+getComputedStyle(document.body).fontFamily; }catch(x){}
    z.addEventListener("click",function(){ vorlagen(); });
    k[0].parentElement.insertBefore(z,k[k.length-1].textContent?null:k[k.length-1]);
  }
  function weltLeeren(){
    if(!welt) return;
    var alle=document.querySelectorAll("[data-testid]"), i, e;
    for(i=0;i<alle.length;i++) if(/^(create-world-on-realm|play-on-realm)$/.test(alle[i].getAttribute("data-testid"))) weg(alle[i]);
    if(takt%5) return;  // alle Elemente durchsehen ist teurer, deshalb nur zweimal je Sekunde
    alle=document.body.getElementsByTagName("*");
    for(i=0;i<alle.length;i++){
      e=alle[i];
      var pass=/marketplace-pass-promotion/, packs=/marketplace-icon-/, bild=e.style?String(e.src||"")+String(e.style.backgroundImage||""):"";
      if(!pass.test(bild)&&!packs.test(bild)) continue;
      // „Get more packs“ ist ein einzelner Knopf, beim Pass gehören Überschrift, Text und der Knopf „Learn more“ dazu.
      pass=pass.test(bild);
      for(var n=0;e&&n<8&&!(pass?e.querySelectorAll("[data-focusable-id]").length:e.getAttribute("data-focusable-id"));n++) e=e.parentElement;
      if(!e||n===8) continue;
      weg(e);
    }
  }
  // Reiter und Weltkarten (Liste und Kacheln) kennzeichnen, der Stift-Knopf steht direkt daneben.
  function reiterZeigen(){
    var alle=document.querySelectorAll("[data-testid]"), p="play-screen-tab-bar-"+(realms?"realms":servers?"servers":"all"), i, t, e;
    for(i=0;i<alle.length;i++){
      e=alle[i]; t=e.getAttribute("data-testid");
      if(t.indexOf("play-screen-tab-bar-")===0){ e.classList.add("basalt-kante"); e.classList[t===p?"add":"remove"]("basalt-reiter"); }
      else if(/world-list-item-primary-action|^(lan|friend)-world-list-item/.test(t)){
        // Liste wie in Java: schmal und mittig, ohne Kasten
        e.classList.add("basalt-eintrag"); t=e.parentElement.children[stelle(e)+1]; if(t) t.classList.add("basalt-eintrag");
        e.parentElement.classList.add("basalt-reihe");
      }
      else if(/world-card-primary-action|^(lan|friend)-world-card/.test(t)){ e.classList.add("basalt-kante"); t=e.parentElement.children[stelle(e)+1]; if(t) t.classList.add("basalt-kante"); }
    }
  }
  // Schwarze Symbole und das „I“ im eingeschalteten Schalter kennzeichnen, der Stil oben dreht sie um.
  function symboleZeigen(){
    if(takt%3) return;
    for(var alle=document.getElementsByTagName("img"),i=0;i<alle.length;i++){
      var q=String(alle[i].src||"");
      if(/\/(ExternalLink|filter|sort|info-icon|manage-icon|timeline-options|qr-code-icon|import-world-icon|add-image-dark-icon)-/.test(q)) alle[i].classList.add("basalt-dunkel");
      else if(/\/(gameplay-)?onImage-/.test(q)) alle[i].classList.add("basalt-an");
    }
  }
  // Realms: in der Spalte mit „Join a Realm“ alles danach ausblenden. Wer schon ein Realm hat, sieht eine andere Seite ohne diesen Knopf.
  function realmsLeeren(){
    if(!realms) return;
    var e=document.querySelector('[data-testid="pdp-header-join-realm-button"]');
    while(e&&e.parentElement&&e.parentElement.children.length<8) e=e.parentElement;
    if(!e||!e.parentElement||e===document.body) return;
    for(var k=e.parentElement.children,i=stelle(e)+1;i<k.length;i++) k[i].classList.add("basalt-werbung");
  }
  try{
    engine.on("core:router:changed",function(s){ try{ var h=s&&s.history; if(h&&h.length) setze(String(h[h.length-1].pathname)); }catch(x){} });
    if(ohneWerbung) listenLeeren();
    // Jede Aufgabe für sich: ein Fehler in einer hält die anderen nicht auf.
    var aufgaben=ohneWerbung?[reiterZeigen,symboleZeigen,realmsLeeren,klappeZeigen,weltLeeren,vorlagenKnopf]:[reiterZeigen,symboleZeigen];
    setInterval(function(){ takt++; aufgaben.forEach(function(f){ try{ f(); }catch(x){} }); },100);
  }catch(x){}
})();
</script>)BASALT";
