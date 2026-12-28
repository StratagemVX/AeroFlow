const {createCanvas}=require('@napi-rs/canvas'),fs=require('fs')
const ch=+process.argv[2],order=fs.readFileSync('order','utf8').trim().split(' ').map(Number),n=order.indexOf(ch),D=fs.readFileSync('lessons','utf8').trim().split('\n').map(l=>l.split('|')),idx=3*(ch-14)
const a=createCanvas(720,1280),b=createCanvas(720,1280),{sin,cos,PI}=Math,ice='#70f9e5',blue='#7eceff',gold='#ffcf77',red='#ff839f',white='#f6fbff',gray='#adc9dd',ac=[22,23,27,28].includes(ch)?gold:ch===26?red:ice
let c=b.getContext('2d')
const E=t=>(t=Math.max(0,Math.min(t,1)),t*t*(3-2*t))
function txt(s,x,y,size=26,col=white,max=650,mono=false,align='center'){c.fillStyle=col;c.textAlign=align;c.textBaseline='middle';c.font='bold '+size+'px '+(mono?'"DejaVu Sans Mono"':'Inter');c.fillText(''+s,x,y,max)}
function box(x,y,w,h,r,k,s,width=1){c.beginPath();c.roundRect(x,y,w,h,r);c.fillStyle=k;c.fill();if(s){c.lineWidth=width;c.strokeStyle=s;c.stroke()}}
function line(x,y,X,Y,k,w=2){c.beginPath();c.moveTo(x,y);c.lineTo(X,Y);c.strokeStyle=k;c.lineWidth=w;c.stroke()}
function dot(x,y,r,k){c.fillStyle=k;c.beginPath();c.arc(x,y,r,0,2*PI);c.fill()}
function gradient(x,y,X,Y,...cols){let g=c.createLinearGradient(x,y,X,Y);cols.forEach((k,i)=>g.addColorStop(i/(cols.length-1),k));return g}
function light(x,y,r,h,col){c.save();c.translate(x,y);c.scale(1,h/r);let g=c.createRadialGradient(0,0,0,0,0,r);g.addColorStop(0,col);g.addColorStop(1,col.slice(0,7)+'00');c.fillStyle=g;c.fillRect(-r,-r,2*r,2*r);c.restore()}
box(0,0,720,1280,0,gradient(0,0,0,1280,'#040d19','#0d2034','#071629','#040e1c'))
light(340,477,544,320,'#21719c8f');light(612,511,340,230,ac+'32')
for(let k=-26;k<=26;k++)line(360+k*21,305,360+k*122,752,'#7bb4da21',1)
for(let k=0;k<20;k++)line(0,305+k*k*1.28,720,305+k*k*1.28,'#a0c9ef1b',1)
for(let i=0;i<10;i++){let y=340+22*i;for(let d of [-1,1]){let x=d===1?0:720;line(x,y,x+45*d,y,ac+'39');line(x+45*d,y,x+127*d,y+57,ac+'39');dot(x+127*d,y+57,2,ac+'a8')}}
for(let i=0;i<128;i++)dot(i*183.91%718,260+i*231.72%485,.55+i%3*.28,'#8de3ff87')
c=a.getContext('2d')
function header(f){
 txt(('0'+(n+1)).slice(-2)+'   /   '+D[idx][0].toUpperCase(),34,60,22,white,455,true,'left')
 box(34,103,652,4,2,'#ffffff4d');box(34,103,652*(n+f/540)/30,4,2,ac)
 box(516,30,176,58,20,'#071327eb');txt('Paaru',582,59,31)
 c.save();c.translate(656,60);c.beginPath();c.moveTo(0,15);c.bezierCurveTo(-36,-9,-12,-26,0,-11);c.bezierCurveTo(12,-26,36,-9,0,15);c.fillStyle='#ff80b4';c.fill();c.restore()
}
function circuit(x,y,X,Y,t,col=ac){
 line(x,y,X,Y,'#03111f',11);line(x,y,X,Y,col+'65',6);line(x,y,X,Y,col,1.5)
 let ang=Math.atan2(Y-y,X-x)
 for(let d of [-1,1])line(X,Y,X-13*cos(ang+d*.54),Y-13*sin(ang+d*.54),col,3)
 for(let i=0;i<5;i++){let z=(2+t*.65-i*.03)%1;dot(x+z*(X-x),y+z*(Y-y),4.6-.78*i,col)}
}
function token(x,y,w,h,label,sub,k,on,t,lean){
 c.save();c.translate(x,y);c.transform(1,lean,.025,1,0,0)
 let r=w/2,u=h/2,dep=19+4*cos(t),dx=11*sin(t*.58),col=on?k:'#7095b8'
 light(0,33,w*.94,h*.91,on?k+'66':'#00091085')
 let rim=gradient(-r,0,r,0,'#6987ad','#152a43','#2b506c','#192c42','#7ba2b7')
 for(let l of [dep+11,dep+5,dep,dep-4,dep-10,3])box(-r+l*dx/dep,-u+l,w,h,16,l===dep?col:rim,'#031628',1.4)
 box(-r,-u,w,h,16,gradient(-r,-u,r,u,on?'#427484':'#314666','#122b46','#041329'),col,2)
 box(-r+6,-u+6,w-12,h-12,11,'#07172588','#c8ffff4f')
 for(let d of [-1,1]){
 for(let i=-2;i<=2;i++)box(d*(r+3)-3,i*11,6,5,1,'#f0bd7a')
 for(let i of [-1,1]){dot(d*(r-13),i*(u-13),3,'#061323');dot(d*(r-13),i*(u-13)-1,1.45,'#d6e5ef')}}
 txt(label,0,-11,h<90?25:31,on?k:white,w-24,true);txt(sub,0,h*.23,h<90?14:17,on?white:gray,w-29,true)
 line(-r+19,-u+1,r-19,-u+1,col,2);c.restore()
}
function frame(f){
 let t=f/30,j=Math.floor(t/6),v=t%6,id=idx+j,[,heading,code,old,now,why,s]=D[id],items=s.split(' ').map(k=>k.replaceAll('_',' ').split('/')),m=items.length,p=E((v-1.5)/1.34),h=465+6*sin(t*.83),tilt=.056*sin(.7*t)
 c.drawImage(b,0,0);header(f);txt('CODE WALKTHROUGH    /    '+(j+1)+' OF 3',360,156,18,ac,660,true)
 txt(heading,360,218+12*(1-E(v*2)),46)
 for(let k=0;k<16;k++)dot((k*97+26*t)%720,310+k*53%340,1.5,ac+'94')
 c.save();c.translate(360,h);let zoom=.921+.036*sin(t*.48)+.071*E(v*.75);c.scale(zoom,zoom);c.translate(-360,-h)
 function chip(i,x,y,on=true,k=ac,w=174,H=106){token(x,y+tilt*(x-360),w,H,...items[i],k,on,t,tilt)}
 function pointer(x,y,s){txt(s,x,y-29,20,gold,200,true);line(x,y-8,x,y+14,gold,3);for(let d of [-1,1])line(x,y+15,x+8*d,y+6,gold,3)}
 if(ch===28){
 let pop=E((v-.85)*1.13),pop2=E((v-3.15)*1.33)
 for(let k=0;k<m;k++){let x=j===2?k?pop:pop2:0,rise=j!==2&&k===m-1?1-p:0;c.save();c.globalAlpha=1-x;chip(k,360+428*x,556-146*k-112*(rise+x),k===m-1||pop>.52,gold,349,91);c.restore()}
 txt(j===2?pop2>.58?'EMPTY  /  DEPTH 0':pop>.5?'RESTORED RAIN':'TOP  /  RAIN':p>.5?'TOP  /  '+items.at(-1)[0]:'PUSH  ↓',360,294,22,ac,540,true)
 if(j===2&&pop2>.67)txt('Clear skies restored',360,476,33,ice)
 }else if(ch===22||ch===23||id===47){
 let a=id===24?0:id===25||id===27?p:id===28?1:1+p
 c.beginPath();c.ellipse(360,470,248,158,0,0,2*PI);c.strokeStyle='#0c1a29';c.lineWidth=27;c.stroke();c.strokeStyle='#467493';c.lineWidth=12;c.stroke();c.strokeStyle=ac;c.lineWidth=2;c.stroke()
 for(let k=0;k<84;k++){let b=PI*k/42;dot(360-248*cos(b),470-158*sin(b),k%4?1.3:3,ac)}
 if(id===29&&p>.52)items[1][1]='6E215'
 chip(0,139,463,Math.round(a)%2===0,ice,162);chip(1,581,463,Math.round(a)%2===1,gold,162)
 let x=360-122*cos(PI*a),y=470-148*sin(PI*a)
 line(360,470,x,y,ac,5);dot(x,y,11,ac);light(x,y,30,30,ac+'99')
 dot(360,470,58,'#5389a8');dot(360,470,54,'#091727');txt(id===27||id===28?'r':'turn',360,450,20,gray);txt(Math.round(a)%2,360,489,37,ac)
 }else if(ch===24){
 let g=j===0?0:(j-1+p)*.25
 line(83,487,637,487,'#486583',15);line(83,487,83+554*g,487,ice,12)
 for(let i=0;i<5;i++){dot(83+138.5*i,487,11,g>=i*.25?ice:gray);txt(25*i+'%',83+i*138.5,543,22,white,104,true)}
 pointer(83+554*g,452,'p = '+g.toFixed(2));txt('Clear skies   /   24 seconds',360,332,26)
 }else if(m===6){
 for(let i=0;i<6;i++){let x=128+232*(i%3),y=374+Math.floor(i/3)*180
 if(i%3<2)circuit(x+76,y,x+148,y,t)
 if(i===3){line(592,434,592,470,ac);circuit(592,470,128,470,t);line(128,470,128,503,ac)}
 if(id===23&&i===1&&p>.5)items[i][1]='6E215'
 chip(i,x,y,id===21?i===Math.floor(v):i===1,id===21?red:ice,150,87)}
 }else if(id===39||id===40){
 chip(0,190,355,true,ice,207,87);chip(1,530,355,true,blue,207,87)
 circuit(190,425,311,512,t);circuit(530,425,409,512,t,blue)
 token(360,567,220,90,id===40&&p>.5?'RAIN':'CLEAR','ONE OBJECT',gold,true,t,0)
 }else if(ch===26){
 if(j===0){chip(0,205,h,true,gold);chip(1,515+449*(1-p),h)}
 if(j===1){chip(0,205+310*p,h+90*sin(p*PI),true,gold);chip(1,515-310*p,h-90*sin(p*PI))}
 if(j===2){chip(0,130,h);chip(1,360+230*p,h+83*sin(p*PI),true,gold);chip(2,590-230*p,h-83*sin(p*PI))}
 txt('FRONT',j===2?130:205,330,20,gray,145,true)
 }else if(id===34||id===46){
 chip(0,130,h);chip(2,590,h)
 c.save();c.globalAlpha=1-p;chip(1,360,h-151*p,true,red);c.restore()
 if(p<.5){circuit(222,h,267,h,t);circuit(453,h,498,h,t)}
 else{circuit(222,h,498,h,t);txt('prev.next',360,h-34,21,ac,170,true)}
 }else{
 let dx=m===2?286:224
 for(let i=0;i<m;i++){
 let x=360+dx*(i-(m-1)/2),y=h,alpha=1,on=i===Math.floor(m*v/6)
 if([6,7,8,9,45].includes(id)){on=i===(id<8?2:0);txt('['+i+']',x,607,20,gray,120,true)}
 if(id===7&&i===2){y-=112*(1-p);alpha=p}
 if(id===9||id===45){if(!i){y-=129*p;alpha=1-p}else x-=224*p}
 if(id===10){x=360+224*i-224*E((v-.44)*.79);items[i][1]='INDEX '+(i+(v<1.09?1:0))}
 if(id===15&&!i){alpha=p;y-=117*(1-p)}
 if(id===16)on=i===(p>.5?0:1)
 if(ch===20)on=i===(j===0?0:j===1?Math.round(p):1)
 if(id===35&&i===0){alpha=1-p;y-=135*p}
 if(id===35&&i===1&&p>.53)items[1][1]='HEAD'
 if(id===1&&i===1)x+=456*(1-p)
 if(id===41&&!i&&p>.55)items[i][1]='FOG'
 if(id===33)on=i===1
 if([1,12,13,14,15,16,18,19,20,33,35].includes(id)&&i<m-1&&!(id===35&&!i&&p>.5))circuit(x+92,h,x+dx-92,h,t)
 c.save();c.globalAlpha=alpha;chip(i,x,y,on,i===1?gold:ac,m===1?278:174);c.restore()
 }
 if(ch===20)pointer(136+224*(j===0?0:j===1?p:1),349,'node')
 if(id===7&&p>.6)pointer(584,346,'push')
 if(id===8)pointer(136,349,'peek')
 if(id===16)pointer(360-224*p,349,'head')
 if(id===17)txt('ACTIVE LIST                 LANDING QUEUE',360,340,20,gray,624,true)
 if(id===41)txt('TWO INDEPENDENT OBJECTS',360,609,20,gray,610,true)
 }
 c.restore()
 box(27,715,666,365,24,'#06121ff5','#355773')
 txt('JAVASCRIPT',52,755,18,blue,286,true,'left');txt('STEP 0'+(j+1),667,755,18,gray,235,true,'right')
 box(41,783,638,67,11,'#132c42');box(41,783,5,67,2,ac);txt(j+1,60,817,17,gray,26,true)
 let x=81,size=Math.min(28,568/(.61*code.length))
 for(let part of code.split(/("[^"]*"|\b(?:let|if|return|typeof|null)\b|\d+|===|=>|\.\w+)/g)){
 if(!part)continue
 let color=part[0]==='"'?gold:part[0]==='.'?blue:/^\d/.test(part)?ice:/^(let|if|return|typeof|null|===|=>)$/.test(part)?red:white
 txt(part,x,817,size,color,600,true,'left');x+=c.measureText(part).width}
 for(let k=0;k<2;k++){let y=907+k*98
 if(k)line(51,952,668,952,'#213953')
 txt(k?'AFTER':'BEFORE',54,y,18,k===(p>.5?1:0)?ac:gray,110,true,'left')
 txt(k?p<.5?'…':now:old,657,y,25,k?ac:white,490,true,'right')}
 let rows=[''];for(let word of why.split(' ')){if(rows.at(-1).length+word.length>34)rows.push('');rows[rows.length-1]+=(rows.at(-1)?' ':'')+word}
 rows.forEach((s,i)=>txt(s,360,1160+(i-(rows.length-1)/2)*44,31,i?gold:white,654))
}
;(async()=>{for(let f=0;f<540;f++){
 if(process.argv[3]&&f%180!==129)continue;frame(f)
 if(process.argv[3])fs.writeFileSync('d'+(idx+Math.floor(f/180))+'.png',a.toBuffer('image/png'))
 else if(!process.stdout.write(Buffer.from(a.data())))await new Promise(r=>process.stdout.once('drain',r))
}})()
