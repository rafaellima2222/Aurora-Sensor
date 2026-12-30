import subprocess,time,json,os,glob,urllib.request,urllib.error,base64
import paho.mqtt.client as M
for f in glob.glob('nvs_*'):os.remove(f)
def sens(t,h,m,b=1):open('sensores.txt.t','w').write(f'{t} {h} {m} {b}');os.rename('sensores.txt.t','sensores.txt')
sens(25.3,55,300)
pw='aurora1234';N=[0,0]
def req(u,b=None,hdr=True,p=None,raw=None,ct='application/json'):
    h={'Authorization':'Basic '+base64.b64encode(('admin:'+(p or pw)).encode()).decode()}
    if hdr:h['X-Aurora']='1'
    d=raw if raw is not None else (json.dumps(b).encode() if b is not None else None)
    if d is not None:h['Content-Type']=ct
    try:
        r=urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8099'+u,d,h),timeout=6);return r.status,json.loads(r.read())
    except urllib.error.HTTPError as e:
        t=e.read()
        try:return e.code,json.loads(t)
        except: return e.code,{}
def ck(n,c,x=''):
    N[0 if c else 1]+=1;print('OK  ' if c else 'ERRO',n,'' if c else x,flush=True)
br=subprocess.Popen(['python3','servidor_teste.py'],stderr=subprocess.DEVNULL)
# aquecimento e padrao
s=subprocess.Popen(['./sim'],env={**os.environ,'BASE_MS':'1000'},stdout=open('s.log','w'));time.sleep(6)
c,e=req('/api/estado');ck('estado',c==200 and e['sens']['temp']['valor']==25.3,e);ck('aquecendo e sem indice',e['sens']['gas']['aquece'] and e['sens']['gas']['valor'] is None)
ck('AP ligado sem rede',e['wifi']['ap']);ck('aviso senha padrao',e['senhaPadrao'])
ck('calibrar aquecendo recusado',req('/api/acao',{'acao':'calibraGas'})[0]==400)
s.kill();s.wait()
s=subprocess.Popen(['./sim'],env={**os.environ,'BASE_MS':'181000'},stdout=open('s.log','w'));time.sleep(6)
ck('senha errada',req('/api/estado',p='x')[0]==401);ck('sem cabecalho',req('/api/acao',{'acao':'teste'},hdr=False)[0]==403)
ck('calibra',req('/api/acao',{'acao':'calibraGas'})[0]==200);time.sleep(4)
e=req('/api/estado')[1];ck('indice 100',abs(e['sens']['gas']['valor']-100)<1,e['sens']['gas'])
for n,b in {'min>max':{'temp':{'min':40,'max':10}},'ganho 0':{'temp':{'ganho':0}},'ip ruim':{'rede':{'dhcp':False,'ip':'999.1.1.1','gw':'1.1.1.1'}},'gw fora':{'rede':{'dhcp':False,'ip':'192.168.1.50','masc':'255.255.255.0','gw':'10.0.0.1'}},'topico #':{'mqtt':{'topico':'a/#'}},'porta 0':{'mqtt':{'porta':0}},'mqtt sem host':{'mqtt':{'on':True,'host':''}},'led':{'led':{'ok':{'on':-5}}},'nome vazio':{'nome':' '},'senha curta':{'senhaWeb':'abc'},'buz':{'buzzer':{'freq':50}}}.items():
    c,r=req('/api/config',b);ck('recusa '+n,c==400 and r.get('erro'),(c,r))
ck('json ruim',req('/api/config',raw=b'{x')[0]==400)
ck('config intacta',req('/api/config')[1]['temp']['min']==10)
# rede -> reinicia
c,r=req('/api/config',{'nome':'Sala São 1','rede':{'ssid':'RedeBoa','senha':'segredo123','dhcp':False,'ip':'192.168.1.50','masc':'255.255.255.0','gw':'192.168.1.1'}});ck('salva rede',r.get('reinicia'),r);time.sleep(9)
e=req('/api/estado')[1];ck('persistiu',e['nome']=='Sala São 1' and e['wifi']['con'],e)
g=req('/api/config')[1];ck('senhas nao vazam','segredo123' not in json.dumps(g) and pw not in json.dumps(g) and g['rede']['temSenha']);ck('ip fixo gravado',g['rede']['ip']=='192.168.1.50' and not g['rede']['dhcp']);ck('calibracao gravada',g['r0']>0)
# mqtt
msg=[];cl=M.Client(M.CallbackAPIVersion.VERSION2);cl.on_message=lambda a,b,m:msg.append((time.time(),m.topic,m.payload.decode(),m.retain));cl.connect('127.0.0.1',18831);cl.subscribe('auroralab/#');cl.loop_start()
c,r=req('/api/config',{'mqtt':{'on':True,'host':'127.0.0.1','porta':18831,'intervalo':5}});ck('mqtt salvo sem reiniciar',c==200 and not r['reinicia'],r);time.sleep(9)
e=req('/api/estado')[1];ck('mqtt conectado',e['mqtt']['con'],e['mqtt']);tel=[json.loads(m[2]) for m in msg if m[1].endswith('telemetria')]
ck('telemetria',len(tel)>=1 and tel[-1]['temp']==25.3 and tel[-1]['umid']==55 and abs(tel[-1]['gas']-100)<2,msg);print(msg[-1])
ck('status online',any(m[1].endswith('status') and m[2]=='online' for m in msg))
open('pinos.log','a').close()
def pin(t):return [l.split() for l in open('pinos.log') if int(l.split()[0])>=t]
def som(x):return (x[1]=='TOM' and x[2]!='0') or (x[1]=='BUZ0' and x[2]=='1')
def ms():return int(req('/api/estado')[1]['uptime'])*1000
# alarme
msg.clear();t=time.time();sens(40,55,300);time.sleep(9);e=req('/api/estado')[1];ck('alarme temp',e['sens']['temp']['al']);a=[m for m in msg if m[1].endswith('alarme')];ck('alarme no MQTT',a and json.loads(a[-1][2])['sensores']==['temp'],msg);print('   atraso alarme s',round(a[0][0]-t,1) if a else None)
T=ms();time.sleep(2);p=[x for x in pin(T) if x[1]=='BUZ0'];ck('buzzer ativo liga e desliga',any(x[2]=='1' for x in p) and any(x[2]=='0' for x in p) and not [x for x in pin(T) if x[1]=='TOM'],p)
L=[int(x[0]) for x in pin(T) if x[1]=='LED'];d=[b-a for a,b in zip(L,L[1:])];ck('LED alarme 100 ms',d and all(95<=x<=125 for x in d),d)
req('/api/acao',{'acao':'silencia'});time.sleep(1);T=ms()+1000;time.sleep(3);ck('silenciado',not [x for x in pin(T) if som(x)] and req('/api/estado')[1]['silenciado'])
sens(40,95,300);time.sleep(7);T=ms();time.sleep(1.5);ck('novo alarme volta a tocar',any(som(x) for x in pin(T)))
sens(34.8,55,300);time.sleep(8);e=req('/api/estado')[1]['sens'];ck('histerese temp mantem, umid sai',e['temp']['al'] and not e['umid']['al'],e)
sens(25,55,300);time.sleep(8);ck('alarme encerra',not req('/api/estado')[1]['sens']['temp']['al'])
sens(25,55,900);time.sleep(16);e=req('/api/estado')[1]['sens']['gas'];ck('alarme gas',e['al'] and e['valor']>200,e)
# desabilitar, erro, led
req('/api/config',{'gas':{'on':False},'led':{'ok':{'on':200,'off':400},'erro':{'on':50,'off':250}}});time.sleep(6);e=req('/api/estado')[1]['sens']['gas'];ck('gas desabilitado',not e['on'] and not e['al'] and e['valor'] is None,e)
T=ms()+1000;time.sleep(5);L=[int(x[0]) for x in pin(T) if x[1]=='LED'];d=[b-a for a,b in zip(L,L[1:])];ck('LED ok 200/400',d and all(min(abs(x-200),abs(x-400))<35 for x in d),d)
sens('nan','nan',300);time.sleep(10);e=req('/api/estado')[1]['sens'];ck('erro DHT',not e['temp']['ok'] and e['temp']['valor'] is None,e)
T=ms()+1000;time.sleep(4);L=[int(x[0]) for x in pin(T) if x[1]=='LED'];d=[b-a for a,b in zip(L,L[1:])];ck('LED erro 50/250',d and all(min(abs(x-50),abs(x-250))<35 for x in d),d)
sens(25,55,300);time.sleep(4)
# ajuste e teste
req('/api/config',{'temp':{'offset':-1.5},'buzzer':{'on':False}});time.sleep(4);ck('offset',req('/api/estado')[1]['sens']['temp']['valor']==23.5)
T=ms();c,r=req('/api/acao',{'acao':'teste'});time.sleep(1);ck('teste com buzzer off',r['buzzer'] is False and req('/api/estado')[1]['teste'] and not [x for x in pin(T) if som(x)]);time.sleep(5);ck('teste termina',not req('/api/estado')[1]['teste'])
req('/api/config',{'buzzer':{'on':True}});T=ms();req('/api/acao',{'acao':'teste'});time.sleep(2);ck('teste com buzzer on',any(som(x) for x in pin(T)));time.sleep(5)
c,r=req('/api/config',{'buzzer':{'ativo':False}});ck('trocar para passivo reinicia',r.get('reinicia'),r);time.sleep(7)
T=ms();req('/api/acao',{'acao':'teste'});time.sleep(2);p=[x for x in pin(T) if x[1]=='TOM'];ck('buzzer passivo toca 2700',any(x[2]=='2700' for x in p) and any(x[2]=='0' for x in p),p);time.sleep(5)
# OTA
def ota(b):return req('/api/atualiza',raw=b'--x\r\nContent-Disposition: form-data; name="bin"; filename="a.bin"\r\n\r\n'+b+b'\r\n--x--\r\n',ct='multipart/form-data; boundary=x')
ck('OTA arquivo errado',ota(b'lixo')[0]==400);ck('OTA senha errada',req('/api/atualiza',raw=b'--x\r\n\r\n\xe9abc\r\n--x--',p='zz')[0]==401)
# senha nova e resgate
c,r=req('/api/config',{'senhaWeb':'NovaSenha9'});time.sleep(6);ck('senha antiga cai',req('/api/estado')[0]==401);pw='NovaSenha9';ck('senha nova',req('/api/estado')[0]==200)
sens(25,55,300,0);time.sleep(7);sens(25,55,300,1);time.sleep(5);pw='aurora1234';c,e=req('/api/estado');ck('resgate pelo BOOT',c==200 and e['wifi']['ssid']=='' and req('/api/config')[1]['mqtt']['host']=='127.0.0.1',e)
time.sleep(1);s.kill();br.kill();print(N)
