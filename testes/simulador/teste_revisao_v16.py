# Defeitos achados na revisao da V1.6: LED piscando erro, rede propria cedo demais, volta do Wi-Fi, prazo da sirene, troca de grupo
import subprocess,time,json,os,shutil,urllib.request,base64
import paho.mqtt.client as M
S=os.path.abspath('sim');P={};N=[0,0]
def ck(n,c,x=''):N[0 if c else 1]+=1;print('OK  ' if c else 'ERRO',n,'' if c else x,flush=True)
def d(i):return f'n{i}'
def novo(i):shutil.rmtree(d(i),ignore_errors=True);os.makedirs(d(i));open(d(i)+'/s.t','w').write('25 50 300 1');os.rename(d(i)+'/s.t',d(i)+'/sensores.txt');open(d(i)+'/pinos.log','w').close()
def liga(i,b=181000):P[i]=subprocess.Popen([S],cwd=d(i),env={**os.environ,'NODE':str(i),'PORT':str(8100+i),'BASE_MS':str(b)},stdout=open(d(i)+'/s.log','a'))
def desliga(i):P[i].kill();P[i].wait()
def req(i,u,b=None):
    h={'Authorization':'Basic '+base64.b64encode(b'admin:aurora1234').decode(),'X-Aurora':'1','Content-Type':'application/json'}
    return json.loads(urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{8100+i}'+u,json.dumps(b).encode() if b is not None else None,h),timeout=12).read())
E_=lambda i:req(i,'/api/estado')
R={'ssid':'RedeBoa','senha':'segredo123'};G={'on':True,'nome':'casa','senha':'GrupoCasa26'}
# 1 rede propria so depois de 30 s, em qualquer milissegundo de partida
novo(0);liga(0);time.sleep(1.5);req(0,'/api/config',{'rede':{**R,'ssid':'NaoExiste'}});time.sleep(1);desliga(0);n=0
for k in range(12):liga(0,181000+k);time.sleep(1.5);n+=E_(0)['wifi']['ap'];(desliga(0) if k<11 else None)
ck('rede propria nao liga antes da hora',n==0,f'{n} de 12');time.sleep(31);ck('rede propria liga depois de 30 s',E_(0)['wifi']['ap']);desliga(0)
# 2 quatro sensores normais nao piscam erro
for i in range(4):novo(i);liga(i,181000+i*7)
time.sleep(3)
for i in range(4):req(i,'/api/acao',{'acao':'calibraGas'});req(i,'/api/config',{'nome':f'S{i}','grupo':G,'rede':R})
time.sleep(14);ini=[len(open(d(i)+'/pinos.log').readlines()) for i in range(4)];time.sleep(60)
x=[sum(' RGB ' in l for l in open(d(i)+'/pinos.log').readlines()[ini[i]:]) for i in range(4)];ck('LED fica verde com tudo certo',sum(x)==0,x)
# 3 roteador cai: grupo segue, volta em ate 40 s; com celular na rede propria tambem volta
for i in range(4):open(d(i)+'/semwifi','w').close()
open(d(1)+'/celular','w').close();time.sleep(20);e=E_(0);ck('sem roteador: rede propria ainda desligada aos 20 s',not e['wifi']['con'] and not e['wifi']['ap'],e['wifi'])
ck('sem roteador: grupo continua na lista',all(p['online'] for p in e['grupo']['pares']));time.sleep(16);ck('sem roteador: rede propria liga',E_(0)['wifi']['ap'])
for i in range(4):os.remove(d(i)+'/semwifi')
time.sleep(34);ck('roteador volta: reconecta sozinho',E_(0)['wifi']['con']);ck('com celular conectado, espera mais',not E_(1)['wifi']['con'])
time.sleep(155);ck('com celular conectado, volta em 3 min',E_(1)['wifi']['con'])
# queda curta
open(d(2)+'/semwifi','w').close();time.sleep(1);os.remove(d(2)+'/semwifi');time.sleep(5);ck('queda curta: volta em poucos segundos',E_(2)['wifi']['con'])
# 4 prazo novo da sirene chega ao servidor
br=subprocess.Popen(['python3','servidor_teste.py'],stderr=subprocess.DEVNULL);time.sleep(2);st=[]
cl=M.Client(M.CallbackAPIVersion.VERSION2);cl.on_message=lambda a,b,m:st.append((m.topic,m.payload.decode()));cl.connect('127.0.0.1',18831);cl.subscribe('#');cl.loop_start()
for i in(0,3):req(i,'/api/config',{'mqtt':{'on':True,'host':'127.0.0.1','porta':18831,'intervalo':5,'topico':f'casa/{i}'}})
time.sleep(18);sr=lambda i:[json.loads(b) for a,b in st if a==f'casa/{i}/sirene']
st.clear();cl.publish('auroralab/todos/comando','{"acao":"desabilitar","minutos":10}');time.sleep(3)
ck('desabilitar avisa uma vez so',len(sr(0))==1 and len(sr(3))==1,(sr(0),sr(3)));st.clear()
cl.publish('auroralab/todos/comando','{"acao":"desabilitar","minutos":60}');time.sleep(3)
ck('prazo novo e publicado',len(sr(0))==1 and 3590<=sr(0)[0]['restante_s']<=3600,sr(0));req(0,'/api/acao',{'acao':'habilitaSirene'})
# 5 trocar de grupo limpa a lista antiga
req(0,'/api/config',{'grupo':{'nome':'outro'}});time.sleep(9);e=E_(0)['grupo'];ck('trocar de grupo esvazia a lista',e['pares']==[] and not e['erro'],e)
req(0,'/api/config',{'grupo':{'nome':'casa'}});time.sleep(9);ck('voltar ao grupo refaz a lista',len(E_(0)['grupo']['pares'])==3)
for i in P:P[i].kill()
br.kill();print(N)
