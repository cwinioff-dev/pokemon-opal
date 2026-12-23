"""Build original RGB555 graphics for Opal."""
from PIL import Image, ImageDraw
import random
rng=random.Random(71)
R=rng.randrange
ink='#192742'
snow='#fff4d0'
def start(w=240,h=160):
 global im,d
 im=Image.new('RGB',(w,h),'black')
 d=ImageDraw.Draw(im)
def box(x,y,w,h,c):d.rectangle((x,y,x+w-1,y+h-1),c)
def dot(x,y,w,h,c,line=None):d.ellipse((x-w,y-h,x+w,y+h),c,line)
def poly(pts,c,line=None):d.polygon(pts,c,line)
def export(name):
 with open('art.h','a') as out:
  out.write('static const unsigned short '+name+'[] __attribute__((aligned(4)))={\n')
  for y in range(im.height):
   for x in range(im.width):
    r,g,b=im.getpixel((x,y))
    out.write(str((r>>3)+((g>>3)<<5)+((b>>3)<<10))+',')
   out.write('\n')
  out.write('};\n')
open('art.h','w').close()
def sea(y):
 box(0,y,240,160,'#2193ad')
 for n in range(320):
  box(R(240),R(y,160),R(2,13),R(1,3),rng.choice(['#226f99','#62d1c9','#36b4bc']))
def sky():
 start()
 for y,c in enumerate(['#465693','#7769a0','#d17e99','#ffa486','#ffd28c']):box(0,y*12,240,13,c)
 dot(175,37,19,19,snow)
 for i in range(24):dot(R(240),R(8,44),R(6,32),R(1,3),'#ffe0ab')
 for x in [0,120,238]:poly([(x-53,66),(x,40),(x+49,65)],'#77628b')
 poly([(0,65),(41,38),(58,17),(79,17),(98,40),(148,65)],'#423d68')
 poly([(73,18),(79,17),(98,40),(148,65),(97,54)],'#975571')
 poly([(42,40),(58,17),(79,17),(92,33),(77,23),(76,34),(68,21),(56,30),(59,21)],'#ff7155')
 for i in range(7):dot(68+i*4,15-i*3,5+i,3+i,'#675584')
 sea(60)
 for i in range(45):box(R(155,188),R(60,130),R(2,19),1,'#ffcc94')
 for i in range(3):
  x=125+i*12;y=26-abs(i-1)*5
  d.line([(x,y),(x+3,y+2),(x+6,y)],ink)
def isle(x,y,w):
 dot(x,y+5,w,8,'#204565');dot(x,y+2,w,8,'#bb755c');dot(x,y,w,8,'#ffdb92');dot(x,y-2,w-4,6,'#8ec95e')
 for i in range(25):box(R(x-w+6,x+w-5),R(y-5,y+2),3,1,'#c1e581')
sky()
for x in [42,120,198]:isle(x,94,34)
export('coast')
sky();isle(178,62,51);isle(59,104,55);export('arena')
def tree(x,y):
 dot(x,y+6,9,4,'#43795a');box(x-3,y-3,7,11,ink);box(x-2,y-3,4,10,'#a86844')
 for u,v in [(0,-1),(-5,-4),(5,-4),(0,-10)]:
  dot(x+u,y+v,6,6,'#175056',ink);dot(x+u,y+v-2,5,4,'#258562');dot(x+u-1,y+v-4,4,2,'#75bc52');box(x+u-3,y+v-5,3,1,'#c2dc6f')
def house(x,y,red):
 box(x+3,y+15,44,32,ink);box(x+5,y+16,40,29,'#ffde9e')
 box(x+5,y+24,40,4,'#ca875e')
 for a in [8,32]:
  box(x+a,y+30,9,10,ink);box(x+a+1,y+31,7,6,'#6bd7dd');box(x+a+4,y+31,1,7,snow)
 box(x+18,y+30,13,17,ink);box(x+20,y+32,9,15,'#754556');box(x+26,y+39,2,2,snow)
 for j in range(5):
  a=x+8-j*2;b=y+j*5
  box(a,b,34+j*4,7,ink);box(a+1,b+1,32+j*4,4,'#df5350' if red else '#3467a1')
  for i in range(a+2,a+31+j*4,6):box(i,b+1,4,2,'#ff9870' if red else '#68bdce')
 if red:
  box(x+18,y+9,13,13,snow);box(x+23,y+10,3,11,'#da3948');box(x+19,y+14,11,3,'#da3948')
maps=[
['~~~~~~~~~~~~~~~','~ttttttttttttt~','~.hhh....hhh.t~','~.hhh..f.hhh..~','~.hhh....hhh...','~..:...n..:....','~::::::::::::::','~.f...:...ff..~','~ttt..:....ttt~','~~~~~~=~~~~~~~~'],
['~~~~~~~~~~~~~~~','~ttttttttttttt~','~..ggg..ggg..t~','~.gggg..ggg.s.~','..gggg::ggg.:.~','..ggg.::ggg.:.~',':::::::..::::.~','~.ggg..ggggg.t~','~tttt..gggg.tt~','~~~~~~~~~~~~~~~']]
for k,rows in enumerate(maps):
 start();sea(0)
 for y,row in enumerate(rows):
  for x,t in enumerate(row):
   if t=='~':continue
   a=x*16;b=y*16
   box(a-3,b-3,22,24,'#a5edcf');box(a-2,b-2,20,22,'#ffd58a')
 for y,row in enumerate(rows):
  for x,t in enumerate(row):
   a=x*16;b=y*16
   if t=='~':continue
   path=t in ':='
   box(a,b,16,16,'#f7cc86' if path else '#92d568')
   for j in range(9):box(a+R(15),b+R(15),2,1,rng.choice(['#da9d68','#ffe8a5'] if path else ['#6db65d','#bfe879']))
   if t=='=':
    for i in range(4):box(a,b+4*i,16,3,'#aa6853')
   if t=='g':
    for j in range(3):
     for i in range(3):
      u=a+2+i*5;v=b+5+j*5
      poly([(u-3,v-5),(u,v-2),(u+2,v-6),(u+2,v),(u-2,v)],'#23775a');box(u,v-3,1,3,'#62ba4b')
   if t=='f':
    for j in range(5):
     u=a+R(14);v=b+R(14);dot(u,v,2,2,rng.choice([snow,'#ff7070']));box(u,v,1,1,'#ffa430')
   if t=='s':
    box(a+2,b-6,12,21,ink);box(a+3,b-5,10,18,'#627494');poly([(a+8,b-4),(a+11,b+2),(a+8,b+8),(a+4,b+2)],'#97ffdb')
 for y,row in enumerate(rows):
  for x,t in enumerate(row):
   if t=='t':tree(x*16+8,y*16+7)
 if k==0:house(32,32,True);house(144,32,False)
 export(['town','route'][k])
with open('art.h','a') as out:
 out.write('static const char terrain[2][10][16]='+str(maps).replace('[','{').replace(']','}').replace("'",'"')+';\n')
start(16,20)
for i,row in enumerate(['     ######','   ##rrrrrr##','  #rrrwwrrrrr#','  #rrwwwwrrrr#','  #rrrrrrrrrr#',' ##bbbbbbbbbbb#',' #kkssssssssk#',' #kskksssskks#',' #kskksssskks#','  #ssssssssss#','   ##ssssss##','  #yrwwwwwwry#','  #yrbbbbbbry#','  #ssbbbbbbss#','  #ssbbbbbbss#','   ##kkkkkk##','    #bb##bb#','   #rrr##rrr#','   ####  ####']):
 for x,ch in enumerate(row):
  if ch!=' ':box(x,i,1,1,dict(k=ink,r='#ef5541',w=snow,s='#ffbc85',b='#35567f',y='#ffbb33',**{'#':ink})[ch])
export('hero')
for y in range(20):
 for x in range(16):
  color=im.getpixel((x,y))
  if color==(239,85,65):box(x,y,1,1,'#fff6d4')
  if color==(53,86,127):box(x,y,1,1,'#326456')
box(5,9,6,2,snow)
export('elder')

for i,(main,shade,accent) in enumerate([
 ('#92db54','#318967','#ffe778'),('#ff8048','#bd3943','#ffdf66'),('#59dbdf','#3466ac','#fda4af'),
 ('#fdad49','#b44544','#fff6c3'),('#9675ba','#483a72','#54edcc'),('#a3d765','#368368','#f78671')]):
 start(48,48)
 def ball(x,y,w,h,col=main):
  dot(x,y,w,h,shade,ink);dot(x,y-2,w-1,h-2,col);box(x-3,y-h+2,4,1,snow)
 for m in (-1,1):
  def P(points,col):poly([(24+m*x,y) for x,y in points],col,ink)
  if i==0:
   P([(4,18),(4,9),(17,3),(14,13)],main);d.line((24+6*m,14,24+13*m,8),shade)
   ball(24+13*m,30,5,7)
  if i==1:
   P([(4,18),(13,3),(14,21)],shade);P([(6,17),(12,9),(11,19)],accent)
   P([(7,36),(18,23),(18,17),(23,25),(21,35),(12,39)],main)
  if i in (2,5):
   P([(7,19),(22,13),(19,25),(22,30),(11,34)],main)
   P([(11,23),(19,18),(15,25)],accent)
  if i==3:
   ball(24+15*m,20,7,7);P([(16,19),(12,9),(16,13),(21,9),(20,18)],main)
  if i==4:
   P([(6,25),(15,13),(22,11),(19,20),(22,27),(12,32)],shade)
  ball(24+7*m,39,6,4)
 ball(24,32,11,9);dot(24,34,6,5,snow)
 ball(24,22,14 if i!=4 else 11,11)
 if i==2:poly([(19,13),(20,7),(29,2),(27,9),(31,13)],accent,ink)
 if i==0:dot(24,12,4,4,accent,ink)
 if i==5 or i==4:
  for m in [-1,1]:
   d.line((24+4*m,13,24+8*m,5),ink,2);dot(24+8*m,5,3,3,accent,ink)
 for m in [-1,1]:
  x=24+m*7
  dot(x,22,2,4,ink);box(x-1,19,2,2,'white');box(x-1,24,2,1,'#799fb0')
  box(x-2,27,4,1,accent)
 d.line([(22,25),(24,26),(26,25)],ink)
 export('mon'+str(i))
from PIL import ImageFont
font=ImageFont.load_default_imagefont()
start(6,11*96)
for i in range(96):d.text((0,i*11),chr(32+i),font=font,fill='white')
export('letters')

