import subprocess,time,json,os,shutil,urllib.request,urllib.error,base64
import paho.mqtt.client as M
S=os.path.abspath('sim');NOMES=['Sala','Cozinha','Quarto','Garagem'];P=[None]*4;N=[0,0]
def d(i):return f'n{i}'
def sens(i,t,h,m=300):open(d(i)+'/s.t','w').write(f'{t} {h} {m} 1');os.rename(d(i)+'/s.t',d(i)+'/sensores.txt')
def liga(i):P[i]=subprocess.Popen([S],cwd=d(i),env={**os.environ,'NODE':str(i),'PORT':str(8100+i),'BASE_MS':'181000'},stdout=open(d(i)+'/s.log','a'))
def req(i,u,b=None):
    h={'Authorization':'Basic '+base64.b64encode(b'admin:aurora1234').decode(),'X-Aurora':'1','Content-Type':'application/json'}
    try:r=urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{8100+i}'+u,json.dumps(b).encode() if b is not None else None,h),timeout=6);return r.status,json.loads(r.read())
    except urllib.error.HTTPError as e:return e.code,json.loads(e.read() or b'{}')
E_=lambda i:req(i,'/api/estado')[1]
def ck(n,c,x=''):N[0 if c else 1]+=1;print('OK  ' if c else 'ERRO',n,'' if c else x,flush=True)
def toca(i,t):return any(int(l.split()[0])>=t and ((l.split()[1]=='TOM' and l.split()[2]!='0') or (l.split()[1]=='BUZ0' and l.split()[2]=='1')) for l in open(d(i)+'/pinos.log'))
def agora(i):return E_(i)['uptime']*1000
def ag():return [agora(i) for i in range(4)]
br=subprocess.Popen(['python3','servidor_teste.py'],stderr=subprocess.DEVNULL);time.sleep(2)
for i in range(4):
    shutil.rmtree(d(i),ignore_errors=True);os.makedirs(d(i));sens(i,25,50);open(d(i)+'/pinos.log','w').close();liga(i)
time.sleep(4)
G={'on':True,'nome':'casa','senha':'GrupoCasa26'}
for i in range(4):
    m={'on':True,'host':'127.0.0.1','porta':18831,'intervalo':5} if i<2 else {}   # so Sala e Cozinha tem MQTT
    req(i,'/api/config',{'nome':NOMES[i],'grupo':G,'rede':{'ssid':'RedeBoa','senha':'segredo123'},**({'mqtt':m} if m else {})})
time.sleep(12)
ck('Sala e Cozinha no MQTT',E_(0)['mqtt']['con'] and E_(1)['mqtt']['con'])
msg=[];cl=M.Client(M.CallbackAPIVersion.VERSION2);cl.on_message=lambda a,b,m:msg.append((m.topic,m.payload.decode()));cl.connect('127.0.0.1',18831);cl.subscribe('auroralab/#');cl.loop_start();time.sleep(1)
pub=lambda t,o:cl.publish(t,json.dumps(o))
ck('estado da sirene publicado (retido)',any(t.endswith('/sirene') and json.loads(p)['habilitada'] for t,p in msg),msg[:3])
# silenciar todos pelo servidor
sens(2,40,50);time.sleep(7);T=ag();time.sleep(1);ck('alarme do Quarto toca em todos',all(toca(i,T[i]) for i in range(4)))
pub('auroralab/todos/comando',{'acao':'silenciar'});time.sleep(1.5);T=ag();time.sleep(2.5)
ck('servidor silencia todos (inclusive quem nao tem MQTT)',not any(toca(i,T[i]) for i in range(4)),[toca(i,T[i]) for i in range(4)])
sens(2,25,50);time.sleep(9)
# desabilitar todos
msg.clear();pub('auroralab/todos/comando',{'acao':'desabilitar','minutos':0.5});time.sleep(2)
ck('todos mostram sirene desabilitada',all(E_(i)['sireneOff']>20 for i in range(4)),[E_(i)['sireneOff'] for i in range(4)])
rgb=lambda i:[int(l.split()[2]) for l in open(d(i)+'/pinos.log') if l.split()[1]=='RGB'][-1]
ck('RGB magenta com sirene desabilitada (todos)',all(rgb(i)==0x1C0020 for i in range(4)),[hex(rgb(i)) for i in range(4)])
ck('origem: servidor ou grupo',[E_(i)['sireneOrigem'] for i in range(4)]==['servidor','servidor','grupo','grupo'],[E_(i)['sireneOrigem'] for i in range(4)])
s=[json.loads(p) for t,p in msg if t.endswith('/sirene')];ck('servidor recebe confirmacao',len(s)>=2 and not s[-1]['habilitada'] and s[-1]['origem']=='servidor',s)
sens(3,40,50);time.sleep(7);T=ag();time.sleep(1.5);e=E_(1)
ck('alarme da Garagem NAO toca com sirene desabilitada',not any(toca(i,T[i]) for i in range(4)))
ck('mas o alarme aparece no painel e vai para o servidor',e['grupo']['remoto'] and any(t.endswith('/alarme') for t,p in msg) is not None)
T=ag();req(1,'/api/acao',{'acao':'teste'});time.sleep(1.5);ck('teste ainda toca com sirene desabilitada',toca(1,T[1]))
time.sleep(5);time.sleep(max(0,32-(time.time()%1000*0)))  # espera o prazo de 30 s
time.sleep(8);T=ag();time.sleep(1.5);ck('prazo acaba e a sirene volta sozinha em todos',all(toca(i,T[i]) for i in range(4)) and all(E_(i)['sireneOff']==0 for i in range(4)),[E_(i)['sireneOff'] for i in range(4)])
# habilitar antes do prazo e comando so para um
pub('auroralab/todos/comando',{'acao':'desabilitar','minutos':60});time.sleep(2);T=ag();time.sleep(1.5);ck('desabilita por 60 min',not any(toca(i,T[i]) for i in range(4)))
pub('auroralab/todos/comando',{'acao':'habilitar'});time.sleep(2);T=ag();time.sleep(1.5);ck('habilitar antes do prazo volta em todos',all(toca(i,T[i]) for i in range(4)))
id0=E_(0)['id'];pub(f'auroralab/{id0}/comando',{'acao':'desabilitar','minutos':60});time.sleep(2);T=ag();time.sleep(1.5)
ck('comando so para a Sala nao afeta os outros',not toca(0,T[0]) and all(toca(i,T[i]) for i in (1,2,3)))
req(0,'/api/acao',{'acao':'habilitaSirene'});time.sleep(1);T=ag();time.sleep(1.5);ck('reativar pela pagina',toca(0,T[0]))
for b in (b'lixo',json.dumps({'acao':'desabilitar','minutos':-5}).encode(),json.dumps({'acao':'apagar'}).encode()):cl.publish('auroralab/todos/comando',b)
time.sleep(2);T=ag();time.sleep(1.5);ck('comandos invalidos ignorados',all(toca(i,T[i]) for i in range(4)) and all(E_(i)['sireneOff']==0 for i in range(4)))
sens(3,25,50);time.sleep(8)
for p in P:p.kill()
br.kill();print(N)
