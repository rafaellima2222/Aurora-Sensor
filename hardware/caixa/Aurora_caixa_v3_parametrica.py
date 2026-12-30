# Aurora Sensor - caixa v3 (mm). Placa perfurada 5 x 7 cm, tampa de pressao, LED e MQ-135 na tampa
import cadquery as cq
PAR=2.4; FUNDO=2.4; TAMPA=3.0; H=30.0; LX=72.0
Y_DHT=26.0; Y_PL=74.0; Y_MQ=32.0; DIV=2.0
PLX,PLY,PLE=50.0,70.0,1.6; FOLGA=0.5; PE=5.0
R_EXT=8.0; R_INT=R_EXT-PAR
FURO_JACK=8.0; FURO_LED=5.2; ABA_LED=6.2     # 6,2 = aba do LED de 5 mm + folga
MQ_FURO=21.5; MQ_ALT=17.0; MQ_SAI=6.0         # MEDIR a altura: plaquinha ate o topo da cabeca
MQ_LX,MQ_LY,MQ_E,MQ_FOLGA=32.0,20.0,1.6,0.6   # MEDIR a plaquinha do sensor
MQ_R=MQ_ALT-TAMPA-MQ_SAI                      # altura dos apoios sob a tampa
F_ANEL=0.25; E_ANEL=1.5; TR_L=12.0; TR_H=12.0; DENTE=0.8; PULO=0.55   # trava de pressao
LY=Y_DHT+DIV+Y_PL+DIV+Y_MQ
y1=Y_DHT; y2=y1+DIV; y3=y2+Y_PL; y4=y3+DIV; TOPO=FUNDO+H; Zb=FUNDO+PE+PLE
DHT_LARG=15.1; XC=LX/2
def B(x,y,z,dx,dy,dz): return cq.Workplane('XY').box(dx,dy,dz,centered=False).translate((x,y,z))
def Cil(x,y,z,d,h): return cq.Workplane('XY').circle(d/2).extrude(h).translate((x,y,z))
def RR(x,y,z,dx,dy,dz,r): return B(x,y,z,dx,dy,dz).edges('|Z').fillet(r)
def CX(x,y,z,d,l): return cq.Workplane('YZ').circle(d/2).extrude(l).translate((x,y,z))
# ---------------- base
b=RR(-PAR,-PAR,0,LX+2*PAR,LY+2*PAR,TOPO,R_EXT).cut(RR(0,0,FUNDO,LX,LY,H+1,R_INT))
for y,s in((-PAR,-1),(LY+PAR,1)):
    a=RR(XC-12,y-12,0,24,24,4,5).cut(B(0,0 if s<0 else LY-40,-1,LX,40,9)).cut(Cil(XC,y+s*6.2,-1,4.5,9)); b=b.union(a)
ZD=TOPO-3.5
for y in(y1,y3): b=b.union(B(-.5,y,FUNDO-.5,LX+1,DIV,ZD-FUNDO+.5)).cut(B(LX-13,y-1,ZD-9,9,DIV+2,10))
px,py=2.5,y2+(Y_PL-PLY)/2
for ix in(0,1):                              # apoios; canto vazado aceita placa de canto redondo ou reto
    for iy in(0,1):
        cx=px+ix*PLX; cy=py+iy*PLY; sx=1-2*ix; sy=1-2*iy
        b=b.union(RR(min(cx,cx+sx*6),min(cy,cy+sy*6),FUNDO-.5,6,6,PE+.5,1.2))
        ex=cx-sx*FOLGA; ey=cy-sy*FOLGA; h=PE+PLE+1.5+.5; e=1.5
        q=RR(min(ex-sx*e,ex+sx*8),min(ey-sy*e,ey+sy*8),FUNDO-.5,8+e,8+e,h,1.4)
        q=q.cut(B(min(ex,ex+sx*9),min(ey,ey+sy*9),FUNDO-1,9,9,h+2)); b=b.union(q)
g=DHT_LARG+.5; dx=XC-10; dy=Y_DHT/2          # berco do DHT22
b=b.union(B(dx,dy-g/2-1.6,FUNDO-.5,20,g+3.2,5.5)).union(B(dx,dy-g/2-1.6,FUNDO+4,20,1.6,6)).union(B(dx,dy+g/2,FUNDO+4,20,1.6,6))
b=b.cut(B(dx+8.2,dy-g/2-2.6,FUNDO+1.5,3.6,g+5.2,2))
Z0=FUNDO+5; HZ=12.5; cort=None
def add(s):
    global cort; cort=s if cort is None else cort.union(s)
for i in range(9):
    x=XC-21.25+i*5; add(B(x,-PAR-1,Z0,2.5,PAR+2,HZ)); add(B(x,LY-1,Z0,2.5,PAR+2,HZ))
for xx in(-PAR-1,LX-1):
    for i in range(3): add(B(xx,8+i*5,Z0,PAR+2,2.5,HZ)); add(B(xx,y4+7+i*5,Z0,PAR+2,2.5,HZ))
    for i in range(5): add(B(xx,y2+34+i*5,Z0+4,PAR+2,2.5,HZ-4))
b=b.cut(cort)
jy,jz=y2+11,FUNDO+17
b=b.cut(CX(LX-1,jy,jz,FURO_JACK,PAR+2))
# ---------------- trava de pressao
ZT=TOPO-TR_H+2.0                             # altura do meio do dente
YT=(y2+28,y2+60)
LINS=[('x',0,y,1) for y in YT]+[('x',LX,y,-1) for y in YT]+[('y',0,XC,1),('y',LY,XC,-1)]
def cunha(eixo,pos,c,s,larg,prof,meia,rec):
    # triangulo 45 graus saindo da face do anel para dentro da parede
    f=pos+s*rec                              # face de onde o dente nasce
    pts=[(f+s*.4,ZT-meia-.4),(f-s*prof,ZT-.15),(f-s*prof,ZT+.15),(f+s*.4,ZT+meia+.4)]
    if eixo=='x': return cq.Workplane('XZ').polyline(pts).close().extrude(larg).translate((0,c+larg/2,0))
    return cq.Workplane('YZ').polyline(pts).close().extrude(larg).translate((c-larg/2,0,0))
for e_,p,c,s in LINS: b=b.cut(cunha(e_,p,c,s,TR_L-1,PULO+.25,PULO+.25,0))   # canal na parede
b=b.cut(B(-PAR-1,y2+44-6,TOPO-1.6,PAR+.6,12,3)).cut(B(LX+PAR-1.6-.4,y2+44-6,TOPO-1.6,PAR+1,12,3))  # rasgos p/ abrir com chave
# ---------------- tampa
t=RR(-PAR,-PAR,TOPO,LX+2*PAR,LY+2*PAR,TAMPA,R_EXT).faces('>Z').edges().chamfer(.8)
f=F_ANEL
anel=RR(f,f,TOPO-2.5,LX-2*f,LY-2*f,3,R_INT-f).cut(RR(f+E_ANEL,f+E_ANEL,TOPO-4,LX-2*f-2*E_ANEL,LY-2*f-2*E_ANEL,6,R_INT-f-E_ANEL))
t=t.union(anel)
for e_,p,c,s in LINS:
    if e_=='x':
        x=f if s>0 else LX-f-E_ANEL; t=t.union(B(x,c-TR_L/2,TOPO-TR_H,E_ANEL,TR_L,TR_H+.5))
        for k in(-1,1): t=t.cut(B(x-.05,c+k*(TR_L/2+.5)-.5,TOPO-3,E_ANEL+.1,1,3))
    else:
        y=f if s>0 else LY-f-E_ANEL; t=t.union(B(c-TR_L/2,y,TOPO-TR_H,TR_L,E_ANEL,TR_H+.5))
        for k in(-1,1): t=t.cut(B(c+k*(TR_L/2+.5)-.5,y-.05,TOPO-3,1,E_ANEL+.1,3))
    t=t.union(cunha(e_,p,c,s,TR_L-2,PULO+f,PULO+f,f))
zb=Zb+.3                                     # pinos que seguram a placa
for ix in(0,1):
    for iy in(0,1):
        x=px+3+ix*(PLX-6); y=py+3+iy*(PLY-6)
        t=t.union(cq.Workplane('XY').workplane(offset=zb).circle(2).workplane(offset=TOPO+.5-zb).circle(3).loft().translate((x,y,0)))
mqx,mqy=XC,y4+Y_MQ/2                          # suporte do MQ-135 (cola quente)
t=t.cut(Cil(mqx,mqy,TOPO-1,MQ_FURO,9)).cut(cq.Workplane('XY').workplane(offset=TOPO+TAMPA-.8).circle(MQ_FURO/2).workplane(offset=.85).circle(MQ_FURO/2+.85).loft().translate((mqx,mqy,0)))
hx,hy=MQ_LX/2+MQ_FOLGA/2,MQ_LY/2+MQ_FOLGA/2; zq=TOPO-MQ_R   # zq = face de cima da plaquinha
for sx in(-1,1):
    for sy in(-1,1):
        c=(mqx+sx*hx,mqy+sy*hy); e=1.6; d=3.4; hh=MQ_R+MQ_E+2.4
        q=RR(min(c[0]+sx*e,c[0]-sx*4.4),min(c[1]+sy*e,c[1]-sy*4.4),TOPO-hh,4.4+e,4.4+e,hh+.5,1.2)
        q=q.cut(B(min(c[0],c[0]-sx*6),min(c[1],c[1]-sy*6),TOPO-hh-1,6,6,hh-MQ_R+1))      # assento da plaquinha
        t=t.union(q.cut(Cil(mqx,mqy,TOPO-hh-1,MQ_FURO+.6,hh+1)))
ledx,ledy=XC,y2+63                            # LED
t=t.union(Cil(ledx,ledy,TOPO-4,ABA_LED+3.2,4.5)).cut(Cil(ledx,ledy,TOPO-5,ABA_LED,5.6)).cut(Cil(ledx,ledy,TOPO-1,FURO_LED,9))
for i in range(9): t=t.cut(B(XC-21.25+i*5,6,TOPO-3,2.5,14,9))
for k in(-1,1):
    for i in range(2): t=t.cut(B(mqx+k*(22+i*5)-1.25,mqy-7,TOPO-3,2.5,14,9))
bx,by=XC,y2+38.5                              # grade do buzzer
for i in range(-2,3):
    for j in range(-2,3):
        if i*i+j*j<=5: t=t.cut(Cil(bx+i*3.8,by+j*3.8,TOPO-3,2.2,9))
txt=cq.Workplane('XY').workplane(offset=TOPO+TAMPA-.8).text('Aurora Sensor',8.6,2,kind='bold').translate((XC,y2+15,0)); t=t.cut(txt)
if __name__=='__main__':
    print('ext',LX+2*PAR,LY+2*PAR,'com abas',b.val().BoundingBox().ylen,'alt',TOPO+TAMPA,'texto',txt.val().BoundingBox().xlen if txt.solids().size()==1 else cq.Compound.makeCompound(txt.vals()).BoundingBox().xlen)
    V=lambda o:sum(s.Volume() for s in o.solids().vals())
    print('solidos',b.solids().size(),t.solids().size(),'interf',V(b.intersect(t)))
    t2=t.translate((0,0,4)); print('interf. ao inserir (dentes na parede), mm3',round(V(b.intersect(t2)),1))
    pl=RR(px,py,FUNDO+PE,PLX,PLY,PLE,3); pr=B(px,py,FUNDO+PE,PLX,PLY,PLE)
    print('placa redonda/reta x base,tampa',[round(V(q.intersect(o)),2) for q in(pl,pr) for o in(b,t)])
    mod=B(mqx-MQ_LX/2,mqy-MQ_LY/2,zq-MQ_E,MQ_LX,MQ_LY,MQ_E).union(Cil(mqx,mqy,zq,20,MQ_ALT)); print('MQ x base,tampa',V(mod.intersect(b)),V(mod.intersect(t)),'sai',zq+MQ_ALT-TOPO-TAMPA)
    cq.exporters.export(b,'Aurora_caixa_v3_base.stl',tolerance=.05,angularTolerance=.2)
    tp=t.rotate((0,0,0),(1,0,0),180); bb=tp.val().BoundingBox(); tp=tp.translate((0,-bb.ymin,-bb.zmin)); cq.exporters.export(tp,'Aurora_caixa_v3_tampa.stl',tolerance=.05,angularTolerance=.2)
    cq.exporters.export(cq.Workplane(cq.Compound.makeCompound([b.val(),t.val()])),'Aurora_caixa_v3.step')
    import trimesh
    for n in('base','tampa'):
        m=trimesh.load(f'Aurora_caixa_v3_{n}.stl');print(n,m.is_watertight,m.body_count,m.extents.round(1),round(m.volume/1000,1),'cm3',round(m.volume/1000*1.27),'g')
