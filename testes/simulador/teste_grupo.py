import subprocess,time,json,os,shutil,urllib.request,urllib.error,base64,socket
S=os.path.abspath('sim');NOMES=['Sala','Cozinha','Quarto','Garagem'];P=[None]*4;N=[0,0]
def d(i):return f'n{i}'
def sens(i,t,h,m=300,b=1):open(d(i)+'/s.t','w').write(f'{t} {h} {m} {b}');os.rename(d(i)+'/s.t',d(i)+'/sensores.txt')
def liga(i):P[i]=subprocess.Popen([S],cwd=d(i),env={**os.environ,'NODE':str(i),'PORT':str(8100+i),'BASE_MS':'181000'},stdout=open(d(i)+'/s.log','a'))
def desliga(i):P[i].kill();P[i].wait()
def req(i,u,b=None):
    h={'Authorization':'Basic '+base64.b64encode(b'admin:aurora1234').decode(),'X-Aurora':'1','Content-Type':'application/json'}
    try:r=urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{8100+i}'+u,json.dumps(b).encode() if b is not None else None,h),timeout=6);return r.status,json.loads(r.read())
    except urllib.error.HTTPError as e:return e.code,json.loads(e.read() or b'{}')
E_=lambda i:req(i,'/api/estado')[1]
def ck(n,c,x=''):N[0 if c else 1]+=1;print('OK  ' if c else 'ERRO',n,'' if c else x,flush=True)
def toca(i,desde):
    return any(int(l.split()[0])>=desde and ((l.split()[1]=='TOM' and l.split()[2]!='0') or (l.split()[1]=='BUZ0' and l.split()[2]=='1')) for l in open(d(i)+'/pinos.log'))
def agora(i):return E_(i)['uptime']*1000
def leds(i,desde):
    L=[int(l.split()[0]) for l in open(d(i)+'/pinos.log') if l.split()[1]=='LED' and int(l.split()[0])>=desde];return [b-a for a,b in zip(L,L[1:])]
for i in range(4):
    shutil.rmtree(d(i),ignore_errors=True);os.makedirs(d(i));sens(i,25,50);open(d(i)+'/pinos.log','w').close();liga(i)
time.sleep(4)
G={'on':True,'nome':'casa','senha':'GrupoCasa26','sirene':True}
ck('grupo sem senha recusado',req(0,'/api/config',{'grupo':{'on':True,'nome':'x'}})[0]==400)
for i in range(4):c,r=req(i,'/api/config',{'nome':NOMES[i],'grupo':G});ck(f'config {NOMES[i]}',c==200,r)
time.sleep(10)
for i in range(4):
    g=E_(i)['grupo'];ck(f'{NOMES[i]} ve os outros 3 online',len(g['pares'])==3 and all(p['online'] for p in g['pares']) and sorted(p['nome'] for p in g['pares'])==sorted(n for n in NOMES if n!=NOMES[i]),g)
ck('senha do grupo nao aparece','GrupoCasa26' not in json.dumps(req(0,'/api/config')[1]))
# 1 alarme compartilhado
T=[agora(i) for i in range(4)];t0=time.time();sens(0,40,50)
while not E_(0)['sens']['temp']['al'] and time.time()-t0<15:time.sleep(.2)
tl=time.time();ok=[False]*4
while time.time()-tl<4 and not all(ok[1:]):
    for i in range(1,4):ok[i]=ok[i] or toca(i,T[i])
    time.sleep(.1)
print('   alarme local em %.1f s, sirene nos outros em %.1f s depois'%(tl-t0,time.time()-tl))
ck('alarme da Sala toca nos 3 outros',all(ok[1:]))
e=E_(2);ck('Quarto mostra origem',e['grupo']['remoto'] and any(p['nome']=='Sala' and p['alarmes']==['temp'] for p in e['grupo']['pares']),e['grupo'])
# 2 silenciar de outro sensor
req(2,'/api/acao',{'acao':'silencia'});time.sleep(1.5);T=[agora(i) for i in range(4)];time.sleep(3)
ck('silenciar no Quarto cala todos',not any(toca(i,T[i]) for i in range(4)),[toca(i,T[i]) for i in range(4)])
ck('Sala continua em alarme (so a sirene calou)',E_(0)['sens']['temp']['al'] and E_(0)['silenciado'])
ck('LED de alarme continua na Cozinha',(lambda x:x and all(90<x_<130 for x_ in x))(leds(1,T[1])),leds(1,T[1]))
# 3 novo alarme volta a tocar
sens(3,25,95);time.sleep(7);T=[agora(i) for i in range(4)];time.sleep(1.5)
ck('novo alarme na Garagem toca em todos',all(toca(i,T[i]) for i in range(4)))
# 4 tudo normal
sens(0,25,50);sens(3,25,50);time.sleep(9);T=[agora(i) for i in range(4)];time.sleep(2)
ck('alarmes terminam e sirenes param',not any(toca(i,T[i]) for i in range(4)) and not any(E_(i)['grupo']['remoto'] for i in range(4)))
# 5 teste do grupo e teste local
T=[agora(i) for i in range(4)];req(1,'/api/acao',{'acao':'testeGrupo'});time.sleep(2)
ck('teste do grupo toca em todos',all(toca(i,T[i]) for i in range(4)));time.sleep(6);T=[agora(i) for i in range(4)];time.sleep(1.5)
ck('teste do grupo termina',not any(toca(i,T[i]) for i in range(4)))
T=[agora(i) for i in range(4)];req(1,'/api/acao',{'acao':'teste'});time.sleep(2);ck('teste local so na Cozinha',toca(1,T[1]) and not any(toca(i,T[i]) for i in (0,2,3)));time.sleep(5)
# 6 sirene remota desligada
req(2,'/api/config',{'grupo':{'sirene':False}});T=[agora(i) for i in range(4)];sens(0,40,50);time.sleep(8)
ck('Quarto com sirene remota desligada so pisca',not toca(2,T[2]) and toca(1,T[1]) and (lambda x:x and all(90<x_<130 for x_ in x[-6:]))(leds(2,T[2]+5000)),leds(2,T[2]+5000)[-6:])
req(2,'/api/config',{'grupo':{'sirene':True}})
# 7 repeticao (replay) e mensagem adulterada
cap=open(d(0)+'/ultimo_envio.bin','rb').read();sens(0,25,50);time.sleep(9)
rec0=E_(1)['grupo']['recusadas'];T=agora(1);u=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
for _ in range(5):u.sendto(cap,('127.0.0.1',9101));time.sleep(.3)
f=bytearray(cap);f[6+40]^=1;f[6+10]=0x07
for _ in range(3):u.sendto(bytes(f),('127.0.0.1',9101))
time.sleep(2);e=E_(1)
ck('mensagem repetida e adulterada recusadas',not toca(1,T) and not e['grupo']['remoto'] and e['grupo']['recusadas']>=rec0+8,(e['grupo']['recusadas'],rec0))
# 8 senha errada
req(3,'/api/config',{'grupo':{'senha':'OutraSenha99'}});sens(3,40,50);time.sleep(8);T=agora(0);time.sleep(1)
ck('sensor com senha errada e ignorado',not toca(0,T) and not E_(0)['grupo']['remoto'])
sens(3,25,50);time.sleep(28);e=E_(0)
ck('Garagem aparece sem contato e LED de erro',e['grupo']['erro'] and any(p['nome']=='Garagem' and not p['online'] for p in e['grupo']['pares']),e['grupo'])
req(3,'/api/config',{'grupo':{'senha':'GrupoCasa26'}});time.sleep(4);ck('volta ao corrigir a senha',not E_(0)['grupo']['erro'])
# 9 sensor desligado no meio do alarme
sens(0,40,50);time.sleep(8);desliga(0);time.sleep(10);T=[agora(i) for i in (1,2,3)];time.sleep(1.5);e=E_(1)
ck('alarme da Sala continua depois que ela some',all(toca(i,T[k]) for k,i in enumerate((1,2,3))) and any(p['nome']=='Sala' and not p['online'] and p['alarmes'] for p in e['grupo']['pares']),e['grupo'])
req(1,'/api/acao',{'acao':'silencia'});time.sleep(1.5);T=[agora(i) for i in (1,2,3)];time.sleep(2);ck('silenciar cala mesmo com a Sala fora',not any(toca(i,T[k]) for k,i in enumerate((1,2,3))))
sens(0,25,50);liga(0);time.sleep(6);e=E_(1)
ck('Sala religada volta normal (contador novo aceito)',any(p['nome']=='Sala' and p['online'] and not p['alarmes'] for p in e['grupo']['pares']) and not e['grupo']['remoto'],e['grupo'])
ck('Sala lembra os outros 3 depois de religar',len(E_(0)['grupo']['pares'])==3)
# 10 tirar da lista
open(d(3)+'/radio_off','w').close();time.sleep(10);g=[p for p in E_(1)['grupo']['pares'] if p['nome']=='Garagem'][0]
req(1,'/api/acao',{'acao':'esquecePar','mac':g['mac']});ck('tirar Garagem da lista',all(p['nome']!='Garagem' for p in E_(1)['grupo']['pares']))
os.remove(d(3)+'/radio_off');time.sleep(4);ck('Garagem volta sozinha',any(p['nome']=='Garagem' and p['online'] for p in E_(1)['grupo']['pares']))
for p in P:p.kill()
print(N)
