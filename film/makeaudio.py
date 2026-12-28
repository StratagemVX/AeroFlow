import numpy as np,wave,json,subprocess as sp
from pathlib import Path
N=48000
files=[Path('audio') / f'{i:02d}.wav' for i in range(30)]
assert all(f.exists() for f in files), 'Missing narration in audio/'
def read(f):
 with wave.open(str(f)) as a:
  assert a.getframerate()==N
  return np.frombuffer(a.readframes(a.getnframes()),'<i2').reshape(-1,a.getnchannels()).astype('f4')
order=list(map(int,Path('order').read_text().split()))
titles=['AeroFlow • Who lands first?','Arrival queue','First in, first out','Active aircraft','Find a free gate','Runway rotation','Touchdown and parking','Takeoff and departure','Emergency landings','Undo history','Weather and rollback','Predict the next flight','Waiting times','Try it in AeroFlow']+[l.split('|')[0] for l in Path('lessons').read_text().splitlines()[::3]]
def ts(t):return '00:%02d:%02d,%03d'%(int(t//60),int(t%60),round(t%1*1000))
m=read(Path('audio/score.wav'))
m*=445/np.mean(m**2)**.5
m[:6*N]*=np.linspace(0,1,6*N)[:,None];m[-6*N:]*=np.linspace(1,0,6*N)[:,None]
w=wave.open('master.wav','wb');w.setparams((2,2,N,0,'NONE',''))
meta=open('metadata','w');print(';FFMETADATA1\ntitle=AeroFlow | From aircraft to algorithms',file=meta)
ls=open('reels','w')
for n,i in enumerate(order):
 print('file v%d.mp4'%i,file=ls)
 print(f'[CHAPTER]\nTIMEBASE=1/1000\nSTART={n*18000}\nEND={(n+1)*18000}\ntitle={n+1:02d}   {titles[i]}',file=meta)
 print(ts(n*18),titles[i])
 x=read(files[i]).mean(axis=1)
 if i in [0,2]:
  x[:int(N*(1.62 if i==0 else 1.3))]=0
  x[:6*N]=np.roll(x[:6*N],-N)
 if i==3:x[10*N:570000]=0
 if i==7:x[int(11.95*N):int(13.17*N)]=0
 if i==24:x[:int(.94*N)]=0
 x*=min(28500/np.max(abs(x)),3650/np.mean(x*x)**.5)
 x[:2400]*=np.linspace(0,1,2400);x[-2400:]*=np.linspace(1,0,2400)
 at=(18*n%90)*N
 bed=m[at:at+18*N].copy()
 if at==0 and n:bed[:6*N]+=m[90*N:]
 if n==29:bed[-4*N:]*=np.linspace(1,0,4*N)[:,None]
 mix=bed+x[:,None]
 w.writeframes(np.clip(mix,-32100,32100).astype('<i2').tobytes())
w.close()
