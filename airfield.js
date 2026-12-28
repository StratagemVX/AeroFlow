const canvas=$('airport3'),ctx=canvas.getContext('2d'),pi=Math.PI,cos=Math.cos,sin=Math.sin,clamp=(n,a,b)=>Math.max(a,Math.min(b,n))
let flat=false,night=false,mode=0,yaw=-.24,tilt=.83,zoom=1,focusId='',target=[500,0,280],W,H,K,U,V,C,S
const surface=new Image()
surface.onload=()=>dirty=true
surface.src='data:image/svg+xml;charset=utf-8,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" width="3000" height="1680" viewBox="0 0 1000 560">'+$('land').innerHTML.replace(/<circle[^>]*><\/circle>/g,'').replaceAll('#93bb78','#84aa71').replaceAll('#414b56','#313e50')+'</svg>')
$('legend').insertAdjacentHTML('beforeend','<span class=hint>Drag to rotate · Pinch or scroll to zoom</span>')
function viewControls(){
$('legend').querySelector('.hint').textContent=flat?'Drag to pan after zooming':'Drag to rotate · Pinch or scroll to zoom'
$('scene').hidden=!flat;$('scene').style.display=flat?'block':'none';canvas.hidden=flat;$('views').hidden=flat
html('views',['Overview','Follow','Tower','Gates'].map((v,i)=>`<button class="${mode===i?'chosen':''}" onclick="camera(${i})">${v}</button>`).join(''))
}
function switchMap(){flat=!flat;dirty=true}
function lightMode(){night=!night;dirty=true}
function camera(m,id){
flat=false;mode=m;zoom=1;dirty=true
yaw=[-.24,-.6,-.68,.26][m];tilt=[.83,.48,.38,.65][m]
if(m===1){if(lesson&&!id)id=lesson.i===5?'EM101':'AI302';let ids=s.busy.filter(Boolean);focusId=id||ids[(ids.indexOf(focusId)+1)%ids.length]||all().find(f=>f.g>=0)?.id}
else focusId=''
}
function zoomBy(n){zoom=clamp(zoom*n,.52,4.5);dirty=true}
let pointers=new Map(),pinch=0
const distance=()=>Math.hypot(...[0,1].map(i=>Array.from(pointers.values())[0][i]-Array.from(pointers.values())[1][i]))
canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);pointers.set(e.pointerId,[e.clientX,e.clientY]);if(pointers.size===2)pinch=distance()}
canvas.onpointermove=e=>{let p=pointers.get(e.pointerId);if(!p)return
pointers.set(e.pointerId,[e.clientX,e.clientY])
if(pointers.size===2){let d=distance();if(pinch)zoomBy(d/pinch);pinch=d}
else{yaw+=(e.clientX-p[0])*.006;tilt=clamp(tilt+(e.clientY-p[1])*.006,.18,1.55);dirty=true}}
canvas.onlostpointercapture=canvas.onpointercancel=canvas.onpointerup=e=>pointers.delete(e.pointerId)
canvas.onwheel=e=>{e.preventDefault();zoomBy(Math.exp(-e.deltaY*.0015))}
canvas.onkeydown=e=>{let key=e.key;if(key.startsWith('Arrow')){e.preventDefault();yaw+=(key==='ArrowLeft'?-.1:key==='ArrowRight'?.1:0);tilt=clamp(tilt+(key==='ArrowUp'?.1:key==='ArrowDown'?-.1:0),.18,1.55);dirty=true}else if(['+','=','-'].includes(key))zoomBy(key==='-'?.85:1.15)}
new ResizeObserver(()=>dirty=true).observe(canvas)
// Orthographic camera. World coordinates are east, height and south.
function project(x,h,z){x-=target[0];h-=target[1];z-=target[2];let d=x*V+z*U;return [W/2+K*(x*U-z*V),H*.51+K*(d*S-h*C),d*C+h*S]}
function polygon(pts,col,stroke=false){
ctx.beginPath();for(let p of pts)ctx.lineTo(p[0],p[1]);ctx.closePath();ctx.fillStyle=col;ctx.fill()
if(stroke){ctx.lineWidth=.55;ctx.strokeStyle=col;ctx.stroke()}}
function line(a,b,col,w=1){ctx.beginPath();ctx.moveTo(...a.slice(0,2));ctx.lineTo(...b.slice(0,2));ctx.strokeStyle=col;ctx.lineWidth=w;ctx.stroke()}
function oval(p,w,h,c){ctx.beginPath();ctx.ellipse(p[0],p[1],w,h,0,0,2*pi);ctx.fillStyle=c;ctx.fill()}
function light(x,h,z,c,r=1.4){
let p=project(x,h,z),b=Math.max(.85,K*r)
if(p[0]<-10||p[0]>W+10||p[1]<-10||p[1]>H+10)return
if(night){oval(p,b*4,b*4,c+'24');oval(p,b*2,b*2,c+'66')}oval(p,b,b,c)}
const forest=[],city=[]
for(let i=0;i<1750;i++){
let x=rnd()*2300-650,z=rnd()*1600-520
if(!(z>-150&&z<-109||z>690&&z<732)&&(z<50||z>510||x<65||x>935)&&!(z>75&&z<166||z>396&&z<483))forest.push([x,z,4+rnd()*10,rnd()])}
for(let i=0;i<190;i++){let x=rnd()*2400-700,z=i%2?-225-rnd()*300:790+rnd()*300;city.push([x,z,20+rnd()*90])}
let faces=[],origin,ac,as
function model(x,h,z,a=0){origin=[x,h,z];ac=cos(a);as=sin(a);faces=[]}
function vertex([x,h,z]){return project(origin[0]+ac*x-as*z,origin[1]+h,origin[2]+as*x+ac*z)}
function face(pts,col,bias=0){let p=pts.map(vertex);faces.push([p.reduce((v,t)=>v+t[2],0)/p.length+bias,p,col])}
function flush(){faces.sort((a,b)=>a[0]-b[0]);for(let [,p,c] of faces)polygon(p,c,true)}
function block(x,h,z,w,t,d,roof,front,side){
let a=x-w/2,b=x+w/2,l=z-d/2,r=z+d/2,y=h+t
let f=U>=0?r:l,g=V>=0?b:a
face([[a,h,f],[b,h,f],[b,y,f],[a,y,f]],front)
face([[g,h,l],[g,h,r],[g,y,r],[g,y,l]],side)
face([[a,y,l],[b,y,l],[b,y,r],[a,y,r]],roof,.1)}
function drum(y,t,a,b,palette,n=12){
let ring=(h,r)=>Array.from({length:n},(_,i)=>[cos(i*2*pi/n)*r,h,sin(i*2*pi/n)*r]),low=ring(y,a),high=ring(y+t,b)
for(let i=0;i<n;i++){let j=(i+1)%n;face([low[i],low[j],high[j],high[i]],palette[1+Math.floor((1+sin(i*2*pi/n-.65))*1.49)])}face(high,palette[0],b);flush();faces=[]}
function tower(x,z,h){
model(x,0,z)
let concrete=['#edf2f6','#91a3b2','#bfcfdb','#f4f7ff'],dark=['#b3c5d0','#22334b','#344b63','#4a627c']
drum(0,9,23,20,concrete);drum(8,h-8,13,8,concrete)
drum(h-8,9,9,19,dark);drum(h,3,22,22,concrete)
drum(h+3,14,17,23,night?['#e5d08b','#ffa744','#ffd780','#fff0af']:['#96d2ef','#163859','#21638c','#4b97b9'])
drum(h+17,4,25,24,dark);drum(h+21,4,13,10,concrete)
flush()
for(let i=0;i<12;i++){let a=i*pi/6;if(cos(a)*V+sin(a)*U>0)line(project(x+17*cos(a),h+3,z+17*sin(a)),project(x+23*cos(a),h+17,z+23*sin(a)),'#192e42',K*1.4)}
line(project(x,h+25,z),project(x,h+49,z),'#405368',2*K);light(x,h+49,z,'#ff3939',2.7)
}
function terminal(){
model(500,0,280)
let glass=night?'#ffcf72':'#34668b'
block(0,0,0,438,21,46,'#e7ecf1',glass,'#314764')
block(0,21,0,445,3,50,'#e8eef6','#a0afbb','#859cb1')
flush()
for(let i=-214;i<=214;i+=12){
line(project(500+i,24,255),project(500+i,24,305),'#abbccd',1.4*K)
let z=U>0?303:257
line(project(i+500,0,z),project(i+500,21,z),'#b8cad4',2*K)}
model(500,0,280);block(0,0,0,145,36,55,'#cbdde7',glass,'#244262');block(0,36,0,153,4,60,'#eef4f7','#8998a9','#b0bfc9');flush()
for(let x=432;x<573;x+=9){let z=U>0?307.5:252.5;line(project(x,0,z),project(x,36,z),'#aac5d9',1.3*K)}
ctx.save();let p=project(500,40,280);ctx.setTransform(U*K*ratio,V*S*K*ratio,-V*K*ratio,U*S*K*ratio,p[0]*ratio,p[1]*ratio);ctx.fillStyle='#244360';ctx.textAlign='center';ctx.font='bold 20px Arial';ctx.fillText('AEROFLOW',0,7);ctx.restore()
for(let i=0;i<6;i++){let [x,z]=gate(i);model(x+14,0,i<3?244:316);block(0,5,0,10,7,28,'#f8f9fb','#8a9daa','#a4b5c2');flush()}
}
let ratio
function paint(poses){
W=canvas.clientWidth;H=canvas.clientHeight;if(!W||!H)return
ratio=Math.min(2,devicePixelRatio)
if(canvas.width!==Math.round(W*ratio)||canvas.height!==Math.round(H*ratio)){canvas.width=Math.round(W*ratio);canvas.height=Math.round(H*ratio)}
ctx.setTransform(ratio,0,0,ratio,0,0)
U=cos(yaw);V=sin(yaw);C=cos(tilt);S=sin(tilt)
for(let a of poses){
let f=a.f,landing=f.state==='landing',progress=landing?Math.max(0,1-f.p/.22):Math.max(0,(f.p-.78)/.22)
a.height=a.moving?progress*progress*51:0
}
let following=poses.find(a=>a.f.id===focusId)
if(mode===1&&!following){following=poses.find(a=>a.moving)||poses[0];focusId=following?.f.id}
target=mode===2?[178,53,280]:mode===3?[500,12,300]:mode===1&&following?[following.x,following.height||10,following.y]:[500,0,280]
K=zoom*Math.min(W/[968,238,310,550][mode],H/[540,190,240,310][mode])
ctx.fillStyle=night?'#192f45':'#83aa70';ctx.fillRect(0,0,W,H)
ctx.save();let p=project(0,0,0);ctx.transform(U*K,V*S*K,-V*K,U*S*K,p[0],p[1])
for(let i=-10;i<=10;i++){ctx.fillStyle=i%2?'#799e64':'#82a86d';ctx.fillRect(i*400,-4000,400,8000)}
for(let z of [-145,695]){ctx.fillStyle='#687281';ctx.fillRect(-4000,z,8000,32);ctx.fillStyle='#fff';for(let x=-1800;x<2600;x+=36)ctx.fillRect(x,z+15,18,1.5)}
if(surface.naturalWidth)ctx.drawImage(surface,0,0,1000,560)
ctx.fillStyle='#263b5044'
for(let [x,z,h] of [[172,280,109],[828,280,82]]){ctx.beginPath();ctx.moveTo(x-12,z);ctx.lineTo(x+h*.55-10,z+h*.38);ctx.lineTo(x+h*.55+16,z+h*.38);ctx.lineTo(x+13,z);ctx.fill()}
ctx.fillRect(292,278,440,40)
for(let a of poses){
ctx.save();ctx.translate(a.x+a.height*.52+3,a.y+a.height*.35+3);ctx.rotate(a.angle*pi/180);polygon([[-31,-2],[-5,-4],[-12,-31],[6,-5],[30,-2],[31,2],[6,5],[-12,31],[-5,4],[-31,2]],'#16293966');ctx.restore()}
ctx.restore()
if(night){ctx.fillStyle='#071947aa';ctx.fillRect(0,0,W,H)}
for(let z of [122,438]){
for(let x=93;x<914;x+=17){for(let d of [-28,28])light(x,1,z+d,'#fff6c1',1.65);if(night)light(x,1,z,'#fcfeff',.9)}
for(let x of [91,909])for(let d=-24;d<=24;d+=6)light(x,1,z+d,(x===91)===(z===122)?'#50ffae':'#ff513c',1.6)
for(let x=135;x<866;x+=26)light(x,1,z===122?166:394,'#43caff',1.2)}
let objects=[]
function object(x,z,r,fn){let [a,b,d]=project(x,0,z);if(a>-r*K&&b>-r*K&&a<W+r*K&&b<H+r*K)objects.push([d,fn])}
for(let [x,z,r,j] of forest)object(x,z,r*3,()=>{let p=project(x,0,z);oval([p[0]+r*K*.5,p[1]],r*K,r*K*S,'#30442f66');oval(project(x,r,z),r*K,r*K*1.2,j>.5?'#326945':'#477c48');oval(project(x-2,r*1.6,z),r*K*.77,r*K*.8,j>.5?'#559955':'#71a956')})
for(let [x,z,h] of city)object(x,z,160,()=>{model(x,0,z);block(0,0,0,48,h,47,'#dbe4eb','#90a6b9','#607e99');flush()})
object(500,280,260,terminal)
object(172,280,165,()=>tower(172,280,109));object(828,280,140,()=>tower(828,280,82))
for(let a of poses)if(!night&&a!==following)object(a.x,a.y,110,()=>jet(a))
objects.sort((a,b)=>a[0]-b[0]);for(let [,fn] of objects)fn()
if(night){
ctx.fillStyle='#06154a55';ctx.fillRect(0,0,W,H)
for(let x of [172,828])light(x,x===172?158:131,280,'#ff4238',3)
for(let a of poses)if(a!==following)jet(a)
}
if(following)jet(following)
if(s.weather===2){ctx.fillStyle='#e0ecfa77';ctx.fillRect(0,0,W,H)}
if(s.weather===1){ctx.fillStyle='#173c6244';ctx.fillRect(0,0,W,H);for(let i=0;i<150;i++){let x=i*167%W,y=(i*97+s.t*320)%H;line([x,y],[x-5,y+11],'#ffffff99')}}
for(let a of poses)if((a.moving||focusId===a.f.id)&&(mode!==1||a===following)){
let [x,y]=project(a.x,a.height+16,a.y);y-=Math.min(80,28*K)
if(x<0||x>W||y>H)continue
let str=a.f.id+(mode===1?' · '+names[a.k]:'')
ctx.font='bold 12px Arial';let w=ctx.measureText(str).width+20;x=clamp(x,w/2,W-w/2);y=Math.max(y,62)
ctx.fillStyle=a.c;ctx.beginPath();ctx.roundRect(x-w/2,y-12,w,24,6);ctx.fill();ctx.textAlign='center';ctx.fillStyle='white';ctx.fillText(str,x,y+4)}
}
function jet(a){
let {x,y,height,angle,c}=a
model(x,7+height,y,angle*pi/180)
let pitch=height>0?(a.f.state==='landing'?.035:.14):0
let base=vertex
function local(p){return [p[0]*cos(pitch)-p[1]*sin(pitch),p[1]*cos(pitch)+p[0]*sin(pitch),p[2]]}
function panel(pts,col,bias=0){face(pts.map(local),col,bias)}
function tube(profile,z,h,col){
let n=14,ring=(x,r,t)=>Array.from({length:n},(_,i)=>[x,h+t+r*cos(i*2*pi/n),z+r*sin(i*2*pi/n)])
let prev
for(let [x,r,t] of profile){let next=ring(x,r,t)
if(prev)for(let i=0;i<n;i++){let j=(i+1)%n;panel([prev[i],prev[j],next[j],next[i]],col||['#ffffff','#f9fcff','#eaf1fa','#d3dfeb','#a2b3c8','#899bae','#788b9f','#8495aa','#94a9c0','#acc1d4','#ccdfec','#e5edf7','#fafcff','#fff'][i])}
prev=next}
}
for(let d of [-1,1]){
panel([[9,0,d*2],[-11,2,d*31],[-15,2,d*31],[-8,0,d*3]],'#d9e4f1')
panel([[-11,2,d*31],[-15,2,d*31],[-16,6,d*32],[-14,6,d*32]],c)
panel([[-21,1,0],[-31,3,d*12],[-34,3,d*12],[-29,2,0]],'#ebf1f7')
tube([[-3,1.5,0],[0,2.6,0],[7,2.7,0],[8,2.5,0]],d*12,-2,c)
panel(Array.from({length:12},(_,i)=>[8.1,-2+2.3*cos(i*pi/6),d*12+2.3*sin(i*pi/6)]),'#233342')
}
tube([[-32,.4,2],[-24,2.7,1],[-17,3.7,0],[19,3.7,0],[24,3.4,0],[29,2,-.7],[31,.4,-1],[31.1,0,-1]],0,0)
panel([[-17,2,0],[-28,14,0],[-33,14,0],[-30,1,0]],c,2)
panel([[-25,8,0],[-32,11,0],[-32,9,0],[-24,6,0]],'#f4f8ff',2.2)
for(let d of [-1,1]){
panel([[24,2.8,0],[28,1.6,0],[26,1,d*2.7],[22,1.3,d*3.1]],'#20354c',2)
for(let i=-16;i<21;i+=2.25)panel([[i,.25,d*3.65],[i+.85,.25,d*3.65],[i+.85,1.35,d*3.52],[i,1.35,d*3.52]],'#28415d',.2)
panel([[-19,-1,d*3.41],[22,-1,d*3.42],[21,-1.7,d*3.18],[-18,-1.7,d*3.18]],c,.2)
}
if(height<18)for(let [u,v] of [[20,0],[-5,4],[-5,-4]]){line(base([u,-2,v]),base([u,-6,v]),'#445366',1.3*K);oval(base([u,-6,v]),1.45*K,1.2*K,'#192735')}
flush()
for(let d of [-1,1])oval(base(local([-14,6,d*32])),Math.max(.9,K*.7),Math.max(.9,K*.7),d>0?'#3effb0':'#ff3636')
}
