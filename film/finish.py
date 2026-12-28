from pathlib import Path
import subprocess as sp,json
import numpy as np
dst='AeroFlow-Paaru-Cinema.mp4'
order=list(map(int,Path('order').read_text().split()))
files=[('v' if i>=14 else 'c')+str(i)+'.mp4' for i in order]
for p in files:
 n=sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=nb_frames','-of','csv=p=0',p]).strip()
 assert int(n)==540,(p,n)
Path('finalreels').write_text(''.join('file '+p+'\nduration 18\n' for p in files))
sp.run(['ffmpeg','-v','error','-y','-f','concat','-safe','0','-i','finalreels','-i','master.m4a','-i','metadata','-map','0:v','-map','1:a','-map_metadata','2','-map_chapters','2','-c:v','copy','-c:a','copy','-movflags','+faststart',dst],check=True)
print(sp.check_output(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height,duration,nb_frames,avg_frame_rate','-of','compact',dst]).decode(),flush=True)
p=sp.Popen(['ffmpeg','-v','error','-xerror','-threads','4','-i',dst,'-an','-vf','crop=168:46:520:36,format=gray','-f','rawvideo','-'],stdout=sp.PIPE)
x=np.frombuffer(p.stdout.read(),np.uint8).reshape((-1,46,168));assert not p.wait()
print(x.shape,'minimum name pixels',((x[:,:,:106]>180).sum((1,2))).min(),'minimum heart pixels',((x[:,:,114:]>115).sum((1,2))).min(),flush=True)
assert len(x)==16200
