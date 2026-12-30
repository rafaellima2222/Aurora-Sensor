import subprocess,time,json,os,shutil,urllib.request,base64
N=[0,0];S=os.path.abspath('sim')
def ck(n,c,x=''):N[0 if c else 1]+=1;print('OK  ' if c else 'ERRO',n,'' if c else x,flush=True)
def req(u,b=None):
    h={'Authorization':'Basic '+base64.b64encode(b'admin:aurora1234').decode(),'X-Aurora':'1','Content-Type':'application/json'}
    r=urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8100'+u,json.dumps(b).encode() if b is not None else None,h),timeout=6);return json.loads(r.read())
def sens(t,h):open('r/s.t','w').write(f'{t} {h} 300 1');os.rename('r/s.t','r/sensores.txt')
def cores(desde):return [int(l.split()[2]) for l in open('r/pinos.log') if l.split()[1]=='RGB' and int(l.split()[0])>=desde]
def ult():c=cores(0);return c[-1] if c else None
def ms():return req('/api/estado')['uptime']*1000
shutil.rmtree('r',ignore_errors=True);os.makedirs('r');sens(25,50);open('r/pinos.log','w').close()
p=subprocess.Popen([S],cwd='r',env={**os.environ,'NODE':'0','PORT':'8100','BASE_MS':'1000'},stdout=subprocess.DEVNULL);time.sleep(5)
# sem Wi-Fi configurado conta como erro: configura um Wi-Fi que conecta
req('/api/config',{'rede':{'ssid':'RedeBoa','senha':'segredo123'}});time.sleep(8)
ck('azul enquanto o MQ-135 aquece',ult()==0x000028,hex(ult() or 0))
p.kill();p.wait();p=subprocess.Popen([S],cwd='r',env={**os.environ,'NODE':'0','PORT':'8100','BASE_MS':'181000'},stdout=subprocess.DEVNULL);time.sleep(5)
ck('verde com tudo certo',ult()==0x002200,hex(ult() or 0))
T=ms();sens(40,50);time.sleep(8);c=cores(T+5000);ck('vermelho piscando no alarme',0x280000 in c and 0x030000 in c and set(c)<={0x280000,0x030000},[hex(x) for x in c[-6:]])
sens(25,50);time.sleep(9);ck('volta ao verde',ult()==0x002200,hex(ult() or 0))
req('/api/config',{'temp':{'on':True}});sens('nan',50);time.sleep(10);ck('amarelo com erro de sensor',ult()==0x1E1000,hex(ult() or 0))
sens(25,50);time.sleep(6)
c=urllib.request
req('/api/config',{'mqtt':{'on':False}})
# sirene desabilitada (via acao local nao existe; usa o estado interno pelo grupo? usa comando MQTT simulado nao disponivel) -> testa pela API de teste
req('/api/config',{'led':{'rgb':False}});time.sleep(1.5);ck('desligar na pagina apaga o RGB',ult()==0,hex(ult() or 0))
req('/api/config',{'led':{'rgb':True}});time.sleep(1.5);ck('religar volta ao verde',ult()==0x002200,hex(ult() or 0))
ck('opcao aparece na configuracao',req('/api/config')['led']['rgb'] is True)
p.kill();print(N)
