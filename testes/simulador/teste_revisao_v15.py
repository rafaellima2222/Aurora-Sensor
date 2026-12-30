# Defeitos achados na revisao da V1.5: MQTT travado, avisos repetidos, status offline, memoria zerada, 49 dias
import subprocess,time,json,os,shutil,glob,urllib.request,urllib.error,base64,socket,struct,threading
import paho.mqtt.client as M
S=os.path.abspath('sim');P={};N=[0,0]
def ck(n,c,x=''):N[0 if c else 1]+=1;print('OK  ' if c else 'ERRO',n,'' if c else x,flush=True)
def d(i):return f'n{i}'
def sens(i,t,h=50,m=300):open(d(i)+'/s.t','w').write(f'{t} {h} {m} 1');os.rename(d(i)+'/s.t',d(i)+'/sensores.txt')
def liga(i,base='181000'):P[i]=subprocess.Popen([S],cwd=d(i),env={**os.environ,'NODE':str(i),'PORT':str(8100+i),'BASE_MS':base},stdout=open(d(i)+'/s.log','a'))
def desliga(i):P[i].kill();P[i].wait()
def req(i,u,b=None,t=12):
    h={'Authorization':'Basic '+base64.b64encode(b'admin:aurora1234').decode(),'X-Aurora':'1','Content-Type':'application/json'}
    try:r=urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{8100+i}'+u,json.dumps(b).encode() if b is not None else None,h),timeout=t);return r.status,json.loads(r.read())
    except urllib.error.HTTPError as e:return e.code,json.loads(e.read() or b'{}')
E_=lambda i:req(i,'/api/estado')[1]
for i in range(2):shutil.rmtree(d(i),ignore_errors=True);os.makedirs(d(i));sens(i,25);open(d(i)+'/pinos.log','w').close();liga(i)
time.sleep(4)
R={'ssid':'RedeBoa','senha':'segredo123'};G={'on':True,'nome':'casa','senha':'GrupoCasa26'}
for i,n in enumerate(('Sala','Cozinha')):req(i,'/api/config',{'nome':n,'grupo':G,'rede':R})
time.sleep(10);ck('dois sensores se enxergam',len(E_(0)['grupo']['pares'])==1 and E_(1)['grupo']['pares'][0]['online'])
# escuta o "radio" como se fosse o no 7
u=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);u.bind(('127.0.0.1',9107));cap=[]
def ouve():
    while True:
        b=u.recv(512);cap.append((time.time(),b[5],b[6+4],b[6:]))
threading.Thread(target=ouve,daemon=True).start()
# 1 avisos repetidos
cap.clear();req(0,'/api/acao',{'acao':'silencia'});time.sleep(1.5);k=[c for c in cap if c[1]==0 and c[2]==2]
ck('silenciar sai 4 vezes no radio',len(k)==4,len(k))
# 2 servidor MQTT que aceita e nunca responde: trava o loop, nao pode travar o grupo
z=socket.socket();z.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1);z.bind(('127.0.0.1',18899));z.listen(9)
req(0,'/api/config',{'mqtt':{'on':True,'host':'127.0.0.1','porta':18899}});time.sleep(1);cap.clear();t0=time.time();time.sleep(36)
q=[c[0] for c in cap if c[1]==0 and c[2]==1];mx=max(b-a for a,b in zip(q,q[1:]));print('   maior silencio no radio com MQTT travado: %.2f s'%mx)
ck('grupo continua a cada 2 s com o MQTT travado',mx<2.6,mx)
req(0,'/api/config',{'mqtt':{'on':False}})
# 3 status offline
br=subprocess.Popen(['python3','servidor_teste.py'],stderr=subprocess.DEVNULL);time.sleep(2);st=[]
cl=M.Client(M.CallbackAPIVersion.VERSION2);cl.on_message=lambda a,b,m:st.append((m.topic,m.payload.decode()));cl.connect('127.0.0.1',18831);cl.subscribe('#');cl.loop_start()
req(0,'/api/config',{'mqtt':{'on':True,'host':'127.0.0.1','porta':18831,'intervalo':5,'topico':'casa/velho'}});time.sleep(18)
ck('conectou',('casa/velho/status','online') in st,st[:3]);st.clear()
req(0,'/api/config',{'mqtt':{'topico':'casa/novo'}});time.sleep(4);ck('topico antigo fica offline ao trocar',('casa/velho/status','offline') in st,st[:4])
time.sleep(15);st.clear();req(0,'/api/acao',{'acao':'reinicia'});time.sleep(3);ck('reiniciar publica offline',('casa/novo/status','offline') in st,st[:4])
time.sleep(5);ck('volta online sozinho',('casa/novo/status','online') in st,st[:6])
# 4 memoria zerada volta ao grupo
desliga(0);[os.remove(f) for f in glob.glob(d(0)+'/nvs_*')];liga(0);time.sleep(4);req(0,'/api/config',{'nome':'Sala','grupo':G,'rede':R});time.sleep(12)
p=E_(1)['grupo']['pares'][0];ck('sensor zerado e aceito de novo',p['online'] and p['visto']<4,p)
# 5 nome longo com acento nao e cortado ao meio
req(0,'/api/config',{'nome':'Escritório do andar 2 açã'});time.sleep(10);n=E_(1)['grupo']['pares'][0]['nome'];ck('nome longo sem letra quebrada','\ufffd' not in n and 'Escrit' in n,n)
# 6 virada dos 49 dias: millis() volta a zero sem voltar a aquecer
desliga(0);liga(0,str(2**32-25000));time.sleep(8);a=E_(0);time.sleep(24);b=E_(0)
ck('virada do millis nao volta a aquecer',not a['sens']['gas']['aquece'] and b['uptime']>a['uptime']+15 and not b['sens']['gas']['aquece'],(a['uptime'],b['uptime'],b['sens']['gas']))
for i in P:P[i].kill()
br.kill();print(N)
