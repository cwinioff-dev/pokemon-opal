"""Run with python test.py path/to/mgba_libretro.dll"""
from ctypes import *
from PIL import Image
import sys
lib=CDLL(sys.argv[1])
class Info(Structure):
 _fields_=[('path',c_char_p),('data',c_char_p),('size',c_size_t),('meta',c_char_p)]
rom=open('Opal.gba','rb').read()
info=Info(b'Opal.gba',rom,len(rom),None)
P=c_void_p
I=c_uint
callbacks=[]
def register(name,ret,*args):
 def wrap(fn):
  cb=CFUNCTYPE(ret,*args)(fn)
  callbacks.append(cb)
  getattr(lib,'retro_set_'+name)(cb)
 return wrap
fmt=0
@register('environment',c_bool,I,P)
def env(cmd,p):
 global fmt
 if cmd==10:
  fmt=c_int.from_address(p).value
  return True
 if cmd==17:
  c_bool.from_address(p).value=False
  return True
 return False
@register('video_refresh',None,P,I,I,c_size_t)
def video(p,w,h,stride):
 global img
 if p:
  assert (w,h)==(240,160)
  img=Image.frombytes('RGB',(w,h),string_at(p,stride*h),'raw',['BGR;15','BGRX','BGR;16'][fmt],stride)
@register('audio_sample',None,c_short,c_short)
def sample(*a):pass
@register('audio_sample_batch',c_size_t,P,c_size_t)
def batch(p,n):return n
@register('input_poll',None)
def poll():pass
button=-1
@register('input_state',c_short,I,I,I,I)
def state(port,device,index,id):return int(port==0 and id==button)
lib.retro_get_memory_data.restype=P
lib.retro_init()
def run(n=8,key=-1):
 global button
 button=key
 for _ in range(n):lib.retro_run()
def press(*keys):
 for key in keys:run(3,key);run(26)
A,B,S,T,U,D,L,R=8,0,2,3,4,5,6,7
def boot(data=None):
 assert lib.retro_load_game(byref(info))
 if data:memmove(lib.retro_get_memory_data(0),data,len(data))
 run(60)
def ram():
 return string_at(lib.retro_get_memory_data(0),32768)
def game():
 data=ram()
 return max([data[i+1:i+49] for i in (0,128) if data[i]==167],key=lambda a:int.from_bytes(a[:4],'little'))
def snap(name):
 img.resize((480,320),0).save(name+'.png')
def reboot():
 data=ram()
 lib.retro_unload_game()
 boot(data)
 press(A)
 assert ram()==data
def seek():
 for key in ([D,U] if game()[9]==5 else [U,D])*6:
  press(key)
  if game()[15]:return
 raise AssertionError('No battle')
def start(n,locked):
 boot(bytes([255])*32768)
 if locked:press(S)
 press(A,*([R]*n),A,A)
 assert lib.retro_get_memory_size(0)==32768
 assert game()[18]==n and game()[11]==locked
 press(*([R]*12),T,T,A)
 assert game()[8:11]==bytes((3,6,1)),game()
 reboot()
 seek()
 assert game()[16]==1
def catch():
 press(R,A,A,R,A)
 assert game()[13]==2 and not game()[15],game()
 press(A)
 reboot()
 press(T,D,A)
 assert game()[18]>=3
 snap('party')
 press(B)
def end():
 lib.retro_unload_game()
boot()
snap('title')
press(A);snap('pick');press(A,A);snap('port')
press(*([R]*12));snap('reef')
end()
start(0,False)
snap('battle')
press(R,A,A)
assert game()[43]==8
reboot()
assert game()[43]==8
press(R,R,A,A)
assert game()[13]==2
seek()
assert game()[16]
press(B,A,A)
press(D,*([L]*15),U,A)
assert game()[19]==20 and game()[23]==16,game()
print('Classic capture, escape, clinic, cold save and mid-battle resume OK')
end()
start(1,True)
catch()
seek()
assert game()[16]==0
before=ram()
press(R,R,A)
assert ram()==before
press(L)
for _ in range(12):
 if game()[14]:break
 if not game()[15]:
  press(A)
  seek()
  press(R)
 press(A)
assert game()[14] and not game()[19] and not game()[23],game()
reboot()
snap('ended')
print('Nuzlocke capture lock, party swap, permanent loss and wipe OK')
end()
start(2,False)
for _ in range(5):
 if not game()[15]:break
 press(A)
assert not game()[15] and game()[21]==1
print('Third starter and wild victory OK')
end()
boot(bytes([255])*32768)
press(A,R,R,A,A,*([R]*21),U,U,A)
assert game()[46]==1,game()
press(A,D,D,*([L]*20),A)
assert game()[46]==2,game()
reboot()
press(*([R]*11))
seek()
assert game()[47]==1
snap('mist')
press(R,A)
assert game()[47]==0 and 17<=game()[19]<=19
print('Bell discovery, return, restart and first Tap shield OK')
end()
lib.retro_deinit()
