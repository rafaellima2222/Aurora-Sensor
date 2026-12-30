import subprocess,os,time,json,base64,urllib.request,shutil,sys
IMG=sys.argv[1];S=os.path.abspath('sim');P=[]
def d(i):return f'n{i}'
def sens(i,t,h,m=300):open(d(i)+'/s.t','w').write(f'{t} {h} {m} 1');os.rename(d(i)+'/s.t',d(i)+'/sensores.txt')
def req(i,u,b):
    h={'Authorization':'Basic '+base64.b64encode(b'admin:'+PW).decode(),'X-Aurora':'1','Content-Type':'application/json'}
    return urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{8100+i}'+u,json.dumps(b).encode(),h),timeout=8).read()
mq=subprocess.Popen(['mosquitto','-c','mq/m.conf'],stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT);time.sleep(1)
for i,(n,t,h) in enumerate((('Sala',24.6,55),('Cozinha',26.1,61),('Quarto',23.8,52),('Garagem',27.3,48))):
    shutil.rmtree(d(i),ignore_errors=True);os.makedirs(d(i));sens(i,t,h);P.append(subprocess.Popen([S],cwd=d(i),env={**os.environ,'NODE':str(i),'PORT':str(8100+i),'MAC':f'40:4c:ca:51:3a:{0x10+i*0x24:02x}','BASE_MS':str(8000000+i*60000)},stdout=subprocess.DEVNULL))
time.sleep(6);PW=b'aurora1234'
for i,n in enumerate(('Sala','Cozinha','Quarto','Garagem')):
    req(i,'/api/acao',{'acao':'calibraGas'});req(i,'/api/config',{'nome':n,'senhaWeb':'MinhaSenha1','grupo':{'on':True,'nome':'casa','senha':'GrupoCasa26'},'rede':{'ssid':'RedeBoa','senha':'segredo123'},'mqtt':{'on':True,'host':'127.0.0.1','porta':18840,'user':'sensores','senha':'SenhaSensores1','intervalo':5}})
PW=b'MinhaSenha1';time.sleep(18)
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']);c=b.new_context(viewport={'width':390,'height':700},device_scale_factor=2,http_credentials={'username':'admin','password':'MinhaSenha1'});g=c.new_page();er=[];g.on('pageerror',lambda e:er.append(str(e)))
    g.goto('http://127.0.0.1:8100/');g.wait_for_timeout(4000);sh=lambda n:g.screenshot(path=f'{IMG}/{n}.png',full_page=True);sh('tela-painel')
    for a,n in (('Sensores','sensores'),('LED e buzzer','led-buzzer'),('Grupo','grupo'),('Rede','rede'),('MQTT','mqtt'),('Sistema','sistema')):
        g.get_by_role('tab',name=a).click()
        if a=='Rede':g.uncheck('[name="rede.dhcp"]');[g.fill(f'[name="rede.{k}"]',v) for k,v in (('ip','192.168.1.51'),('gw','192.168.1.1'))]
        if a=='MQTT':g.fill('[name="mqtt.host"]','192.168.1.10');g.fill('[name="mqtt.porta"]','1883')
        g.wait_for_timeout(300);sh('tela-'+n)
    g.get_by_role('tab',name='Painel').click();sens(1,41.2,61);g.wait_for_timeout(10500);sh('tela-alarme')
    print(er);b.close()
[x.kill() for x in P];mq.kill()
from PIL import Image
o=[]
for n in ('painel','alarme','sensores','led-buzzer','grupo','rede','mqtt','sistema'):
    i=Image.open(f'{IMG}/tela-{n}.png').convert('RGB');i.save(f'{IMG}/tela-{n}.png',optimize=False);o.append(i.resize((390,i.height//2)));print(n,i.size)
W=Image.new('RGB',(4*400,max(i.height for i in o[:4])+max(i.height for i in o[4:])+20),'#888')
y2=max(i.height for i in o[:4])+20
for k,i in enumerate(o):W.paste(i,(k%4*400,0 if k<4 else y2))
W.save('telas.png')
