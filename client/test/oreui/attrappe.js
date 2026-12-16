// Spielt Minecraft für die Ore-UI-Seite: beantwortet Datenanfragen mit erfundenen Welten. Nur für Tests.
(() => {
  const hoerer = {}, fehlt = new Set(); window.FEHLT = fehlt;
  const melde = (n, ...a) => (hoerer[n] || []).slice().forEach(f => f(...a));
  const spaeter = (n, ...a) => setTimeout(() => melde(n, ...a), 0);
  const ort = { pathname: location.pathname, search: location.search.replace(/\?(original|nur=\w*)/, ""), hash: "", state: {}, key: "a" };
  const welt = (id, name, modus, tag) => ({ id, name, gameMode: modus, lastSaved: 1797000000 - tag * 86400, previewImgPath: "/hbui/assets/world-preview-default-fancy-244ff8a43e3f54c321e0.jpeg",
    isMultiplayerEnabled: true, isHardcore: false, isExperimental: false, playerHasDied: false, requiresCloudSync: false, cloudSyncState: 0, allContentOwned: true, showDaysPlayed: false, daysPlayed: 1, fileSize: "12 MB" });
  const welten = [welt("1", "Claude", 1, 0), welt("2", "My World", 0, 0), welt("3", "A very long world name that does not fit", 0, 60), welt("4", "Old World", 0, 90)];
  const serv = (id, name) => ({ id, name, msgOfTheDay: "Message", image: "/hbui/assets/world-preview-default-fancy-244ff8a43e3f54c321e0.jpeg" });
  const D = window.DATEN = {
    "core.locale": { locale: "en_US" }, "core.animation": { screenAnimationEnabled: false }, "core.input": { currentInput: 2, supportedInputMethods: [2, 3], acceptsInputFromAllControllers: false, gameControllerId: -1, isGamepadModeEnabled: false, swapABButtons: false, swapXYButtons: false },
    "core.device.display": { displayWidth: innerWidth, displayHeight: innerHeight, pixelsPerMillimeter: 3.78, guiScaleBase: 4, guiScaleModifier: 0, guiAccessibilityScaling: false },
    "core.device.platform": { type: 7, inputMethods: [2, 3] }, "core.device.network": { isOnline: true, showCellularDataFee: false, onlyCellularAvailable: false, supportsManualAddedServers: true, isLANAllowed: true, defaultNetworkMaxPlayers: 8, isAdHocModeActive: false },
    "core.screenReader": { isChatTextToSpeechEnabled: false, isUITextToSpeechEnabled: false, isIdle: false },
    "core.flightingConfig.string": { value: "" },
    "vanilla.userAccount": { isSignedInPlatformNetwork: true, isLoggedInWithMicrosoftAccount: true, hasPremiumNetworkAccess: true, userPermissions: { multiplayer: { allowed: true, denyReasons: [] }, realms: { allowed: true, denyReasons: [] }, cloudSave: { allowed: true, denyReasons: [] }, addFriends: { allowed: true, denyReasons: [] }, clubs: { allowed: true, denyReasons: [] }, textChat: { allowed: true, denyReasons: [] }, commerce: { allowed: true, denyReasons: [] } } },
    "vanilla.friendworldlist": { friendWorlds: [] },
    "vanilla.worldTransfer": { importWorld: { state: 0, progress: 0, result: null, run() {}, clear() {} }, exportWorld: { state: 0 } },
    "vanilla.worldStartup": { missingPacksToStart: [], missingTemplateToStart: "", startLocalWorldResult: null, backupThenStartLocalWorld: { state: 0, result: null } },
    "vanilla.worldCloudSyncFacet": { syncWorldTaskState: 0 },
    "vanilla.worldPackages": { isReadyForDownload: false, packIds: [], packDownloadError: null, lastConsultedPackSizesError: null },
    "vanilla.worldTemplateOperations": { isTemplateScreenAvailable: true },
    "vanilla.screenTechStack": { getTechStackForScreen: () => 1 },
    "vanilla.inGame": { isInGame: false, canPause: false },
    "vanilla.realmsListFacet": { realms: [], ownedRealms: [], joinedRealms: [], realmsList: [], state: 2 },
    "vanilla.social.friendsList": { friends: [], list: [], length: 0 }, "vanilla.currentParty.membersQuery": { members: [] }, "vanilla.currentParty.dataQuery": { inParty: false, members: [] },
    "core.splitScreen": { numActivePlayers: 1, splitScreenDirection: 0 }, "core.safeZone": { screenPositionX: 0, screenPositionY: 0, safeAreaTop: 0, safeAreaBottom: 0, safeAreaLeft: 0, safeAreaRight: 0, safeZoneX: 1, safeZoneY: 1 },
    "vanilla.menus.localWorldListQuery": { worlds: welten, otherStorageTypeHasWorlds: false },
    "vanilla.thirdPartyWorldList": { fetchThirdPartyWorldsTaskState: 2, featuredExperiences: /leer/.test(location.search) ? [] : [serv("f1", "Featured One"), serv("f2", "Featured Two")], creatorExperiences: /leer/.test(location.search) ? [] : [serv("c1", "Creator One")] },
    "vanilla.externalServerWorldList": { externalServerWorlds: [serv("e1", "My Server")] },
    "vanilla.networkWorldDetails": { hasLoadedDetails: true, networkDetails: { id: "", activities: [] }, loadNetworkWorldDetails(id, type) { const s = [serv("f1", "Featured One"), serv("e1", "My Server")].find(x => x.id === id);
      melde("facet:updated:vanilla.networkWorldDetails", D["vanilla.networkWorldDetails"] = { ...D["vanilla.networkWorldDetails"], networkDetails: s ? { ...s, type, address: "a.example", port: 19132, playerCount: 12, capacity: 100, pingStatus: 1, activities: [], newsTitle: "Season 5", newsDescription: "Buy the new pass!", description: "Text", imagePath: s.image } : { id: "", activities: [] } }); } },
    "vanilla.createNewWorld": { consumeResetFlag: false, isCreatingWorld: false, createWorldError: null, createOnRealmsError: null, worldPreviewImagePath: "", isRandomSeedAllowed: true, applyTemplateTaskState: 0, checkIfUserHasChangedSettings: () => false,
      worldData: { isUsingTemplate: false, achievementsDisabled: false, achievementsPermanentlyDisabled: false, betaFeatures: [], isEditorWorld: false,
        general: { worldName: "My World", gameMode: 0, difficulty: 2, isHardcore: false, playerHasDied: false, uniqueness: "" }, multiplayer: { multiplayerGame: true, visibleToLanPlayers: true, playerAccess: 2, playerPermissions: 1, generalWarningState: 0, platformNetworkSettings: {} },
        advanced: { worldSeed: "", generatorType: 1, simulationDistance: 4, simulationDistanceOptions: [4], startWithMap: false, bonusChest: false, sleepSlider: 100 }, cheats: { cheatsEnabled: false, gameRules: [] }, resourcePacks: { texturePacksRequired: false } } },
    "vanilla.resourcePacks": { prompt: { active: false }, status: 0, resourcePackToDownload: null, downloadProgress: 0, importProgress: 0, lastActivatedPackId: null, activeTexturePacks: [], availableTexturePacks: [], globalTexturePacks: [], realmsTexturePacks: [], unownedTexturePacks: [], activeBehaviorPacks: [], availableBehaviorPacks: [], activate() {}, deactivate() {} },
    "vanilla.lanWorldList": { lanWorlds: [{ id: "l1", name: "Big Server", playerCount: 4718, capacity: 14718, gameMode: 0 }, { id: "l2", name: "Brother", playerCount: 1, capacity: 8, gameMode: 0 }] }, "vanilla.friendWorldList": { friendWorlds: [] },
    "vanilla.screenSpecificOptions": { modus: 2, get playScreenWorldLayoutMode() { return this.modus; }, set playScreenWorldLayoutMode(w) { this.modus = w; melde("facet:updated:vanilla.screenSpecificOptions", this); }, devPlayScreenHideLanWorlds: false },
  };
  // Unbekannte Daten: ein Ding, das auf jede Frage eine harmlose Antwort gibt
  const leer = () => new Proxy({}, { get: (z, k) => k in z ? z[k] : /^doNotShow/.test(String(k)) ? true : k === Symbol.toPrimitive || k === "toJSON" ? undefined : typeof k === "symbol" ? undefined
    : /s$|List$/.test(k) && !/^(is|has|allows|supports|can)/.test(k) ? [] : /^(get|set|on|run|clear|fire|show|track)/.test(k) ? () => undefined : /^(is|has|can|should|allow|support|enable|show|do[A-Z])/.test(k) ? false : undefined });
  // Einstellungen: je Art ein Beispiel (Arten: 0 Regler, 1 Schalter, 2 Textfeld, 3 Auswahl, 4 Knopf, 5 Text, 6 Gruppe, 7 Hinweis)
  const eintraege = [["a.text", 5], ["a.bool", 1], ["a.aus", 1], ["a.zahl", 0], ["a.wahl", 3], ["a.viele", 3], ["a.name", 2], ["a.knopf", 4], ["a.hinweis", 7]].map(([id, type]) => ({ id, type })).filter(e => !/nur=/.test(location.search) || /nur=(\w*)/.exec(location.search)[1].includes(e.type));
  const einst = { settingsGroupQuery: p => ({ settings: p === "settings-tabs-groups" ? [{ id: "g1", type: 6 }] : p === "g1" ? ["general", "video", "audio", "controls"].map(id => ({ id, type: 6 })) : eintraege }),
    settingsGroupInfoQuery: p => ({ name: p === "g1" ? "Settings" : p[0].toUpperCase() + p.slice(1), state: 0 }), settingsBooleanQuery: p => ({ name: "Switch", description: "Example text", state: 0, value: p !== "a.aus", confirmationRequests: [] }),
    settingsNumberQuery: () => ({ name: "Slider", description: "Example text", state: 0, value: 40, valueText: "40", min: 0, max: 100, step: 10 }), settingsTextQuery: () => ({ name: "Section", description: "Example text", state: 0 }),
    settingsOptionQuery: p => ({ name: "Choice", description: "Example text", state: 0, value: 1, confirmationRequests: [], options: (p === "a.viele" ? ["One", "Two", "Three", "Four", "Five", "Six"] : ["One", "Two"]).map((label, value) => ({ label, value })) }),
    settingsStringQuery: () => ({ name: "Text field", description: "", state: 0, value: "Steve", maxLength: 20, placeholder: "" }), settingsActionQuery: () => ({ name: "Button", description: "Example text", state: 0, actionLabel: "Do it", actionType: 1 }),
    settingsBannerQuery: () => ({ name: "Notice text", state: 0, type: 0, ctaText: "More" }) };
  const wert = (n, p) => n.startsWith("vanilla.menus.settings") && einst[n.slice(14)] ? einst[n.slice(14)](p) : n === "core.option.bool" ? { value: false } : n === "vanilla.menus.localWorldQuery" ? welten.find(w => w.id === p) : n === "core.flightingToggle" && p === "mc-servers-tab-v2" ? { enabled: /neu/.test(location.search) } : n === "vanilla.menus.layoutQuery" ? { fabIds: [], fetchStatus: 99 } : n === "core.staticFeatureFlag" || n === "core.flightingToggle" ? { enabled: false } : D[n] !== undefined ? D[n] : (fehlt.add(n + (p !== undefined ? "(" + p + ")" : "")), leer());
  window.engine = {
    on(n, f) { (hoerer[n] = hoerer[n] || []).push(f); return { clear: () => this.off(n, f) }; },
    off(n, f) { hoerer[n] = (hoerer[n] || []).filter(x => x !== f); },
    trigger(n, ...a) {
      if (n === "facet:request") [].concat(a[0]).forEach(x => spaeter("facet:updated:" + x, wert(x)));
      else if (n.startsWith("query:subscribe/")) spaeter("query:subscribed/" + a[0], wert(n.slice(16), a[1]));
      else if (n === "core:router:requestState") spaeter("core:router:changed", { length: 1, action: "REPLACE", history: [ort] });
      else if (n === "core:router:push" || n === "core:router:replace") { const [p, s] = String(a[0].pathname || a[0]).split("?"); Object.assign(ort, { pathname: p, search: s ? "?" + s : "", key: String(Math.random()) }); spaeter("core:router:changed", { length: 1, action: "REPLACE", history: [{ ...ort }] }); }
      else melde(n, ...a);
    },
    call: () => Promise.resolve(), createJSModel() {}, synchronizeModels() {}, updateWholeModel() {}, whenReady: Promise.resolve(), translate: t => t,
  };
  const befehl = (g, k) => g === "coreTranslateCommandGroup" ? { id: 1, callable: k === "translate" ? (s, p) => String((window.TEXTE[s] || s)).replace(/%(\d*)\$?s/g, (m, i) => (p || [])[i ? i - 1 : 0] ?? m) : t => ({ displayText: "12/15/26" }) } : { id: 1, callable: () => undefined };
  window.__commands__ = new Proxy({}, { get: (z, g) => new Proxy({}, { get: (y, k) => befehl(g, k) }) });
})();
