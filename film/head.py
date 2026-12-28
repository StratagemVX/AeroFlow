import os
from PIL import Image,ImageDraw,ImageFont
order=list(map(int,open('order').read().split()))
for i,title in enumerate(['AEROFLOW','ARRIVAL QUEUE','FIFO QUEUE','LINKED LIST','GATE LIST','CIRCULAR QUEUE','LANDING','DEPARTURE','PRIORITY QUEUE','UNDO STACK','WEATHER','QUICK QUIZ','WAITING TIME','PRACTICE']):
 n=order.index(i)
 a=Image.new('RGBA',(720,1280));d=ImageDraw.Draw(a)
 d.rectangle((0,0,719,115),fill='#071425')
 d.text((34,59),str(n+1).zfill(2)+'   /   '+title,font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',22),fill='white',anchor='lm')
 d.rounded_rectangle((516,30,692,88),20,'#04101e')
 d.text((582,59),'Paaru',font=ImageFont.truetype(os.getenv('INTER_BOLD','/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'),31),fill='white',anchor='mm')
 from math import sin,cos
 d.polygon([(656+16*sin(j/40)**3,60-(13*cos(j/40)-5*cos(j/20)-2*cos(3*j/40)-cos(j/10))) for j in range(252)],fill='#ff80b4')
 d.rectangle((34,103,686,106),'#3c5160')
 d.rectangle((34,103,34+652*(n+1)/30,106),'#68ebd5')
 if i in (0,13):
  for y in range(116,682):
   d.line((0,y,719,y),fill=(5,17,32,int(255*max(0,(y-533)/148)**1.22)))
  if not i:
   d.text((360,605),'AeroFlow',font=ImageFont.truetype(os.getenv('INTER_BOLD','/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'),54),fill='white',anchor='mm',stroke_width=2,stroke_fill='#061c37')
   d.text((360,654),'DATA STRUCTURES AND ALGORITHMS',font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',20),fill='#9dfbe9',anchor='mm')
 a.save('h%d.png'%i)
