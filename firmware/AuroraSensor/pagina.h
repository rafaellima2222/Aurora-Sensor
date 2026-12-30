// Gerado a partir de pagina.html
#pragma once
#include <Arduino.h>
static const char PAGINA[] PROGMEM = R"AURORA(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Aurora Sensor</title>
<style>
:root{--f:#eef2f7;--c:#fff;--t:#17212e;--s:#5a6778;--b:#d3dbe5;--p:#0b6b7d;--ok:#1a7f4b;--al:#c02a2a;--av:#96610a}
@media(prefers-color-scheme:dark){:root{--f:#10161e;--c:#1a232e;--t:#e8edf3;--s:#a0adbc;--b:#324051;--p:#4fc0d4;--ok:#5fcf95;--al:#ff8a84;--av:#eab55e}}
*{box-sizing:border-box}body{margin:0;background:var(--f);color:var(--t);font:16px/1.45 system-ui,sans-serif}
main,header{max-width:760px;margin:auto;padding:16px}header{padding-bottom:0}h1{font-size:1.5rem;margin:0}h2{font-size:1.1rem;margin:0 0 12px}
#sub{color:var(--s);font-size:.9rem}nav{display:flex;gap:6px;overflow-x:auto;padding:14px 0 2px}
nav button{white-space:nowrap;background:none;color:var(--s);border:1px solid transparent;padding:9px 13px}
nav button[aria-selected=true]{background:var(--c);color:var(--t);border-color:var(--b);font-weight:600}
section{background:var(--c);border:1px solid var(--b);border-radius:12px;padding:16px;margin-bottom:14px}
.g{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:12px}.v{font-size:2.1rem;font-weight:650;font-variant-numeric:tabular-nums}
.v small{font-size:1rem;color:var(--s);font-weight:400}.m{color:var(--s);font-size:.9rem}.ok{color:var(--ok)}.al{color:var(--al)}.av{color:var(--av)}
label{display:block;font-size:.92rem;margin:0}label+label{margin-top:10px}.g label{margin-top:0}label.c{display:flex;gap:10px;align-items:center;min-height:44px;font-size:1rem}
input,textarea,button{font:inherit}input:not([type=checkbox]),textarea{width:100%;padding:10px;margin-top:4px;border:1px solid var(--b);border-radius:8px;background:var(--f);color:var(--t)}
input[type=checkbox]{width:22px;height:22px;accent-color:var(--p)}
button{border:1px solid var(--b);border-radius:8px;padding:11px 16px;background:var(--c);color:var(--t);cursor:pointer}button.p{background:var(--p);border-color:var(--p);color:#fff}
@media(prefers-color-scheme:dark){button.p{color:#0c1a1f}}button:disabled{opacity:.5}
:focus-visible{outline:3px solid var(--p);outline-offset:2px}.r{display:flex;flex-wrap:wrap;gap:10px;margin-top:14px}
#aviso{position:fixed;left:16px;right:16px;bottom:16px;max-width:728px;margin:auto;padding:13px 16px;border-radius:10px;background:#17212e;color:#fff;border:1px solid #5a6778;display:none}
.faixa{border-left:4px solid var(--al)}[hidden]{display:none!important}
</style></head><body>
<header><h1 id="nome">Aurora Sensor</h1><div id="sub">Conectando...</div>
<nav role="tablist"></nav></header>
<main>
<div data-a="Painel">
 <section class="faixa" id="fAl" hidden><h2 class="al" id="tAl"></h2><div class="m" id="mAl"></div><div class="r"><button class="p" id="bSil">Silenciar sirene em todos</button></div></section>
 <section class="faixa" id="fSirOff" hidden><h2 class="av">Sirene desabilitada</h2><div class="m" id="mSirOff"></div><div class="r"><button id="bSirOn">Reativar sirene</button></div></section>
 <section class="faixa" id="fGrupoErro" hidden></section>
 <section class="faixa" id="fSenha" hidden>O aparelho ainda usa a senha padrão. Troque na aba Sistema.</section>
 <div class="g" id="cartoes"></div>
 <section style="margin-top:14px" id="sGrupo" hidden><h2>Grupo</h2><div id="lGrupo"></div></section>
 <section><h2>Conexão</h2><div id="con"></div></section>
 <section><h2>Teste de alarme</h2><div class="m" id="mTeste">Aciona o LED e o buzzer por 5 segundos.</div><div class="r"><button id="bTeste">Testar este</button><button id="bTesteG" hidden>Testar todos do grupo</button></div></section>
</div>
<div data-a="Sensores" hidden><form id="fSens"></form></div>
<div data-a="LED e buzzer" hidden><form id="fSai">
 <section><h2>Buzzer</h2><label class="c"><input type="checkbox" name="buzzer.on">Buzzer habilitado</label><label class="c"><input type="checkbox" name="buzzer.ativo">Buzzer ativo (tem oscilador próprio)</label><p class="m">Ativo: toca só com tensão. Passivo: precisa do tom gerado pela placa. Trocar reinicia o aparelho.</p><label id="lFreq">Frequência do tom (Hz)<input type="number" name="buzzer.freq" min="500" max="8000"></label></section>
 <section><h2>Pulso do LED</h2><label class="c"><input type="checkbox" name="led.rgb">LED RGB da placa (diagnóstico)</label><p class="m">Visível com a tampa aberta. Vermelho piscando: alarme ou teste. Amarelo: erro. Magenta: sirene desabilitada. Azul: sensor de gás aquecendo. Verde: tudo certo.</p><p class="m">Pulso do LED da tampa: tempos em milissegundos. Apagado em 0 deixa o LED sempre aceso. Aceso em 0 deixa sempre apagado.</p><div id="leds"></div></section>
 <button class="p">Salvar</button></form></div>
<div data-a="Grupo" hidden><form id="fGrupo"><section><h2>Grupo ESP-NOW</h2>
 <p class="m">Os sensores do mesmo grupo trocam alarmes direto, sem servidor. Use o mesmo nome e a mesma senha em todos, e a mesma rede Wi-Fi.</p>
 <label class="c"><input type="checkbox" name="grupo.on">Participar do grupo</label>
 <label>Nome do grupo<input name="grupo.nome" maxlength="24"></label><label>Senha do grupo<input type="password" name="grupo.senha" minlength="8" maxlength="63" autocomplete="new-password"></label>
 <label class="c"><input type="checkbox" name="grupo.sirene">Tocar a sirene quando outro sensor disparar</label>
 <p class="m" id="mGrupo"></p></section><button class="p">Salvar</button></form>
 <section style="margin-top:14px"><h2>Sensores encontrados</h2><div id="lPares" class="m">Nenhum ainda.</div></section></div>
<div data-a="Rede" hidden><form id="fRede"><section><h2>Wi-Fi</h2>
 <label>Nome da rede (2,4 GHz)<input name="rede.ssid" maxlength="32"></label><label>Senha<input type="password" name="rede.senha" maxlength="63" autocomplete="new-password"></label>
 <label class="c"><input type="checkbox" name="rede.aberta">Rede sem senha</label></section>
 <section><h2>Endereço IP</h2><label class="c"><input type="checkbox" name="rede.dhcp">Automático (DHCP)</label>
 <div class="g" id="fixo"><label>IP<input name="rede.ip" inputmode="decimal"></label><label>Máscara<input name="rede.masc" inputmode="decimal"></label><label>Gateway<input name="rede.gw" inputmode="decimal"></label><label>DNS (opcional)<input name="rede.dns" inputmode="decimal"></label></div></section>
 <p class="m">Se errar o IP e perder o acesso, segure o botão BOOT da placa por 5 segundos.</p><button class="p">Salvar e reiniciar</button></form></div>
<div data-a="MQTT" hidden><form id="fMqtt"><section><h2>Servidor AuroraLab</h2><div id="mSt" class="m"></div>
 <label class="c"><input type="checkbox" name="mqtt.on">Enviar dados por MQTT</label>
 <div class="g"><label>Endereço<input name="mqtt.host" maxlength="100"></label><label>Porta<input type="number" name="mqtt.porta" min="1" max="65535"></label><label>Usuário<input name="mqtt.user" autocomplete="off"></label><label>Senha<input type="password" name="mqtt.senha" autocomplete="new-password"></label>
 <label>Tópico base<input name="mqtt.topico" maxlength="80"></label><label>Comandos para todos<input name="mqtt.topicoTodos" maxlength="80"></label><label>Enviar a cada (s)<input type="number" name="mqtt.intervalo" min="5" max="3600"></label></div>
 <label class="c"><input type="checkbox" name="mqtt.semSenha">Servidor sem senha</label>
 <label class="c"><input type="checkbox" name="mqtt.tls">Conexão segura (TLS, em geral porta 8883)</label>
 <p class="m" id="mCmd"></p><label id="lCa">Certificado da autoridade (PEM)<textarea name="mqtt.ca" rows="4"></textarea></label></section><button class="p">Salvar</button></form></div>
<div data-a="Sistema" hidden><form id="fSis"><section><h2>Aparelho</h2><label>Nome do dispositivo<input name="nome" maxlength="32" required></label>
 <label>Nova senha (usuário admin)<input type="password" name="senhaWeb" minlength="8" maxlength="63" autocomplete="new-password" placeholder="Deixe em branco para manter"></label>
 <p class="m">A mesma senha vale para a rede Wi-Fi própria do aparelho.</p></section><button class="p">Salvar e reiniciar</button></form>
 <section style="margin-top:14px"><h2>Atualizar programa</h2><label>Arquivo .bin<input type="file" id="bin" accept=".bin"></label><div class="r"><button id="bOta">Atualizar</button><button id="bRei">Reiniciar aparelho</button></div></section></div>
</main><div id="aviso" role="status"></div>
<script>
const $=s=>document.querySelector(s),fmtV=(k,v)=>v==null?'--':num(v,k=='gas'?0:1)+(k=='temp'?' °C':k=='umid'?' %':''),SN={temp:['Temperatura','°C'],umid:['Umidade','%'],gas:['Gás (índice)','']};
let cfg={},est={};
const num=(v,d=1)=>v==null?'--':Number(v).toLocaleString('pt-BR',{minimumFractionDigits:d,maximumFractionDigits:d});
function el(t,p={},...f){const e=Object.assign(document.createElement(t),p);e.append(...f);return e}
let tA;function aviso(m){const a=$('#aviso');a.textContent=m;a.style.display='block';clearTimeout(tA);tA=setTimeout(()=>a.style.display='none',5000)}
async function api(u,corpo){const o=corpo===undefined?{}:{method:'POST',headers:{'X-Aurora':'1','Content-Type':'application/json'},body:JSON.stringify(corpo)};
 const r=await fetch(u,o);let j={};try{j=await r.json()}catch(e){}if(!r.ok)throw new Error(j.erro||'Falha '+r.status);return j}
// abas
document.querySelectorAll('[data-a]').forEach((d,i)=>{const b=el('button',{type:'button',textContent:d.dataset.a});b.setAttribute('role','tab');b.setAttribute('aria-selected',i==0);
 b.onclick=()=>{document.querySelectorAll('[data-a]').forEach(x=>x.hidden=x!==d);document.querySelectorAll('nav button').forEach(x=>x.setAttribute('aria-selected',x===b))};$('nav').append(b)});
// formularios montados
const campo=(t,n,p={})=>el('label',{},t,el('input',Object.assign({name:n,type:'number',step:'any',required:true},p)));
const caixa=(t,n)=>el('label',{className:'c'},el('input',{type:'checkbox',name:n}),t);
for(const k in SN){const s=el('section',{},el('h2',{textContent:SN[k][0]}),el('div',{className:'m',id:'l_'+k}),caixa('Sensor habilitado',k+'.on'));
 s.append(el('div',{className:'g'},campo('Ajuste (offset)',k+'.offset'),campo('Ganho',k+'.ganho')));
 if(k!='gas'){const ref=el('input',{type:'number',step:'any',placeholder:'Valor do medidor de referência'}),b=el('button',{type:'button',textContent:'Calcular ajuste'});ref.setAttribute('aria-label','Valor do medidor de referência');
  b.onclick=()=>{const br=est.sens&&est.sens[k].bruto,f=$('#fSens');if(br==null||ref.value==='')return aviso('Informe o valor de referência com o sensor lendo.');
   f[k+'.offset'].value=(ref.value-br*f[k+'.ganho'].value).toFixed(2);aviso('Ajuste calculado. Toque em Salvar para aplicar.')};s.append(el('div',{className:'r'},ref,b))}
 else{const b=el('button',{type:'button',textContent:'Calibrar em ar limpo'});b.onclick=async()=>{try{await api('/api/acao',{acao:'calibraGas'});aviso('Calibrado: o ar atual passou a valer 100.')}catch(e){aviso(e.message)}};
  s.append(el('p',{className:'m',textContent:'100 é o ar limpo da calibração. Quanto maior, pior o ar. O índice não é ppm.'}),el('div',{className:'r'},b))}
 s.append(caixa('Alarme habilitado',k+'.alarme'));const g=el('div',{className:'g'});if(k!='gas')g.append(campo('Alarme abaixo de',k+'.min'));g.append(campo('Alarme acima de',k+'.max'));s.append(g);$('#fSens').append(s)}
$('#fSens').append(el('button',{className:'p',textContent:'Salvar'}));
for(const [k,t] of [['ok','Tudo certo'],['erro','Erro (sensor, Wi-Fi ou MQTT)'],['alarme','Limite de sensor']])$('#leds').append(el('h3',{textContent:t,style:'font-size:1rem;margin:14px 0 6px'}),el('div',{className:'g'},campo('Aceso (ms)','led.'+k+'.on',{step:1,min:0,max:60000}),campo('Apagado (ms)','led.'+k+'.off',{step:1,min:0,max:60000})));
function pega(o,p){return p.split('.').reduce((a,b)=>a==null?a:a[b],o)}
function preenche(){for(const f of document.forms)for(const c of f.elements){if(!c.name)continue;const v=pega(cfg,c.name);if(c.type=='checkbox')c.checked=!!v;else if(c.type=='password'||c.name=='mqtt.ca')c.value='';else if(v!=null)c.value=typeof v=='number'?+v.toFixed(3):v}
 const r=$('#fRede'),m=$('#fMqtt');r['rede.senha'].placeholder=cfg.rede.temSenha?'Gravada. Deixe em branco para manter':'';m['mqtt.senha'].placeholder=cfg.mqtt.temSenha?'Gravada. Deixe em branco para manter':'';$('#fGrupo')['grupo.senha'].placeholder=cfg.grupo.temSenha?'Gravada. Deixe em branco para manter':'';m['mqtt.ca'].placeholder=cfg.mqtt.temCa?'Gravado. Deixe em branco para manter':'-----BEGIN CERTIFICATE-----';mostra()}
function mostra(){$('#lFreq').hidden=$('#fSai')['buzzer.ativo'].checked;const t=$('#fMqtt')['mqtt.topico'].value;$('#mCmd').textContent='O servidor manda comandos em '+t+'/comando (só este) ou no tópico para todos: {"acao":"silenciar"}, {"acao":"desabilitar","minutos":60} ou {"acao":"habilitar"}.';const d=$('#fRede')['rede.dhcp'].checked;$('#fixo').hidden=d;$('#lCa').hidden=!$('#fMqtt')['mqtt.tls'].checked}
document.addEventListener('change',mostra);
for(const f of document.forms)f.onsubmit=async e=>{e.preventDefault();const o={};
 for(const c of f.elements){if(!c.name)continue;let v=c.type=='checkbox'?c.checked:c.type=='number'?(c.value===''?null:+c.value):c.value;if(v===null)continue;const p=c.name.split('.');let q=o;p.slice(0,-1).forEach(x=>q=q[x]=q[x]||{});q[p.at(-1)]=v}
 if(!f.elements.senhaWeb||o.senhaWeb==='')delete o.senhaWeb;
 const b=f.querySelector('button.p');b.disabled=true;
 try{const r=await api('/api/config',o);if(r.reinicia){aviso('Salvo. O aparelho está reiniciando. Se o endereço mudou, abra o novo.');setTimeout(()=>location.reload(),12000)}else{cfg=await api('/api/config');preenche();aviso('Salvo.')}}catch(x){aviso(x.message)}b.disabled=false};
$('#bTeste').onclick=async()=>{try{const r=await api('/api/acao',{acao:'teste'});aviso(r.buzzer?'Teste iniciado: LED e buzzer por 5 segundos.':'Teste iniciado só no LED: o buzzer está desabilitado.')}catch(e){aviso(e.message)}};
$('#bSirOn').onclick=async()=>{try{await api('/api/acao',{acao:'habilitaSirene'});atualiza()}catch(e){aviso(e.message)}};
$('#bTesteG').onclick=async()=>{try{await api('/api/acao',{acao:'testeGrupo'});aviso('Teste iniciado em todos os sensores do grupo por 5 segundos.')}catch(e){aviso(e.message)}};
$('#bSil').onclick=async()=>{try{await api('/api/acao',{acao:'silencia'});atualiza()}catch(e){aviso(e.message)}};
async function esquece(mac,nome){if(!confirm('Tirar '+nome+' da lista? Ele volta sozinho se responder de novo.'))return;try{await api('/api/acao',{acao:'esquecePar',mac});atualiza()}catch(e){aviso(e.message)}}
function quando(s){return s==null?'nunca':s<60?'há '+s+' s':s<3600?'há '+Math.floor(s/60)+' min':'há '+Math.floor(s/3600)+' h'}
$('#bRei').onclick=async()=>{if(!confirm('Reiniciar o aparelho agora?'))return;try{await api('/api/acao',{acao:'reinicia'});aviso('Reiniciando.')}catch(e){aviso(e.message)}};
$('#bOta').onclick=async()=>{const a=$('#bin').files[0];if(!a)return aviso('Escolha o arquivo .bin.');const f=new FormData();f.append('bin',a);$('#bOta').disabled=true;aviso('Enviando. Não desligue o aparelho.');
 try{const r=await fetch('/api/atualiza',{method:'POST',headers:{'X-Aurora':'1'},body:f}),j=await r.json();if(!r.ok)throw new Error(j.erro);aviso('Programa atualizado. Reiniciando.');setTimeout(()=>location.reload(),12000)}catch(e){aviso(e.message||'Falha no envio.')}$('#bOta').disabled=false};
function situacao(k,s){if(!s.on)return['Desabilitado','m'];if(!est.lido)return['Lendo','m'];if(!s.ok)return['Sem leitura: confira os fios','al'];if(s.al)return['Fora do limite','al'];if(k=='gas'){if(s.aquece)return['Aquecendo (3 min)','av'];if(!s.cal)return['Falta calibrar na aba Sensores','av']}return['Normal','ok']}
async function atualiza(){try{est=await api('/api/estado');$('#nome').textContent=est.nome;document.title=est.nome;const h=est.uptime;$('#sub').textContent=est.id+' · programa '+est.fw+' · ligado há '+(h>=3600?Math.floor(h/3600)+' h ':'')+Math.floor(h%3600/60)+' min';
 $('#cartoes').replaceChildren(...Object.keys(SN).map(k=>{const s=est.sens[k],[t,c]=situacao(k,s);return el('section',{style:'margin:0'},el('h2',{textContent:SN[k][0]}),el('div',{className:'v'},num(s.valor,k=='gas'?0:1)+' ',el('small',{textContent:SN[k][1]})),el('div',{className:c,textContent:t}))}));
 for(const k in SN){const s=est.sens[k];$('#l_'+k).textContent='Leitura sem ajuste: '+num(s.bruto,k=='gas'?0:1)+' '+SN[k][1]+(k=='gas'?' · tensão do sensor: '+num(s.v,2)+' V':'')}
 const a=Object.keys(SN).filter(k=>est.sens[k].al),g=est.grupo||{pares:[]},ra=g.on?g.pares.filter(p=>p.alarmes.length):[];
 $('#fAl').hidden=!a.length&&!ra.length;$('#tAl').textContent=a.length?'Alarme: '+a.map(k=>SN[k][0]).join(', '):'Alarme em outro sensor';
 $('#mAl').textContent=ra.map(p=>p.nome+': '+p.alarmes.map(k=>SN[k][0]).join(', ')+(p.online?'':' (sem contato)')).join(' · ');$('#bSil').hidden=est.silenciado;
 const sum=g.on?g.pares.filter(p=>!p.online):[];$('#fGrupoErro').hidden=!g.erro;$('#fGrupoErro').textContent='Sem contato com: '+sum.map(p=>p.nome).join(', ')+'. Confira se está ligado e na mesma rede Wi-Fi.';
 const so=est.sireneOff;$('#fSirOff').hidden=!so;$('#mSirOff').textContent='Por '+({servidor:'comando do servidor',grupo:'comando repassado pelo grupo'}[est.sireneOrigem]||est.sireneOrigem)+'. Volta sozinha em '+(m=>(m>=60?Math.floor(m/60)+' h ':'')+m%60+' min')(Math.ceil(so/60))+'. Alarmes continuam no LED e no servidor.';
 $('#sGrupo').hidden=!g.on;$('#bTesteG').hidden=!g.on;
 const linha=(p,rm)=>{const st=p.alarmes.length?['Alarme','al']:!p.online?['Sem contato · visto '+quando(p.visto),'av']:p.teste?['Em teste','av']:p.erro?['Erro de sensor','av']:['Normal','ok'];
  const d=el('div',{style:'padding:8px 0;border-top:1px solid var(--b)'},el('div',{style:'font-weight:600',textContent:p.nome}),el('div',{className:st[1],textContent:st[0]}),el('div',{className:'m',textContent:Object.keys(SN).map(k=>SN[k][0].split(' ')[0]+' '+fmtV(k,p.v&&p.v[k])).join(' · ')}));
  if(rm)d.append(el('div',{className:'m',textContent:p.mac}),Object.assign(el('button',{type:'button',textContent:'Tirar da lista',style:'margin-top:6px'}),{onclick:()=>esquece(p.mac,p.nome)}));return d};
 $('#lGrupo').replaceChildren(...(g.pares.length?g.pares.map(p=>linha(p,false)):[el('div',{className:'m',textContent:'Procurando os outros sensores...'})]));
 $('#lPares').replaceChildren(...(g.pares.length?g.pares.map(p=>linha(p,true)):[document.createTextNode('Nenhum ainda.')]));
 $('#mGrupo').textContent=g.on?'Este sensor: '+g.mac+' · canal '+g.canal+(g.recusadas?' · '+g.recusadas+' mensagens recusadas (senha diferente ou repetidas)':''):'';
 $('#fSenha').hidden=!est.senhaPadrao;const w=est.wifi,q=est.mqtt;
 $('#con').replaceChildren(el('div',{textContent:w.con?'Wi-Fi: '+w.ssid+' · '+w.ip+' · sinal '+w.rssi+' dBm':'Wi-Fi: desconectado',className:w.con?'':'av'}),el('div',{textContent:'Endereço local: http://'+w.local,className:'m'}),el('div',{textContent:'MQTT: '+(!q.on?'desligado':q.con?'conectado':q.erro||'conectando'),className:q.on&&!q.con?'av':''}));
 $('#mSt').textContent='Situação: '+(!q.on?'desligado':q.con?'conectado':q.erro||'conectando')}catch(e){$('#sub').textContent='Sem contato com o aparelho'}}
(async()=>{try{cfg=await api('/api/config');preenche()}catch(e){aviso(e.message)}for(;;){await atualiza();await new Promise(r=>setTimeout(r,2500))}})();
</script></body></html>
)AURORA";
