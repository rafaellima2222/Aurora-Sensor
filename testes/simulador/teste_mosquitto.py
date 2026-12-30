# Quatro sensores + Mosquitto real, com a configuracao de servidor-mqtt/
import subprocess,time,json,os,shutil,urllib.request,base64,sys
SV=sys.argv[1] if len(sys.argv)>1 else '../../servidor-mqtt'
S=os.path.abspath('sim');NOMES=['Sala','Cozinha','Quarto','Garagem'];P=[];N=[0,0]
def ck(n,c,x=''):N[0 if c else 1]+=1;print('OK  ' if c else 'ERRO',n,'' if c else x,flush=True)
def d(i):return f'n{i}'
def sens(i,t,h=50,m=300):open(d(i)+'/s.t','w').write(f'{t} {h} {m} 1');os.rename(d(i)+'/s.t',d(i)+'/sensores.txt')
def req(i,u,b=None):
    h={'Authorization':'Basic '+base64.b64encode(b'admin:aurora1234').decode(),'X-Aurora':'1','Content-Type':'application/json'}
    return json.loads(urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{8100+i}'+u,json.dumps(b).encode() if b is not None else None,h),timeout=8).read())
E_=lambda i:req(i,'/api/estado')
shutil.rmtree('mq',ignore_errors=True);os.makedirs('mq/data');M=os.path.abspath('mq')
c=open(SV+'/config/mosquitto.conf').read().replace('/mosquitto/config/senhas',M+'/senhas').replace('/mosquitto/config/permissoes.acl',M+'/permissoes.acl').replace('/mosquitto/data/',M+'/data/').replace('listener 1883','listener 18840 127.0.0.1')
if os.getuid()==0:c+='\nuser root\n'
open('mq/m.conf','w').write(c);shutil.copy(SV+'/config/permissoes.acl','mq/permissoes.acl');os.chmod('mq/permissoes.acl',0o600)
subprocess.run(['mosquitto_passwd','-c','-b','mq/senhas','servidor','SenhaServidor1'],check=True);subprocess.run(['mosquitto_passwd','-b','mq/senhas','sensores','SenhaSensores1'],check=True)
mq=subprocess.Popen(['mosquitto','-c','mq/m.conf'],stdout=open('mq/log','w'),stderr=subprocess.STDOUT);time.sleep(1)
def cli(cmd,u,s,*a):return ['mosquitto_'+cmd,'-h','127.0.0.1','-p','18840','-u',u,'-P',s,*a]
sv=lambda cmd,*a:cli(cmd,'servidor','SenhaServidor1',*a)
sub=subprocess.Popen(sv('sub','-t','auroralab/#','-v'),stdout=open('mq/rx','w'))
for i in range(4):
    shutil.rmtree(d(i),ignore_errors=True);os.makedirs(d(i));sens(i,24+i*.7,50+i*2);open(d(i)+'/pinos.log','w').close()
    P.append(subprocess.Popen([S],cwd=d(i),env={**os.environ,'NODE':str(i),'PORT':str(8100+i),'BASE_MS':'181000'},stdout=open(d(i)+'/s.log','a')))
time.sleep(6)
for i in range(4):
    req(i,'/api/acao',{'acao':'calibraGas'})
    req(i,'/api/config',{'nome':NOMES[i],'grupo':{'on':True,'nome':'casa','senha':'GrupoCasa26'},'rede':{'ssid':'RedeBoa','senha':'segredo123'},'mqtt':{'on':True,'host':'127.0.0.1','porta':18840,'user':'sensores','senha':'SenhaSensores1','intervalo':5}})
time.sleep(16);rx=lambda:open('mq/rx').read().splitlines()
ids=[E_(i)['id'] for i in range(4)];ck('os 4 conectam com usuario e senha',all(E_(i)['mqtt']['con'] for i in range(4)),[E_(i)['mqtt'] for i in range(4)])
ck('status e telemetria dos 4 chegam',all(any(l==f'auroralab/{x}/status online' for l in rx()) and any(l.startswith(f'auroralab/{x}/telemetria ') for l in rx()) for x in ids),rx()[:4])
n=len(rx());sens(1,41);time.sleep(8);ck('alarme da Cozinha chega ao servidor',any(l.startswith(f'auroralab/{ids[1]}/alarme') and '"ativo":true' in l for l in rx()[n:]))
ck('os outros 3 veem o alarme pelo grupo',all(E_(i)['grupo']['remoto'] for i in (0,2,3)))
subprocess.run(cli('pub','sensores','SenhaSensores1','-i','aurora-intruso','-t','auroralab/todos/comando','-m','{"acao":"desabilitar"}'),capture_output=True);time.sleep(2)
ck('usuario dos sensores nao consegue mandar comando',all(E_(i)['sireneOff']==0 for i in range(4)))
r=subprocess.run(['mosquitto_pub','-h','127.0.0.1','-p','18840','-t','auroralab/todos/comando','-m','x'],capture_output=True);ck('sem senha nao entra',r.returncode!=0)
subprocess.run(sv('pub','-t','auroralab/todos/comando','-m','{"acao":"desabilitar","minutos":60}'));time.sleep(2);ck('servidor desabilita a sirene dos 4',all(E_(i)['sireneOff']>3000 for i in range(4)))
subprocess.run(sv('pub','-t',f'auroralab/{ids[2]}/comando','-m','{"acao":"habilitar"}'));time.sleep(2);ck('comando para um so',[E_(i)['sireneOff']>0 for i in range(4)]==[True,True,False,True])
subprocess.run(sv('pub','-t','auroralab/todos/comando','-m','{"acao":"habilitar"}'));time.sleep(2);ck('servidor religa os 4',all(E_(i)['sireneOff']==0 for i in range(4)))
P[3].kill();P[3].wait();time.sleep(50);ck('sensor desligado vira offline sozinho',any(l==f'auroralab/{ids[3]}/status offline' for l in rx()),rx()[-3:])
print('exemplo:',[l for l in rx() if '/telemetria' in l][-1])
[p.kill() for p in P];sub.kill();mq.kill();print(N)
