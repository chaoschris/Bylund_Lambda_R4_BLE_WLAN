#ifndef WEB_DASHBOARD_H
#define WEB_DASHBOARD_H

// ==========================================
// Non-Blocking Webserver Handler with Gauges
// ==========================================
void handleWebServer() {
  WiFiClient client = server.available();
  if (!client) return;

  String requestLine = "";
  unsigned long timeout = millis();
  
  while (client.connected() && millis() - timeout < 500) {
    if (client.available()) {
      char c = client.read();
      if (c == '\n') break;
      if (c != '\r') requestLine += c;
    }
  }
  while (client.available()) client.read();

  // API Endpoint for Live JSON Data
  if (requestLine.indexOf("GET /data") >= 0) {
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: application/json"));
    client.println(F("Cache-Control: no-store"));
    client.println(F("Connection: close"));
    client.println();
    client.print(F("{\"lambda\":"));
    client.print(getLambdaValue(), 3);
    client.print(F(",\"afr\":"));
    client.print(getLambdaValue() * 14.7, 2);
    client.print(F(",\"ua\":"));
    client.print(adcValue_UA);
    client.print(F(",\"ur\":"));
    client.print(adcValue_UR);
    client.print(F(",\"ubat\":"));
    client.print(getBatteryVoltage(), 2);
    client.print(F(",\"status\":"));
    client.print(HeaterStatus);
    client.println(F("}"));
  } 
  // Main HTML Dashboard with Dual Analog/Digital SVG Gauges
  else {
    client.println(F("HTTP/1.1 200 OK"));
    client.println(F("Content-Type: text/html; charset=utf-8"));
    client.println(F("Connection: close"));
    client.println();
    client.println(F("<!DOCTYPE html><html lang='de'><head><meta charset='utf-8'>"));
    client.println(F("<meta name='viewport' content='width=device-width,initial-scale=1'>"));
    client.println(F("<title>Lambda & AFR Monitor</title><style>"));
    client.println(F("body{font-family:system-ui,-apple-system,sans-serif;background:#0d1117;color:#e6edf3;margin:0;padding:16px;text-align:center;}"));
    client.println(F("h2{margin:8px 0 16px;font-weight:600;letter-spacing:0.5px;}"));
    client.println(F(".gauges{display:flex;flex-wrap:wrap;justify-content:center;gap:20px;max-width:780px;margin:0 auto;}"));
    client.println(F(".card{background:#161b22;border:1px solid #30363d;border-radius:16px;padding:18px;box-shadow:0 8px 24px rgba(0,0,0,0.4);}"));
    client.println(F(".g-card{flex:1 1 300px;max-width:350px;}"));
    client.println(F(".info-card{max-width:740px;margin:20px auto 0;}"));
    client.println(F(".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px;}"));
    client.println(F(".stat{background:#0d1117;padding:10px;border-radius:10px;border:1px solid #21262d;}"));
    client.println(F(".lbl{font-size:0.78em;color:#8b949e;text-transform:uppercase;margin-bottom:4px;}"));
    client.println(F(".val{font-size:1.15em;font-weight:700;}"));
    client.println(F(".badge{display:inline-block;padding:3px 10px;border-radius:12px;font-size:0.85em;font-weight:600;}"));
    client.println(F(".s0{background:#3d1a1a;color:#ff7b72;}.s1{background:#3d2e00;color:#d29922;}.s2{background:#123823;color:#3fb950;}"));
    client.println(F("svg{width:100%;max-width:280px;height:auto;overflow:visible;}"));
    client.println(F(".needle{transition:transform 0.18s cubic-bezier(0.22,1,0.36,1);transform-origin:150px 150px;}"));
    client.println(F("</style></head><body><h2>Bylund Lambda Shield Live-Monitor</h2>"));
    
    // Gauges Container
    client.println(F("<div class='gauges'>"));
    client.println(F("<div class='card g-card' id='box-l'></div>"));
    client.println(F("<div class='card g-card' id='box-a'></div>"));
    client.println(F("</div>"));

    // Secondary Telemetry Card
    client.println(F("<div class='card info-card'><div class='grid'>"));
    client.println(F("<div class='stat'><div class='lbl'>Sonden-Status</div><div class='val' id='st'>--</div></div>"));
    client.println(F("<div class='stat'><div class='lbl'>Bordspannung</div><div class='val' id='ub'>-- V</div></div>"));
    client.println(F("<div class='stat'><div class='lbl'>Temperatur (UR)</div><div class='val' id='ur'>--</div></div>"));
    client.println(F("<div class='stat'><div class='lbl'>Signal (UA)</div><div class='val' id='ua'>--</div></div>"));
    client.println(F("</div></div>"));

    // JavaScript to render SVG Gauges & Poll Live Data
    client.println(F("<script>"));
    client.println(F("function mkGauge(id,title,unit,min,max,dec,ticks){"));
    client.println(F("let svg=`<svg viewBox='0 0 300 260'>`;"));
    client.println(F("svg+=`<circle cx='150' cy='150' r='132' fill='#0d1117' stroke='#30363d' stroke-width='4'/>`;"));
    client.println(F("svg+=`<path d='M 58 228 A 120 120 0 0 1 112 36' fill='none' stroke='#f0883e' stroke-width='10' stroke-linecap='round'/>`;"));
    client.println(F("svg+=`<path d='M 118 34 A 120 120 0 0 1 182 34' fill='none' stroke='#3fb950' stroke-width='10'/>`;"));
    client.println(F("svg+=`<path d='M 188 36 A 120 120 0 0 1 242 228' fill='none' stroke='#58a6ff' stroke-width='10' stroke-linecap='round'/>`;"));
    client.println(F("ticks.forEach(v=>{let a=-130+((v-min)/(max-min))*260;let r=a*Math.PI/180;"));
    client.println(F("let x1=150+104*Math.sin(r),y1=150-104*Math.cos(r),x2=150+118*Math.sin(r),y2=150-118*Math.cos(r);"));
    client.println(F("let xt=150+85*Math.sin(r),yt=150-85*Math.cos(r)+4;"));
    client.println(F("svg+=`<line x1='${x1}' y1='${y1}' x2='${x2}' y2='${y2}' stroke='#c9d1d9' stroke-width='2.5'/>`;"));
    client.println(F("svg+=`<text x='${xt}' y='${yt}' fill='#8b949e' font-size='12' font-weight='600' text-anchor='middle'>${v.toFixed(dec)}</text>`;});"));
    client.println(F("svg+=`<text x='150' y='110' fill='#8b949e' font-size='14' font-weight='700' text-anchor='middle'>${title}</text>`;"));
    client.println(F("svg+=`<text id='${id}-val' x='150' y='212' fill='#ffffff' font-size='32' font-weight='800' text-anchor='middle'>--</text>`;"));
    client.println(F("svg+=`<text x='150' y='232' fill='#8b949e' font-size='12' text-anchor='middle'>${unit}</text>`;"));
    client.println(F("svg+=`<g id='${id}-ndl' class='needle' style='transform:rotate(-130deg)'>`;"));
    client.println(F("svg+=`<polygon points='147,150 150,42 153,150 150,168' fill='#ff4d4d'/>`;"));
    client.println(F("svg+=`<circle cx='150' cy='150' r='10' fill='#30363d' stroke='#e6edf3' stroke-width='2'/></g></svg>`;"));
    client.println(F("document.getElementById('box-'+id).innerHTML=svg;}"));

    client.println(F("mkGauge('l','LAMBDA','λ (0.65 – 1.35)',0.65,1.35,2,[0.7,0.8,0.9,1.0,1.1,1.2,1.3]);"));
    client.println(F("mkGauge('a','AFR (BENZIN)','Luft-Kraftstoff-Verhältnis',9.5,20.0,1,[10,12,13.5,14.7,16,18,20]);"));

    client.println(F("function setNeedle(id,val,min,max,dec){"));
    client.println(F("let c=Math.max(min,Math.min(max,val));let deg=-130+((c-min)/(max-min))*260;"));
    client.println(F("document.getElementById(id+'-ndl').style.transform=`rotate(${deg}deg)`;"));
    client.println(F("document.getElementById(id+'-val').textContent=val.toFixed(dec);}"));

    client.println(F("const stTxt=['AUS / UNTERSPANNUNG','AUFHEIZEN...','BEREIT (PID AKTIV)'];"));
    client.println(F("setInterval(()=>{fetch('/data').then(r=>r.json()).then(d=>{"));
    client.println(F("setNeedle('l',d.lambda,0.65,1.35,3);"));
    client.println(F("setNeedle('a',d.afr,9.5,20.0,2);"));
    client.println(F("let s=document.getElementById('st');"));
    client.println(F("s.innerHTML=`<span class='badge s${d.status}'>${stTxt[d.status]||d.status}</span>`;"));
    client.println(F("document.getElementById('ub').textContent=d.ubat.toFixed(2)+' V';"));
    client.println(F("document.getElementById('ur').textContent=d.ur;"));
    client.println(F("document.getElementById('ua').textContent=d.ua;"));
    client.println(F("}).catch(()=>{});},200);"));
    client.println(F("</script></body></html>"));
  }
  delay(1);
  client.stop();
}

#endif
