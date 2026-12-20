// Weboberfläche (eine Seite, DE/EN, hell/dunkel). Liegt im Flash, wird mit send_P ausgeliefert.
#pragma once
#include <Arduino.h>

static const char UI_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="color-scheme" content="light dark">
<meta name="theme-color" content="#f4f5f7">
<title>Relais16</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='9' fill='%230f766e'/%3E%3Cpath d='M8 17h5l2.5-6 2.5 11 2.5-5h3.5' stroke='%23fff' stroke-width='2.4' fill='none' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E">
<style>
:root{--bg:#f2f3f5;--card:#ffffff;--text:#16181c;--muted:#6b7079;--line:#e2e4e8;--accent:#0f766e;--accent-ink:#ffffff;--accent-soft:#d9f0ec;--danger:#b42318;--ok:#067647;--shadow:0 1px 2px rgba(16,24,40,.06),0 1px 3px rgba(16,24,40,.08);--r:18px}
html[data-theme="dark"]{--bg:#0d0f12;--card:#171a1f;--text:#f1f3f5;--muted:#9aa1ab;--line:#262a31;--accent:#2dd4bf;--accent-ink:#04211d;--accent-soft:#16332f;--danger:#f97066;--ok:#4ade80;--shadow:none}
@media (prefers-color-scheme:dark){html:not([data-theme="light"]){--bg:#0d0f12;--card:#171a1f;--text:#f1f3f5;--muted:#9aa1ab;--line:#262a31;--accent:#2dd4bf;--accent-ink:#04211d;--accent-soft:#16332f;--danger:#f97066;--ok:#4ade80;--shadow:none}}
*{box-sizing:border-box}
html,body{margin:0;background:var(--bg);color:var(--text);font:16px/1.4 -apple-system,BlinkMacSystemFont,"SF Pro Text","Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif;-webkit-font-smoothing:antialiased}
.wrap{max-width:820px;margin:0 auto;padding:0 16px 120px}
header{position:sticky;top:0;z-index:5;background:color-mix(in srgb,var(--bg) 88%,transparent);backdrop-filter:saturate(1.6) blur(14px);-webkit-backdrop-filter:saturate(1.6) blur(14px);border-bottom:1px solid var(--line)}
.bar{max-width:820px;margin:0 auto;padding:12px 16px 0;display:flex;align-items:center;gap:12px}
.brand{display:flex;align-items:center;gap:10px;font-weight:650;font-size:18px;letter-spacing:-.01em}
.brand svg{width:30px;height:30px}
.spacer{flex:1}
.pill{appearance:none;border:1px solid var(--line);background:var(--card);color:var(--text);border-radius:999px;padding:6px 12px;font:inherit;font-size:14px;cursor:pointer;box-shadow:var(--shadow)}
nav{max-width:820px;margin:0 auto;padding:10px 16px 12px;display:flex;gap:6px;overflow-x:auto;scrollbar-width:none}
nav::-webkit-scrollbar{display:none}
nav a{flex:0 0 auto;text-decoration:none;color:var(--muted);padding:7px 14px;border-radius:999px;font-size:15px;font-weight:550}
nav a.on{background:var(--accent);color:var(--accent-ink)}
h1{font-size:28px;letter-spacing:-.02em;margin:22px 4px 4px}
.sub{color:var(--muted);margin:0 4px 18px;font-size:15px}
.banner{margin:14px 0;padding:12px 14px;border-radius:14px;background:var(--accent-soft);color:var(--text);font-size:15px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(250px,1fr));gap:12px}
.card{background:var(--card);border-radius:var(--r);box-shadow:var(--shadow);border:1px solid var(--line);padding:16px}
.card h3{margin:0;font-size:17px;font-weight:620;letter-spacing:-.01em;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.kind{font-size:13px;color:var(--muted);margin-top:2px}
.row{display:flex;align-items:center;gap:12px}
.state{font-size:14px;color:var(--muted)}
.switch{appearance:none;position:relative;width:52px;height:32px;border-radius:999px;border:0;background:var(--line);cursor:pointer;transition:background .2s;flex:0 0 auto;padding:0}
.switch::after{content:"";position:absolute;top:2px;left:2px;width:28px;height:28px;border-radius:50%;background:#fff;box-shadow:0 1px 3px rgba(0,0,0,.25);transition:transform .2s}
.switch[aria-checked="true"]{background:var(--accent)}
.switch[aria-checked="true"]::after{transform:translateX(20px)}
.switch:disabled{opacity:.5}
.cover{margin-top:14px}
.bar-pos{height:6px;border-radius:99px;background:var(--line);overflow:hidden;margin:12px 0}
.bar-pos>i{display:block;height:100%;background:var(--accent);border-radius:99px;transition:width .4s}
.btns{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.btn{appearance:none;border:1px solid var(--line);background:var(--bg);color:var(--text);border-radius:12px;padding:10px 6px;font:inherit;font-size:15px;font-weight:580;cursor:pointer}
.btn:active{transform:scale(.98)}
.btn.pri{background:var(--accent);color:var(--accent-ink);border-color:transparent}
.btn:disabled{opacity:.5}
.empty{color:var(--muted);padding:30px 6px;text-align:center}
.chan{padding:14px 16px}
.chan-head{display:flex;align-items:center;gap:10px;margin-bottom:10px}
.num{flex:0 0 auto;width:28px;height:28px;border-radius:50%;background:var(--accent-soft);color:var(--accent);font-size:13px;font-weight:700;display:flex;align-items:center;justify-content:center}
.chan.off{opacity:.55}
.seg{display:inline-flex;background:var(--bg);border:1px solid var(--line);border-radius:11px;padding:3px;gap:3px;margin-bottom:10px;flex-wrap:wrap}
.seg button{appearance:none;border:0;background:transparent;color:var(--muted);font:inherit;font-size:14px;font-weight:560;padding:6px 12px;border-radius:8px;cursor:pointer}
.seg button.on{background:var(--card);color:var(--text);box-shadow:var(--shadow)}
.fields{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.fields.one{grid-template-columns:1fr}
label{display:block;font-size:13px;color:var(--muted);margin-bottom:4px;font-weight:550}
input,select{width:100%;font:inherit;font-size:16px;color:var(--text);background:var(--bg);border:1px solid var(--line);border-radius:11px;padding:10px 12px;outline:none;-webkit-appearance:none;appearance:none}
select{background-image:linear-gradient(45deg,transparent 50%,var(--muted) 50%),linear-gradient(135deg,var(--muted) 50%,transparent 50%);background-position:calc(100% - 17px) 55%,calc(100% - 12px) 55%;background-size:5px 5px;background-repeat:no-repeat;padding-right:30px}
input:focus,select:focus{border-color:var(--accent);box-shadow:0 0 0 3px color-mix(in srgb,var(--accent) 22%,transparent)}
.hint{font-size:13px;color:var(--muted);margin-top:6px}
.actions{position:fixed;left:0;right:0;bottom:0;padding:12px 16px calc(12px + env(safe-area-inset-bottom));background:linear-gradient(to top,var(--bg) 70%,transparent)}
.actions .inner{max-width:820px;margin:0 auto}
.primary{appearance:none;width:100%;border:0;border-radius:14px;background:var(--accent);color:var(--accent-ink);font:inherit;font-size:17px;font-weight:620;padding:15px;cursor:pointer;box-shadow:var(--shadow)}
.primary:disabled{opacity:.6}
[hidden]{display:none!important}
.kv{display:grid;grid-template-columns:auto 1fr;gap:0 14px;overflow:hidden}
.kv span{white-space:nowrap}
.kv div{padding:12px 0;border-bottom:1px solid var(--line);font-size:15px}
.kv div:nth-last-child(-n+2){border-bottom:0}
.kv .k{color:var(--muted);padding-right:18px}
.kv .v{text-align:right;font-variant-numeric:tabular-nums;word-break:break-all}
.dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:6px;background:var(--danger);vertical-align:1px}
.dot.ok{background:var(--ok)}
.section{margin-top:22px}
.section>h2{font-size:14px;text-transform:uppercase;letter-spacing:.06em;color:var(--muted);margin:0 6px 8px;font-weight:620}
.stack{display:grid;gap:14px}
.progress{height:8px;border-radius:99px;background:var(--line);overflow:hidden;margin-top:12px}
.progress>i{display:block;height:100%;width:0;background:var(--accent);transition:width .2s}
input[type=file]{padding:10px;font-size:15px}
#toast{position:fixed;left:50%;bottom:90px;transform:translate(-50%,20px);background:var(--text);color:var(--bg);padding:11px 18px;border-radius:999px;font-size:15px;opacity:0;transition:all .25s;pointer-events:none;z-index:9;max-width:90vw;text-align:center}
#toast.show{opacity:1;transform:translate(-50%,0)}
#cover{position:fixed;inset:0;background:var(--bg);display:none;align-items:center;justify-content:center;flex-direction:column;gap:14px;z-index:20;text-align:center;padding:24px}
#cover.show{display:flex}
.spin{width:34px;height:34px;border-radius:50%;border:3px solid var(--line);border-top-color:var(--accent);animation:sp 0.9s linear infinite}
@keyframes sp{to{transform:rotate(360deg)}}
@media (min-width:700px){.fields{gap:12px}}
</style>
</head>
<body>
<header>
  <div class="bar">
    <div class="brand">
      <svg viewBox="0 0 32 32" aria-hidden="true"><rect width="32" height="32" rx="9" fill="var(--accent)"/><path d="M8 17h5l2.5-6 2.5 11 2.5-5h3.5" stroke="var(--accent-ink)" stroke-width="2.4" fill="none" stroke-linecap="round" stroke-linejoin="round"/></svg>
      <span id="brandName">Relais16</span>
    </div>
    <div class="spacer"></div>
    <button class="pill" id="langBtn" type="button">DE</button>
    <button class="pill" id="themeBtn" type="button">Auto</button>
  </div>
  <nav id="nav"></nav>
</header>
<main class="wrap" id="view"></main>
<div class="actions" id="actions" style="display:none"><div class="inner"><button class="primary" id="saveBtn" type="button"></button></div></div>
<div id="toast"></div>
<div id="cover"><div class="spin"></div><div id="coverText"></div></div>

<script>
(function(){
"use strict";

var GW=[["Licht","Light"],["Heizlüfter","Fan heater"],["Elektrische Heizung","Electric heater"],["Ventilator","Fan"],["Steckdose","Socket"],["Pumpe","Pump"],["Rollladen","Blind"],["Frei","Free"],["Garagentor","Garage door"],["Ventil","Valve"],["Sirene","Siren"],["Lautsprecher","Speaker"],["Subwoofer","Subwoofer"],["Summer","Buzzer"],["Türöffner","Door opener"],["Leinwand","Projection screen"]];

var TX={
de:{relais:"Steuerung",testTitel:"Alle Kanäle testen",testHinweis:"Schaltet alle Schaltkanäle gleichzeitig ein oder aus. Rollläden sind ausgenommen.",testAn:"Alle einschalten",testAus:"Alle ausschalten",testSeq:"Testmodus: nacheinander ein, dann rückwärts aus (1 s Pause)",testSeqWarn:"Achtung: Die Schaltkanäle werden nacheinander eingeschaltet (1 s Pause) und danach rückwärts wieder ausgeschaltet. Angeschlossene Geräte reagieren dabei. Wirklich starten?",testWarn:"Achtung: Alle Schaltkanäle werden gleichzeitig geschaltet. Angeschlossene Geräte wie Heizung, Pumpe, Sirene oder Lautsprecher reagieren sofort. Wirklich fortfahren?",konfig:"Konfiguration",netz:"Netzwerk",status:"Status",update:"Update",
 aus:"Aus",schalter:"Schalter",rollladen:"Rollladen",auf:"Auf",zu:"Zu",stopp:"Stopp",an:"An",
 kanal:"Kanal",name:"Name",gewerk:"Gewerk",typ:"Typ",laufzeitAuf:"Laufzeit Auf (s)",laufzeitZu:"Laufzeit Zu (s)",impuls:"Impuls (s)",
 belegt:"Belegt durch Rollladen",raum:"Raum",ort:"Gerätename",ortPh:"z. B. Garage (leer = 16 Kanal Relais)",mroom:"Raum (Hauptgerät)",ortHint:"Der Gerätename ist die eindeutige Kennung für MQTT und HA und erscheint als Hauptgerät mit Firmware-Update. Ändert sich der Name, startet das Gerät neu. Die Kanäle sind eigene Geräte, die den Raum des Hauptgeräts übernehmen, solange kein eigener Raum gesetzt ist.",raumKeiner:"– kein Raum –",raumEigen:"Eigener Raum…",raumEigenPh:"Raumname eingeben",updLink:"Neue Version herunterladen, dann unten hochladen",updCur:"Installierte Version",updNew:"Neueste Version",updStatus:"Status",updCheck:"Auf Updates prüfen",updVorhanden:"Neue Version verfügbar",updAktuell:"Aktuell",updInst:"Jetzt installieren",updLaed:"Lade herunter…",updPruefe:"Prüfe…",updErrGh:"Update-Prüfung fehlgeschlagen",updManuell:"Manuell hochladen",sicherung:"Sicherung",expSec:"WLAN- und MQTT-Zugangsdaten verschlüsselt mitnehmen",passLabel:"Passphrase",passHint:"Mindestens 8 Zeichen. Ohne diese Passphrase lassen sich verschlüsselte Zugangsdaten nicht wiederherstellen.",expBtn:"Exportieren",impBtn:"Importieren",impFile:"Sicherungsdatei wählen",impPassHint:"Passphrase der Datei (nur bei verschlüsselten Dateien)",impOk:"Import erfolgreich",passFalsch:"Passphrase falsch oder Datei beschädigt",kurzPass:"Passphrase zu kurz (mind. 8 Zeichen)",raumHint:"Wird an Home Assistant übergeben und dem Gerät als Bereich zugeordnet.",speichern:"Speichern",gespeichert:"Gespeichert",fehler:"Fehler beim Speichern",
 keineKanaele:"Noch keine Kanäle aktiv. Unter Konfiguration einrichten.",
 wlan1:"WLAN 1",wlan2:"WLAN 2",ssid:"Netzwerk (SSID)",passwort:"Passwort",gespeichertPw:"gespeichert, leer lassen zum Behalten",leerPw:"Passwort",
 mqtt:"MQTT-Server",host:"Adresse",port:"Port",benutzer:"Benutzer",mqttPass:"Passwort",
 neustart:"Gerät startet neu …",neustartHint:"Danach ist die Seite wieder erreichbar.",
 setupHinweis:"Kein WLAN verbunden. Das Gerät ist im offenen Setup-Netz „Relais16-Setup“ erreichbar (ohne Passwort).",
 version:"Version",ip:"IP-Adresse",wlanStatus:"WLAN",mqttStatus:"MQTT",verbunden:"Verbunden",getrennt:"Getrennt",
 betrieb:"Betriebszeit",speicher:"Freier Speicher",neustartGrund:"Letzter Neustart",signal:"Signal",setupNetz:"Setup-Netz",ja:"Ja",nein:"Nein",
 firmware:"Firmware-Datei (.bin)",installieren:"Installieren",hochladen:"Wird installiert …",
 updateHinweis:"Die Datei wird auf das Gerät geschrieben und danach startet es neu. Nur Firmware-Dateien für dieses Gerät verwenden.",
 updateOk:"Update installiert. Das Gerät startet neu.",updateFehler:"Update fehlgeschlagen. Datei prüfen.",
 aktualisieren:"Aktualisieren",keineDatei:"Bitte eine .bin-Datei wählen.",
 mqttVerbunden:"MQTT verbunden",mqttGetrennt:"MQTT getrennt",
 unbekannt:"unbekannt",fahrtAuf:"fährt auf",fahrtZu:"fährt zu",
 sprache:"Sprache",design:"Design",auto:"Auto",hell:"Hell",dunkel:"Dunkel",
 stundenSek:"s",offline:"Gerät nicht erreichbar",
 hinweisKanal:"Ein Rollladen belegt den Kanal danach (Zu-Relais).",
 hinweisLz:"Laufzeit nur bei Rollläden und Summer.",
 netzHinweis:"Änderungen am WLAN oder MQTT starten das Gerät neu.",
 ausEin:"AUS",
 einstellungenSp:"Einstellungen"
},
en:{relais:"Control",testTitel:"Test all channels",testHinweis:"Switches all switch channels on or off at once. Shutters are excluded.",testAn:"Switch all on",testAus:"Switch all off",testSeq:"Test mode: switch on one after another, then off in reverse (1 s pause)",testSeqWarn:"Warning: the switch channels are turned on one after another (1 s pause), then turned off in reverse. Connected devices react during this. Start now?",testWarn:"Warning: all switch channels are switched at once. Connected devices such as heaters, pumps, sirens or speakers react immediately. Continue?",konfig:"Configuration",netz:"Network",status:"Status",update:"Update",
 aus:"Off",schalter:"Switch",rollladen:"Blind",auf:"Open",zu:"Close",stopp:"Stop",an:"On",
 kanal:"Channel",name:"Name",gewerk:"Type",typ:"Kind",laufzeitAuf:"Run time open (s)",laufzeitZu:"Run time close (s)",impuls:"Pulse (s)",
 belegt:"Used by blind",raum:"Room",ort:"Device name",ortPh:"e.g. garage (empty = 16 Kanal Relais)",mroom:"Room (main device)",ortHint:"The device name is the unique id for MQTT and HA and shows as main device with firmware update. Changing it restarts the device. Channels are separate devices and take the room of the main device unless they have their own.",raumKeiner:"– no room –",raumEigen:"Custom room…",raumEigenPh:"Enter room name",updLink:"Download new version, then upload below",updCur:"Installed version",updNew:"Latest version",updStatus:"Status",updCheck:"Check for updates",updVorhanden:"New version available",updAktuell:"Up to date",updInst:"Install now",updLaed:"Downloading…",updPruefe:"Checking…",updErrGh:"Update check failed",updManuell:"Upload manually",sicherung:"Backup",expSec:"Include Wi-Fi and MQTT credentials, encrypted",passLabel:"Passphrase",passHint:"At least 8 characters. Without this passphrase, encrypted credentials cannot be restored.",expBtn:"Export",impBtn:"Import",impFile:"Choose backup file",impPassHint:"Passphrase of the file (only for encrypted files)",impOk:"Import successful",passFalsch:"Wrong passphrase or damaged file",kurzPass:"Passphrase too short (min. 8 characters)",raumHint:"Passed to Home Assistant and used as the device area.",speichern:"Save",gespeichert:"Saved",fehler:"Could not save",
 keineKanaele:"No channels set up yet. Go to Configuration.",
 wlan1:"Wi-Fi 1",wlan2:"Wi-Fi 2",ssid:"Network (SSID)",passwort:"Password",gespeichertPw:"saved, leave empty to keep",leerPw:"Password",
 mqtt:"MQTT server",host:"Address",port:"Port",benutzer:"User",mqttPass:"Password",
 neustart:"Device is restarting …",neustartHint:"The page will be available again shortly.",
 setupHinweis:"No Wi-Fi connected. The device is reachable in the open setup network “Relais16-Setup” (no password).",
 version:"Version",ip:"IP address",wlanStatus:"Wi-Fi",mqttStatus:"MQTT",verbunden:"Connected",getrennt:"Disconnected",
 betrieb:"Uptime",speicher:"Free memory",neustartGrund:"Last restart",signal:"Signal",setupNetz:"Setup network",ja:"Yes",nein:"No",
 firmware:"Firmware file (.bin)",installieren:"Install",hochladen:"Installing …",
 updateHinweis:"The file is written to the device, which then restarts. Only use firmware files built for this device.",
 updateOk:"Update installed. The device is restarting.",updateFehler:"Update failed. Check the file.",
 aktualisieren:"Refresh",keineDatei:"Please choose a .bin file.",
 mqttVerbunden:"MQTT connected",mqttGetrennt:"MQTT disconnected",
 unbekannt:"unknown",fahrtAuf:"opening",fahrtZu:"closing",
 sprache:"Language",design:"Theme",auto:"Auto",hell:"Light",dunkel:"Dark",
 stundenSek:"s",offline:"Device not reachable",
 hinweisKanal:"A blind uses the channel after it (close relay).",
 hinweisLz:"Run time only for blinds and buzzers.",
 netzHinweis:"Changing Wi-Fi or MQTT restarts the device.",
 ausEin:"OFF",
 einstellungenSp:"Settings"
}};

var LANG=localStorage.getItem("r16lang")||((navigator.language||"de").slice(0,2)==="de"?"de":"en");
var THEME=localStorage.getItem("r16theme")||"auto";
var view="relais", timer=null, cfgDraft=null, cfgNet=null, cfgSnapshot=null, cfgOrt="", cfgMRoom="", cfgMOwn=false;

function t(k){var d=TX[LANG]||TX.de;return d[k]!==undefined?d[k]:(TX.de[k]||k);}
function gname(g){var e=GW[g];return e?(LANG==="en"?e[1]:e[0]):"?";}
function esc(s){return String(s==null?"":s).replace(/[&<>"']/g,function(c){return{"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c];});}
function $(id){return document.getElementById(id);}

function applyTheme(){
  var r=document.documentElement;
  if(THEME==="auto")r.removeAttribute("data-theme");else r.setAttribute("data-theme",THEME);
  $("themeBtn").textContent=t(THEME==="auto"?"auto":THEME==="light"?"hell":"dunkel");
  var m=document.querySelector('meta[name="theme-color"]');
  m.content=(THEME==="dark"||(THEME==="auto"&&window.matchMedia&&matchMedia("(prefers-color-scheme: dark)").matches))?"#0d0f12":"#f2f3f5";
}
function setBrand(name){var b=$("brandName");if(b)b.textContent=name||"Relais16";}
function toast(msg){var el=$("toast");el.textContent=msg;el.classList.add("show");clearTimeout(el._t);el._t=setTimeout(function(){el.classList.remove("show");},2400);}

function api(method,url,body){
  var o={method:method,headers:{}};
  if(body!==undefined){o.headers["Content-Type"]="application/json";o.body=JSON.stringify(body);}
  return fetch(url,o).then(function(r){
    if(!r.ok)throw new Error("HTTP "+r.status);
    return r.json();
  });
}

// Kanal-Logik wie in der Firmware
function derive(ch){
  var occ=[],roll=[];
  for(var i=0;i<16;i++){
    occ[i]=i>0&&roll[i-1];
    roll[i]=ch[i].t===2&&i<15&&!occ[i];
  }
  return {occ:occ,roll:roll,sum:function(i){return ch[i].t===1&&ch[i].g===13&&!occ[i];}};
}

function setNav(){
  var items=[["relais",t("relais")],["konfig",t("konfig")],["netz",t("netz")],["status",t("status")],["update",t("update")]];
  $("nav").innerHTML=items.map(function(x){return '<a href="#'+x[0]+'" data-v="'+x[0]+'" class="'+(x[0]===view?"on":"")+'">'+esc(x[1])+'</a>';}).join("");
  $("langBtn").textContent=LANG==="de"?"EN":"DE";
}

function go(v){
  view=v;
  if(timer){clearInterval(timer);timer=null;}
  $("actions").style.display="none";
  setNav();
  if(v==="relais")renderRelais();
  else if(v==="konfig")renderKonfig();
  else if(v==="netz")renderNetz();
  else if(v==="status")renderStatus();
  else if(v==="update")renderUpdate();
  window.scrollTo(0,0);
}

// ---------- Relais
function renderRelais(){
  var v=$("view");
  v.innerHTML='<h1>'+t("relais")+'</h1><div id="rbody"></div>'+
    '<div class="section"><h2>'+t("testTitel")+'</h2><div class="card stack"><div class="hint">'+esc(t("testHinweis"))+'</div><div class="btns"><button class="btn pri" data-act="alltest" data-v="1">'+t("testAn")+'</button><button class="btn" data-act="alltest" data-v="0">'+t("testAus")+'</button></div><div class="btns" style="margin-top:10px"><button class="btn" data-act="seqtest">'+t("testSeq")+'</button></div></div></div>';
  api("GET","/api/config").then(function(c){setBrand(c.name);}).catch(function(){});
  var load=function(){
    api("GET","/api/state").then(function(s){
      var b=$("rbody");if(!b)return;
      var sys=s.sys;
      window._swIdx=s.ch.map(function(c,i){return c.sw?i+1:0;}).filter(Boolean);
      var html=(sys.ap?'<div class="banner">'+esc(t("setupHinweis"))+'</div>':"");
      var items=[];
      s.ch.forEach(function(c,i){if(c.t!==0&&!c.occ)items.push({i:i,c:c});});
      if(!items.length){html+='<div class="empty">'+esc(t("keineKanaele"))+'</div>';}
      else{
        html+='<div class="grid">';
        items.forEach(function(x){
          var c=x.c,n=x.i+1;
          if(c.rl){
            var pos=c.pos<0?null:c.pos;
            var st=c.mv==="o"?t("fahrtAuf"):c.mv==="c"?t("fahrtZu"):(pos===null?t("unbekannt"):pos+" %");
            html+='<div class="card"><div class="row"><div style="flex:1;min-width:0"><h3>'+esc(c.n)+'</h3><div class="kind">'+esc(gname(c.g))+' · '+t("kanal")+' '+n+'</div></div><div class="state">'+esc(st)+'</div></div>'+
              '<div class="bar-pos"><i style="width:'+(pos===null?0:pos)+'%"></i></div>'+
              '<div class="btns"><button class="btn pri" data-act="cover" data-ch="'+n+'" data-a="open">'+t("auf")+'</button><button class="btn" data-act="cover" data-ch="'+n+'" data-a="stop">'+t("stopp")+'</button><button class="btn" data-act="cover" data-ch="'+n+'" data-a="close">'+t("zu")+'</button></div></div>';
          }else if(c.sw){
            html+='<div class="card"><div class="row"><div style="flex:1;min-width:0"><h3>'+esc(c.n)+'</h3><div class="kind">'+esc(gname(c.g))+' · '+t("kanal")+' '+n+'</div></div>'+
              '<button class="switch" role="switch" aria-checked="'+(c.on?"true":"false")+'" data-act="relay" data-ch="'+n+'" data-v="'+(c.on?0:1)+'" aria-label="'+esc(c.n)+'"></button></div>'+
              '<div class="state" style="margin-top:10px">'+(c.on?t("an"):t("aus"))+'</div></div>';
          }
        });
        html+='</div>';
      }
      html+='<div class="hint" style="margin-top:16px;text-align:center">'+esc(sys.ip)+' · v'+esc(sys.v)+'</div>';
      b.innerHTML=html;
    }).catch(function(){
      var b=$("rbody");if(b)b.innerHTML='<div class="banner">'+esc(t("offline"))+'</div>';
    });
  };
  load();
  timer=setInterval(load,2000);
}

document.addEventListener("click",function(e){
  var el=e.target.closest("[data-act]");
  if(!el)return;
  var act=el.getAttribute("data-act");
  if(act==="relay"){
    el.disabled=true;
    api("POST","/api/relay?ch="+el.dataset.ch+"&v="+el.dataset.v).catch(function(){toast(t("offline"));});
  }else if(act==="alltest"){
    var on=el.dataset.v==="1",ids=window._swIdx||[];
    if(!ids.length){toast(t("keineKanaele"));return;}
    if(!window.confirm(t("testWarn")))return;
    ids.reduce(function(p,n){return p.then(function(){return api("POST","/api/relay?ch="+n+"&v="+(on?1:0));});},Promise.resolve())
      .then(function(){toast(t("gespeichert"));}).catch(function(){toast(t("offline"));});
  }else if(act==="seqtest"){
    var sids=window._swIdx||[];
    if(!sids.length){toast(t("keineKanaele"));return;}
    if(!window.confirm(t("testSeqWarn")))return;
    var wait=function(){return new Promise(function(r){setTimeout(r,1000);});};
    var step=function(n,v){return api("POST","/api/relay?ch="+n+"&v="+v);};
    var chain=Promise.resolve();
    sids.forEach(function(n){chain=chain.then(function(){return step(n,1);}).then(wait);});
    sids.slice().reverse().forEach(function(n){chain=chain.then(function(){return step(n,0);}).then(wait);});
    chain.then(function(){toast(t("gespeichert"));}).catch(function(){toast(t("offline"));});
  }else if(act==="cover"){
    api("POST","/api/cover?ch="+el.dataset.ch+"&a="+el.dataset.a).catch(function(){toast(t("offline"));});
  }
});

// ---------- Konfiguration
function renderKonfig(){
  $("view").innerHTML='<h1>'+t("konfig")+'</h1><p class="sub">'+t("hinweisKanal")+' '+t("hinweisLz")+'</p><div id="kbody"><div class="empty">…</div></div>'+
    '<div class="section"><h2>'+t("sicherung")+'</h2><div class="card stack">'+
    '<div><label for="xpass">'+t("passLabel")+'</label><input id="xpass" type="password" autocomplete="new-password"><div class="hint">'+esc(t("passHint"))+'</div></div>'+
    '<label style="display:flex;align-items:center;gap:10px;color:var(--text);font-size:15px"><input id="xsec" type="checkbox" style="width:auto"> '+esc(t("expSec"))+'</label>'+
    '<div><button class="btn pri" id="expBtn" type="button" style="width:100%">'+esc(t("expBtn"))+'</button></div>'+
    '<div style="border-top:1px solid var(--line);padding-top:12px"><label for="impFile">'+esc(t("impFile"))+'</label><input id="impFile" type="file" accept=".json,application/json"><div class="hint">'+esc(t("impPassHint"))+'</div>'+
    '<div style="margin-top:10px"><button class="btn" id="impBtn" type="button" style="width:100%">'+esc(t("impBtn"))+'</button></div></div>'+
    '</div></div>';
  $("actions").style.display="block";
  $("saveBtn").textContent=t("speichern");
  $("saveBtn").disabled=false;
  api("GET","/api/config").then(function(c){
    cfgOrt=c.name||"";
    cfgMRoom=c.groom||"";
    cfgMOwn=false;
    cfgDraft=c.ch.map(function(x){return {t:x.t,n:x.n,g:x.g,lz:x.lz,lzz:x.lzz,r:x.r||""};});
    cfgSnapshot=JSON.stringify(cfgDraft);
    drawKonfig();
  }).catch(function(){$("kbody").innerHTML='<div class="banner">'+esc(t("offline"))+'</div>';});
}

// Vorschläge für die Raumauswahl; eigene Namen sind immer möglich
var ROOMS=["Wohnzimmer","Schlafzimmer","Küche","Esszimmer","Bad","Gäste-WC","Flur","Büro","Labor","Kinderzimmer","Keller","Garage","Hauswirtschaftsraum","Dachboden","Garten","Terrasse"];
function isRoomPreset(r){return !r||ROOMS.indexOf(r)>=0;}
function roomOpts(cur,own){
  var o='<option value=""'+(!cur?' selected':'')+'>'+esc(t("raumKeiner"))+'</option>';
  ROOMS.forEach(function(r){o+='<option value="'+esc(r)+'"'+(cur===r?' selected':'')+'>'+esc(r)+'</option>';});
  var isOwn=own||(cur&&ROOMS.indexOf(cur)<0);
  return o+'<option value="__own"'+(isOwn?' selected':'')+'>'+esc(t("raumEigen"))+'</option>';
}

function drawKonfig(){
  var d=derive(cfgDraft.map(function(x){return {t:x.t,g:x.g};}));
  var typeNames=[t("aus"),t("schalter"),t("rollladen")];
  var html='<div class="stack">';
  cfgDraft.forEach(function(c,i){
    var off=d.occ[i];
    var isSum=!off&&c.t===1&&c.g===13;
    var showLz=d.roll[i]||isSum;
    html+='<div class="card chan'+(c.t===0||off?' off':'')+'">'+
      '<div class="chan-head"><div class="num">'+(i+1)+'</div><div class="kind" style="flex:1">'+t("kanal")+' '+(i+1)+(off?' · '+esc(t("belegt")):'')+'</div></div>';
    if(!off){
      html+='<div class="seg" role="radiogroup">';
      [0,1,2].forEach(function(k){html+='<button type="button" data-cfg="t" data-i="'+i+'" data-val="'+k+'" class="'+(c.t===k?"on":"")+'">'+esc(typeNames[k])+'</button>';});
      html+='</div>';
      html+='<div class="fields'+(showLz?'':' one')+'">'+
        '<div><label for="n'+i+'">'+t("name")+'</label><input id="n'+i+'" maxlength="12" value="'+esc(c.n)+'" data-cfg="n" data-i="'+i+'"></div>'+
        '<div><label for="g'+i+'">'+t("gewerk")+'</label><select id="g'+i+'" data-cfg="g" data-i="'+i+'">'+
        GW.map(function(g,k){return '<option value="'+k+'"'+(k===c.g?' selected':'')+'>'+esc(gname(k))+'</option>';}).join("")+'</select></div>'+
        '<div><label for="rs'+i+'">'+t("raum")+'</label><select id="rs'+i+'" data-cfg="rsel" data-i="'+i+'">'+
        roomOpts(c.r,c.own)+'</select>'+
        '<input id="r'+i+'" maxlength="16" placeholder="'+esc(t("raumEigenPh"))+'" value="'+esc(c.r)+'" data-cfg="r" data-i="'+i+'" style="margin-top:8px'+(c.own||!isRoomPreset(c.r)?'':';display:none')+'"></div>';
      if(showLz){
        if(d.roll[i]){
          html+='<div><label>'+t("laufzeitAuf")+'</label><input type="number" min="1" max="255" value="'+c.lz+'" data-cfg="lz" data-i="'+i+'"></div>'+
            '<div><label>'+t("laufzeitZu")+'</label><input type="number" min="1" max="255" value="'+c.lzz+'" data-cfg="lzz" data-i="'+i+'"></div>';
        }else{
          html+='<div><label>'+t("impuls")+'</label><input type="number" min="1" max="255" value="'+c.lz+'" data-cfg="lz" data-i="'+i+'"></div>';
        }
      }
      html+='</div>';
    }
    html+='</div>';
  });
  html+='</div>';
  html='<div class="card" style="margin-bottom:14px"><div class="fields"><div><label for="ort">'+t("ort")+'</label><input id="ort" maxlength="24" value="'+esc(cfgOrt)+'" placeholder="'+esc(t("ortPh"))+'"></div><div><label for="mroomsel">'+t("mroom")+'</label><select id="mroomsel" data-mroom="1">'+roomOpts(cfgMRoom,cfgMOwn)+'</select><input id="mroom" maxlength="24" value="'+esc(cfgMRoom)+'" placeholder="'+esc(t("raumEigenPh"))+'" style="margin-top:8px'+(cfgMOwn||(cfgMRoom&&!isRoomPreset(cfgMRoom))?'':';display:none')+'"></div></div><div class="hint">'+esc(t("ortHint"))+'</div></div>'+html;
  $("kbody").innerHTML=html;
}

document.addEventListener("click",function(e){
  var b=e.target.closest("button[data-cfg='t']");
  if(!b||!cfgDraft)return;
  var i=+b.dataset.i,val=+b.dataset.val;
  cfgDraft[i].t=val;
  drawKonfig();
});
document.addEventListener("change",function(e){
  var el=e.target;
  if(el.id==="ort"){cfgOrt=el.value.slice(0,24);return;}
  if(el.id==="mroom"){cfgMRoom=el.value.slice(0,24);return;}
  if(el.id==="mroomsel"){
    if(el.value==="__own"){cfgMRoom="";cfgMOwn=true;drawKonfig();setTimeout(function(){var f=$("mroom");if(f)f.focus();},0);}
    else{cfgMRoom=el.value;cfgMOwn=false;drawKonfig();}
    return;
  }
  if(!el.dataset||!el.dataset.cfg||!cfgDraft)return;
  var i=+el.dataset.i,k=el.dataset.cfg;
  if(k==="n")cfgDraft[i].n=el.value.slice(0,12);
  else if(k==="g"){cfgDraft[i].g=+el.value;drawKonfig();}
  else if(k==="lz")cfgDraft[i].lz=Math.min(255,Math.max(1,+el.value||1));
  else if(k==="lzz")cfgDraft[i].lzz=Math.min(255,Math.max(1,+el.value||1));
  else if(k==="r")cfgDraft[i].r=el.value.slice(0,16);
  else if(k==="rsel"){
    if(el.value==="__own"){cfgDraft[i].r="";cfgDraft[i].own=true;drawKonfig();setTimeout(function(){var f=$("r"+i);if(f)f.focus();},0);}
    else{cfgDraft[i].r=el.value;cfgDraft[i].own=false;drawKonfig();}
  }
});

function doExport(){
  var sec=$("xsec").checked,pass=$("xpass").value;
  if(sec&&pass.length<8){toast(t("kurzPass"));return;}
  api("POST","/api/export",{secrets:sec,pass:pass}).then(function(obj){
    var blob=new Blob([JSON.stringify(obj,null,2)],{type:"application/json"});
    var a=document.createElement("a");
    a.href=URL.createObjectURL(blob);
    a.download="relais16-konfig-"+new Date().toISOString().slice(0,10)+(sec?"-verschluesselt":"")+".json";
    document.body.appendChild(a);a.click();a.remove();
    setTimeout(function(){URL.revokeObjectURL(a.href);},3000);
  }).catch(function(){toast(t("fehler"));});
}

function doImport(){
  var f=$("impFile").files[0];
  if(!f){toast(t("keineDatei"));return;}
  var rd=new FileReader();
  rd.onload=function(){
    var obj;
    try{obj=JSON.parse(rd.result);}catch(err){toast(t("fehler"));return;}
    if(obj&&obj.encrypted)obj.pass=$("xpass").value;
    api("POST","/api/import",obj).then(function(r){
      if(r.restart)restarting(t("neustart"));
      else{toast(t("impOk"));renderKonfig();}
    }).catch(function(e){toast(String(e.message).indexOf("403")>=0?t("passFalsch"):t("fehler"));});
  };
  rd.readAsText(f);
}

document.addEventListener("click",function(e){
  if(e.target.id==="expBtn")doExport();
  if(e.target.id==="impBtn")doImport();
});

function saveKonfig(){
  var btn=$("saveBtn");btn.disabled=true;
  var body={name:cfgOrt,groom:cfgMRoom,ch:cfgDraft.map(function(c){return {t:c.t,n:c.n,g:c.g,lz:c.lz,lzz:c.lzz,r:c.r};})};
  api("POST","/api/config",body).then(function(r){
    cfgSnapshot=JSON.stringify(cfgDraft);
    setBrand(cfgOrt);
    if(r&&r.restart){restarting(t("neustart"));return;}
    toast(t("gespeichert"));
  }).catch(function(){toast(t("fehler"));}).then(function(){btn.disabled=false;});
}

// ---------- Netzwerk
function renderNetz(){
  $("view").innerHTML='<h1>'+t("netz")+'</h1><p class="sub">'+t("netzHinweis")+'</p><div id="nbody"><div class="empty">…</div></div>';
  $("actions").style.display="block";
  $("saveBtn").textContent=t("speichern");
  $("saveBtn").disabled=false;
  api("GET","/api/config").then(function(c){
    cfgNet=c.net;
    var n=c.net;
    var pwPh=function(has){return has?t("gespeichertPw"):t("leerPw");};
    $("nbody").innerHTML='<div class="section"><h2>'+t("wlan1")+'</h2><div class="card"><div class="fields">'+
      '<div><label for="ssid1">'+t("ssid")+'</label><input id="ssid1" value="'+esc(n.ssid1)+'" autocomplete="off" autocapitalize="off"></div>'+
      '<div><label for="pass1">'+t("passwort")+'</label><input id="pass1" type="password" placeholder="'+esc(pwPh(n.hasPass1))+'" autocomplete="new-password"></div></div></div></div>'+
      '<div class="section"><h2>'+t("wlan2")+'</h2><div class="card"><div class="fields">'+
      '<div><label for="ssid2">'+t("ssid")+'</label><input id="ssid2" value="'+esc(n.ssid2)+'" autocomplete="off" autocapitalize="off"></div>'+
      '<div><label for="pass2">'+t("passwort")+'</label><input id="pass2" type="password" placeholder="'+esc(pwPh(n.hasPass2))+'" autocomplete="new-password"></div></div></div></div>'+
      '<div class="section"><h2>'+t("mqtt")+'</h2><div class="card"><div class="fields">'+
      '<div><label for="host">'+t("host")+'</label><input id="host" value="'+esc(n.host)+'" autocomplete="off" autocapitalize="off"></div>'+
      '<div><label for="port">'+t("port")+'</label><input id="port" type="number" min="1" max="65535" value="'+n.port+'"></div>'+
      '<div><label for="user">'+t("benutzer")+'</label><input id="user" value="'+esc(n.user)+'" autocomplete="off" autocapitalize="off"></div>'+
      '<div><label for="mpass">'+t("mqttPass")+'</label><input id="mpass" type="password" placeholder="'+esc(pwPh(n.hasMqttPass))+'" autocomplete="new-password"></div></div></div></div>';
  }).catch(function(){$("nbody").innerHTML='<div class="banner">'+esc(t("offline"))+'</div>';});
}

function saveNetz(){
  var btn=$("saveBtn");btn.disabled=true;
  var body={ssid1:$("ssid1").value,pass1:$("pass1").value,ssid2:$("ssid2").value,pass2:$("pass2").value,
    host:$("host").value,port:+$("port").value||1883,user:$("user").value,mqttPass:$("mpass").value};
  api("POST","/api/network",body).then(function(){restarting(t("neustart"));}).catch(function(){
    toast(t("fehler"));btn.disabled=false;});
}

function restarting(msg){
  $("cover").classList.add("show");
  $("coverText").innerHTML='<div style="font-size:18px;font-weight:600">'+esc(msg)+'</div><div class="hint">'+esc(t("neustartHint"))+'</div>';
  var tries=0;
  var poll=function(){
    tries++;
    fetch("/api/state",{cache:"no-store"}).then(function(r){if(!r.ok)throw 0;return r.json();}).then(function(){
      location.reload();
    }).catch(function(){
      if(tries<90)setTimeout(poll,2000);
    });
  };
  setTimeout(poll,4000);
}

// ---------- Status
function renderStatus(){
  $("view").innerHTML='<h1>'+t("status")+'</h1><div id="sbody"><div class="empty">…</div></div>';
  var load=function(){
    api("GET","/api/state").then(function(s){
      var y=s.sys;
      var up=y.up,h=Math.floor(up/3600),m=Math.floor((up%3600)/60),sec=up%60;
      var upTxt=(h?h+"h ":"")+(m?m+"min ":"")+sec+"s";
      var rssi=y.sta?(y.rssi+" dBm"):"–";
      $("sbody").innerHTML='<div class="card kv">'+
        '<div class="k">'+t("version")+'</div><div class="v">'+esc(y.v)+'</div>'+
        '<div class="k">'+t("wlanStatus")+'</div><div class="v"><span class="dot'+(y.sta?' ok':'')+'"></span>'+esc(y.sta?y.ssid:t("getrennt"))+'</div>'+
        '<div class="k">'+t("ip")+'</div><div class="v">'+esc(y.ip)+'</div>'+
        '<div class="k">'+t("signal")+'</div><div class="v">'+esc(rssi)+'</div>'+
        '<div class="k">'+t("mqttStatus")+'</div><div class="v"><span class="dot'+(y.mqtt?' ok':'')+'"></span>'+esc(y.mqtt?t("verbunden"):t("getrennt"))+'</div>'+
        '<div class="k">'+t("setupNetz")+'</div><div class="v">'+(y.ap?t("ja"):t("nein"))+'</div>'+
        '<div class="k">'+t("betrieb")+'</div><div class="v">'+esc(upTxt)+'</div>'+
        '<div class="k">'+t("speicher")+'</div><div class="v">'+Math.round(y.heap/1024)+' KB</div>'+
        '<div class="k">'+t("neustartGrund")+'</div><div class="v">'+esc(y.reset)+'</div>'+
        '</div>';
    }).catch(function(){$("sbody").innerHTML='<div class="banner">'+esc(t("offline"))+'</div>';});
  };
  load();
  timer=setInterval(load,3000);
}

// ---------- Update
function renderUpdate(){
  $("view").innerHTML='<h1>'+t("update")+'</h1><p class="sub">'+t("updateHinweis")+'</p>'+
    '<div class="card stack">'+
    '<div class="kv"><span>'+t("updCur")+'</span><b id="uCur">…</b></div>'+
    '<div class="kv"><span>'+t("updNew")+'</span><b id="uNew">…</b></div>'+
    '<div class="kv"><span>'+t("updStatus")+'</span><b id="uSt">…</b></div>'+
    '<div style="display:flex;gap:10px;flex-wrap:wrap">'+
    '<button class="btn" id="uChk" type="button">'+t("updCheck")+'</button></div>'+
    '<div class="hint" id="uLinkW" hidden><a id="uLink" href="#" target="_blank" rel="noopener">'+t("updLink")+'</a></div></div>'+
    '<div class="card" style="margin-top:14px"><label for="fw">'+t("updManuell")+'</label><input id="fw" type="file" accept=".bin,application/octet-stream">'+
    '<div class="progress"><i id="pg"></i></div><div class="hint" id="pgt"></div>'+
    '<div style="margin-top:14px"><button class="primary" id="upBtn" type="button">'+t("installieren")+'</button></div></div>';
  updPoll();
  if(timer){clearInterval(timer);timer=null;}
  timer=setInterval(updPoll,2000);
}

var updUrlNow="";

function updPoll(){
  if(!$("uCur"))return;
  api("GET","/api/update/info").then(function(u){
    $("uCur").textContent=u.cur;
    $("uNew").textContent=u.latest||"–";
    var st;
    if(u.st==="checking")st=t("updPruefe");
    else if(u.st==="error")st=t("updErrGh")+(u.err?" ("+u.err+")":"");
    else st=u.avail?t("updVorhanden"):t("updAktuell");
    $("uSt").textContent=st;
    $("uChk").disabled=(u.st==="checking");
    updUrlNow=u.url||"";
    $("uLinkW").hidden=!updUrlNow;
    $("uLink").href=updUrlNow||"#";
  }).catch(function(){});
}

document.addEventListener("click",function(e){
  if(e.target.id==="uChk"){api("POST","/api/update/check").then(updPoll);}
});

document.addEventListener("click",function(e){
  if(e.target.id!=="upBtn")return;
  var f=$("fw").files[0];
  if(!f){toast(t("keineDatei"));return;}
  var btn=$("upBtn");btn.disabled=true;btn.textContent=t("hochladen");
  var fd=new FormData();fd.append("firmware",f,f.name);
  var xhr=new XMLHttpRequest();
  xhr.open("POST","/api/update");
  xhr.upload.onprogress=function(ev){if(ev.lengthComputable){var p=Math.round(ev.loaded/ev.total*100);$("pg").style.width=p+"%";$("pgt").textContent=p+" %";}};
  xhr.onload=function(){
    if(xhr.status===200){restarting(t("updateOk"));}
    else{toast(t("updateFehler"));btn.disabled=false;btn.textContent=t("installieren");}
  };
  xhr.onerror=function(){toast(t("updateFehler"));btn.disabled=false;btn.textContent=t("installieren");};
  xhr.send(fd);
});

// ---------- Buttons
document.addEventListener("click",function(e){
  if(e.target.id==="saveBtn"){
    if(view==="konfig")saveKonfig();
    else if(view==="netz")saveNetz();
  }
});
$("langBtn").addEventListener("click",function(){
  LANG=LANG==="de"?"en":"de";localStorage.setItem("r16lang",LANG);
  document.documentElement.lang=LANG;applyTheme();
  var keep=view;go(keep);
});
$("themeBtn").addEventListener("click",function(){
  THEME=THEME==="auto"?"light":THEME==="light"?"dark":"auto";localStorage.setItem("r16theme",THEME);applyTheme();
});
window.addEventListener("hashchange",function(){var v=(location.hash||"#relais").slice(1);if(["relais","konfig","netz","status","update"].indexOf(v)<0)v="relais";go(v);});
if(window.matchMedia)matchMedia("(prefers-color-scheme: dark)").addEventListener&&matchMedia("(prefers-color-scheme: dark)").addEventListener("change",applyTheme);

document.documentElement.lang=LANG;
applyTheme();
var start=(location.hash||"#relais").slice(1);
if(["relais","konfig","netz","status","update"].indexOf(start)<0)start="relais";
if(location.hash!=="#"+start)history.replaceState(null,"","#"+start);
go(start);
})();
</script>
</body>
</html>)HTML";
