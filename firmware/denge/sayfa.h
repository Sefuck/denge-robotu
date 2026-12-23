// ESP32'nin sunduğu ayar sayfası. Harici kütüphane/CDN yok (robot ağında internet olmayabilir).
#pragma once
const char SAYFA[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="tr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Denge Robotu</title>
<style>
:root{--bg:#111418;--k:#1b2027;--c:#2a313b;--y:#e8edf2;--s:#94a0ae;--m:#4da3ff;--t:#ffb547;--r:#ff5c5c;--g:#3ddc84}
*{box-sizing:border-box}body{margin:0;font:14px system-ui,sans-serif;background:var(--bg);color:var(--y)}
header{position:sticky;top:0;z-index:2;background:var(--k);border-bottom:1px solid var(--c);padding:8px 12px;display:flex;gap:8px;align-items:center;flex-wrap:wrap}
#dur{background:var(--r);color:#fff;border:0;border-radius:10px;font-size:22px;font-weight:700;padding:12px 26px}
#bas{background:var(--g);color:#000;border:0;border-radius:10px;font-size:18px;font-weight:700;padding:12px 18px}
.rozet{padding:6px 10px;border-radius:8px;background:var(--c);font-weight:700}
.KAPALI{background:#444}.BEKLIYOR{background:var(--t);color:#000}.DENGE{background:var(--g);color:#000}.TEST{background:var(--m);color:#000}
main{display:grid;grid-template-columns:repeat(auto-fit,minmax(330px,1fr));gap:10px;padding:10px}
section{background:var(--k);border:1px solid var(--c);border-radius:10px;padding:10px}
h2{font-size:13px;margin:0 0 8px;color:var(--s);text-transform:uppercase;letter-spacing:.05em}
.sat{display:grid;grid-template-columns:96px 1fr 70px 30px 30px;gap:6px;align-items:center;margin:5px 0}
.sat label{color:var(--s)}input[type=range]{width:100%}
input[type=number]{width:100%;background:var(--bg);color:var(--y);border:1px solid var(--c);border-radius:6px;padding:4px}
button{background:var(--c);color:var(--y);border:1px solid #3a4350;border-radius:8px;padding:7px 10px;font-size:13px;cursor:pointer}
button:active{transform:scale(.97)}.dug{display:flex;flex-wrap:wrap;gap:6px;margin-top:6px}
.oku{display:grid;grid-template-columns:repeat(3,1fr);gap:6px}
.oku div{background:var(--bg);border-radius:6px;padding:6px}.oku b{display:block;font-size:18px}
.oku span{color:var(--s);font-size:11px}
canvas{width:100%;height:220px;background:var(--bg);border-radius:6px}
.ipucu{color:var(--s);font-size:12px;margin:4px 0}#mesaj{color:var(--t)}
.aciklama{display:flex;gap:12px;font-size:12px}.aciklama i{display:inline-block;width:10px;height:3px;margin-right:4px;vertical-align:middle}
</style></head><body>
<header>
<button id="dur" onclick="komut('dur')">DUR</button>
<button id="bas" onclick="komut('baslat')">BAŞLAT</button>
<span id="durum" class="rozet KAPALI">KAPALI</span>
<span id="sebep" class="ipucu"></span>
<span id="baglanti" class="ipucu"></span>
<span id="mesaj" class="ipucu"></span>
<div id="robotMesaj" class="ipucu" style="width:100%;color:var(--y)"></div>
</header>
<main>
<section style="grid-column:1/-1">
<h2>Canlı</h2>
<div class="oku">
<div><span>Eğim (dikten)</span><b id="vAci">-</b></div>
<div><span>Jiro °/s</span><b id="vJiro">-</b></div>
<div><span>Motor %</span><b id="vU">-</b></div>
<div><span>Teker hızı tur/s</span><b id="vHiz">-</b></div>
<div><span>Konum tur</span><b id="vKonum">-</b></div>
<div><span>İvme açısı (ham)</span><b id="vIvme">-</b></div>
<div><span>Pil</span><b id="vPil">-</b></div>
</div>
<canvas id="grafik" width="900" height="260"></canvas>
<div class="aciklama"><span><i style="background:var(--m)"></i>eğim ° (×5 ölçek: ±10°)</span><span><i style="background:var(--t)"></i>motor % (±100)</span><span><i style="background:#888"></i>jiro °/s (±200)</span></div>
<div class="dug">
<button onclick="kayitBasla()" id="kayitDug">Kaydı başlat</button>
<button onclick="csvIndir()">CSV indir</button>
<span class="ipucu" id="kayitBilgi"></span>
</div>
</section>

<section>
<h2>Denge PID</h2>
<div id="gPid"></div>
<p class="ipucu">u = kp·eğim + ki·∫eğim + kd·jiro + kv·(hız − hız_ref) + kx·(konum − konum_ref). Ki'yi 0 bırak (sim: dik açı hatasında robotu kaçırıyor). İleri eğim artı, artı u tekerleri ileri sürer.</p>
</section>

<section>
<h2>Hız / konum döngüsü</h2>
<div id="gDis"></div>
<p class="ipucu">kv ve kx artı işaretli: robot ileri kaçınca tekerler daha çok ileri gider, gövde geriye yatar ve durur (LQR ile aynı işaret). Önce kv'yi küçük artırarak dene.</p>
</section>

<section>
<h2>Kalibrasyon</h2>
<div id="gKal"></div>
<div class="dug">
<button onclick="komut('dik')">Şu anki açıyı DİK kaydet</button>
<button onclick="komut('jirokal')">Jiro sıfırı (1 s kıpırdatma)</button>
<button onclick="komut('sifirla')">Enkoder sıfırla</button>
<button onclick="if(confirm('Tekerler HAVADA mı? ~20 s motorlar yavaşça dönecek.'))komut('olu')">Ölü bölgeyi ölç (teker havada)</button>
</div>
<p class="ipucu">Dik kaydet: robotu elle dengede tutarken bas. Ölü bölge: motorun dönmeye başladığı %; "ölç" düğmesi bulup ölçülenin %90'ını yazar.</p>
</section>

<section>
<h2>Süzgeçler (titreme)</h2>
<div id="gSuz"></div>
<p class="ipucu">Titreme olursa önce D süzgecini düşür (20 Hz), sonra çıkış süzgecini aç (30 Hz). Çok düşük süzgeç gecikme yapar, robot salınır.</p>
</section>

<section>
<h2>Güvenlik</h2>
<div id="gGuv"></div>
<p class="ipucu">Boşluk tuşu = DUR. Kalp atışı açıkken sayfa 1,5 s cevap alamazsa motorlar kesilir.</p>
</section>

<section>
<h2>Motor testi (teker havada)</h2>
<div class="sat"><label>Doluluk %</label><input type="range" id="tY" min="0" max="60" value="25" oninput="tYs.value=this.value"><input type="number" id="tYs" value="25" oninput="tY.value=this.value"></div>
<div class="sat"><label>Süre ms</label><input type="range" id="tS" min="200" max="3000" step="100" value="1000" oninput="tSs.value=this.value"><input type="number" id="tSs" value="1000" oninput="tS.value=this.value"></div>
<div class="dug">
<button onclick="test(1,1)">İkisi ileri</button><button onclick="test(-1,-1)">İkisi geri</button>
<button onclick="test(1,0)">Sol ileri</button><button onclick="test(0,1)">Sağ ileri</button>
</div>
<p class="ipucu">Ölü bölge bulmak için doluluğu %2'şer artırıp tekerin ilk döndüğü değeri not et.</p>
</section>

<section>
<h2>Hareket (dengedeyken)</h2>
<div class="dug"><button onclick="kmt('git&m=0.5')">İleri 0,5 m</button><button onclick="kmt('git&m=-0.5')">Geri 0,5 m</button>
<button onclick="kmt('git&m=1')">İleri 1 m</button><button onclick="kmt('git&m=-1')">Geri 1 m</button></div>
<div class="dug"><button onclick="kmt('don&derece=-90')">Sola 90°</button><button onclick="kmt('don&derece=90')">Sağa 90°</button></div>
<div class="sat"><label>Elle ileri (tur/s)</label><input type="range" id="sI" min="-1.5" max="1.5" step="0.1" value="0" oninput="surus()"><span id="sIv">0</span></div>
<div class="sat"><label>Elle dönüş (tur/s)</label><input type="range" id="sD" min="-1.5" max="1.5" step="0.1" value="0" oninput="surus()"><span id="sDv">0</span></div>
<div class="dug"><button onclick="sI.value=0;sD.value=0;surus()">Elle sürüşü durdur</button></div>
<p class="ipucu">1 tur ≈ 20 cm. Hız ve ivme sınırları: profilHiz, profilIvme, donHiz, donIvme. Yön tutma: kt, ktd.</p>
<p class="ipucu">İlk denemelerde dokunma. Kaydedilmez.</p>
</section>

<section>
<h2>Parametre kaydı</h2>
<div class="dug">
<button onclick="komut('kaydet')">Robota kaydet (kalıcı)</button>
<button onclick="komut('yukle')">Kayıtlıyı geri yükle</button>
<button onclick="if(confirm('Varsayılanlara dönülsün mü?'))komut('varsayilan')">Varsayılan</button>
<button onclick="paramIndir()">Parametreleri indir (JSON)</button>
</div>
<p class="ipucu" id="sistem"></p>
</section>
</main>
<script>
const GRUP={
 gPid:[['kp','Kp',0,40,0.1],['ki','Ki',0,100,0.5],['kd','Kd',0,3,0.01],['integralSinir','I sınırı %',0,50,1]],
 gDis:[['kv','Kv',-50,50,0.5],['kx','Kx',-50,50,0.5],['kt','Yön Kt',0,100,1],['ktd','Yön Ktd',0,50,0.5],['profilHiz','Gidiş hızı tur/s',0.1,3,0.1],['profilIvme','Gidiş ivmesi',0.1,5,0.1],['donHiz','Dönüş hızı tur/s',0.1,3,0.1],['donIvme','Dönüş ivmesi',0.1,5,0.1],['tekerArasi','Teker arası m',0.1,0.4,0.005],['kTrim','Oto dik açı (0 kapalı)',0,5,0.1],['trimSinir','Oto dik açı sınırı °',0,10,0.5],['hizPencereMs','Hız penceresi ms',5,60,5],['hizTau','Hız süzgeci s',0.001,0.3,0.001],['hizKaynak','Hız: 0 ort 1 sol 2 sağ',0,2,1],['sagTekKanal','Sağ enk. tek kanal',0,1,1]],
 gSuz:[['dSuzgecHz','D süzgeci Hz',0,100,1],['cikisSuzgecHz','Çıkış süzgeci Hz',0,100,1],['egimSinir','Değişim sınırı %/5ms',1,100,1]],
 gKal:[['aciSifir','Dik açı °',-20,20,0.05],['oluSol','Ölü bölge sol %',0,25,0.5],['oluSag','Ölü bölge sağ %',0,25,0.5],['oluRampa','Ölü b. rampası %',0.1,10,0.1],['filtreTau','Filtre τ s',0.05,3,0.05],
       ['solKazanc','Sol kazanç',0.5,1.5,0.01],['sagKazanc','Sağ kazanç',0.5,1.5,0.01],
       ['aciIsaret','Açı işareti',-1,1,2],['jiroIsaret','Jiro işareti',-1,1,2],['motorIsaret','Motor işareti',-1,1,2]],
 gGuv:[['kesmeAci','Kesme açısı °',5,60,1],['beklemeAci','Başlama ±°',1,15,0.5],['maxDoluluk','En çok %',10,90,1],['kalpAtisi','Kalp atışı',0,1,1]]
};
let P={},son=0,veri=[],kayit=null,hataSay=0;
const $=id=>document.getElementById(id);
function ciz(){for(const g in GRUP){let h='';for(const[k,ad,mn,mx,ad2]of GRUP[g])
 h+=`<div class="sat"><label>${ad}</label><input type="range" id="r_${k}" min="${mn}" max="${mx}" step="${ad2}" oninput="n_${k}.value=this.value" onchange="ayar('${k}',this.value)"><input type="number" id="n_${k}" step="${ad2}" onchange="ayar('${k}',this.value)"><button onclick="art('${k}',-${ad2})">−</button><button onclick="art('${k}',${ad2})">+</button></div>`;
 $(g).innerHTML=h;}}
function art(k,d){const v=Math.round(((+P[k])+d)*10000)/10000;ayar(k,v)}
function goster(p){P=p;for(const k in p){const r=$('r_'+k),n=$('n_'+k);if(r&&document.activeElement!==r)r.value=p[k];if(n&&document.activeElement!==n)n.value=+(+p[k]).toFixed(4);}}
function msj(t){$('mesaj').textContent=t;clearTimeout(msj.z);msj.z=setTimeout(()=>$('mesaj').textContent='',3000)}
async function ayar(k,v){try{const r=await fetch(`/ayar?${k}=${encodeURIComponent(v)}`);if(!r.ok)throw await r.text();goster(await r.json());msj(k+' = '+v)}catch(e){msj('hata: '+e)}}
async function komut(c,ek=''){try{const r=await fetch('/komut?c='+c+ek);if(!r.ok)throw await r.text();goster(await r.json());msj(c+' tamam')}catch(e){msj('hata: '+e)}}
function test(a,b){const y=+$('tYs').value,s=+$('tSs').value;komut('test',`&sol=${a*y}&sag=${b*y}&ms=${s}`)}
function kmt(x){komut(x.split('&')[0],'&'+x.split('&').slice(1).join('&'))}
function surus(){$('sIv').textContent=sI.value;$('sDv').textContent=sD.value;fetch(`/komut?c=surus&ileri=${sI.value}&donus=${sD.value}`)}
document.addEventListener('keydown',e=>{if(e.code==='Space'&&e.target.tagName!=='INPUT'){e.preventDefault();komut('dur')}});
async function dongu(){
 try{const ctl=new AbortController();const z=setTimeout(()=>ctl.abort(),800);
  const r=await fetch('/durum?son='+son,{signal:ctl.signal});clearTimeout(z);const d=await r.json();hataSay=0;
  son=d.son;const ds=$('durum');ds.textContent=d.durum;ds.className='rozet '+d.durum;$('sebep').textContent=d.sebep;
  $('vAci').textContent=d.aci.toFixed(2)+'°';$('vJiro').textContent=d.jiro.toFixed(1);$('vU').textContent=d.u.toFixed(1)+' ('+d.uSol.toFixed(0)+'/'+d.uSag.toFixed(0)+')';
  $('vHiz').textContent=d.hiz.toFixed(2);$('vKonum').textContent=d.konum.toFixed(2);$('vIvme').textContent=d.aciIvme.toFixed(2)+'°';
  $('vPil').textContent=d.pilYuzde==null?'ölçülmüyor':'%'+d.pilYuzde+' ('+d.pil.toFixed(1)+' V)';
  $('baglanti').textContent='WiFi '+d.rssi+' dBm';$('robotMesaj').textContent=d.mesaj?('Robot: '+d.mesaj):'';
  $('sistem').textContent=`döngü ${d.donguUs} µs (en çok ${d.donguMaxUs}) · jiro sıfırı ${d.jiroBias} °/s · integral ${d.integral} · dik açı ${d.aciSifir}° · pil ${d.pil} V · IMU ${d.imu?'var':'YOK'}`;
  for(const k of d.kayit){veri.push(k);if(kayit)kayit.push(k)}
  if(veri.length>500)veri.splice(0,veri.length-500);
  if(kayit)$('kayitBilgi').textContent=kayit.length+' satır';
  grafik();
 }catch(e){if(++hataSay>2)$('baglanti').textContent='BAĞLANTI YOK'}
 setTimeout(dongu,100)}
function grafik(){const c=$('grafik'),x=c.getContext('2d'),W=c.width,H=c.height;x.clearRect(0,0,W,H);
 x.strokeStyle='#2a313b';x.beginPath();x.moveTo(0,H/2);x.lineTo(W,H/2);x.stroke();
 const n=veri.length;if(n<2)return;
 const cz=(i,s,r)=>{x.strokeStyle=r;x.beginPath();veri.forEach((v,j)=>{const px=j/(500-1)*W,py=H/2-v[i]*s*H/2;j?x.lineTo(px,py):x.moveTo(px,py)});x.stroke()};
 cz(2,1/200,'#888');cz(3,1/100,'#ffb547');x.lineWidth=2;cz(1,1/10,'#4da3ff');x.lineWidth=1;
 // durum şeridi
 veri.forEach((v,j)=>{x.fillStyle=['#444','#ffb547','#3ddc84','#4da3ff'][v[6]];x.fillRect(j/(499)*W,H-4,W/499+1,4)})}
function kayitBasla(){if(kayit){kayit=null;$('kayitDug').textContent='Kaydı başlat';return}
 kayit=[];$('kayitDug').textContent='Kaydı durdur'}
let sonKayit=[];
function csvIndir(){const k=kayit||sonKayit;if(!k||!k.length){msj('kayıt yok');return}
 const s='t_ms,egim_deg,jiro_dps,u_yuzde,hiz_tur_s,konum_tur,durum\n'+k.map(r=>r.join(',')).join('\n')+'\n# param '+JSON.stringify(P);
 indir(s,'denge_'+new Date().toISOString().slice(0,19).replace(/[:T]/g,'-')+'.csv','text/csv')}
function paramIndir(){indir(JSON.stringify(P,null,1),'denge_param.json','application/json')}
function indir(s,ad,t){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([s],{type:t}));a.download=ad;a.click()}
const eskiKB=kayitBasla;kayitBasla=function(){if(kayit)sonKayit=kayit;eskiKB()};
ciz();fetch('/param').then(r=>r.json()).then(goster);dongu();
</script></body></html>)HTML";
