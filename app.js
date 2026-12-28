const $=id=>document.getElementById(id), html=(id,v)=>{let el=$(id);if(el.lastHTML!==v){el.innerHTML=v;el.lastHTML=v}}
const icons={plane:'M21 3Q19 1 16 4L12 8 3 6 1 8 9 12 5 17 2 17 1 18 6 20 8 23 9 22 9 19 14 15 18 23 20 21 18 12 21 8Q24 5 21 3Z',land:'M2 21h20M3 5l2 1 2 5 5 1-2-9 3 1 5 10 3 1q3 3-1 3L3 13Z',up:'M2 21h20M2 10l3 1 3 2 4-2-6-7 3-1 9 6 3-1q4 0 1 3L5 17Z',time:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M12 6v6l4 2',grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',layers:'M2 7l10-5 10 5-10 5zM2 12l10 5 10-5M2 17l10 5 10-5',log:'M3 12h4l3-9 4 18 3-9h4',pin:'M12 22Q-2 10 7 4Q12 0 17 4Q26 10 12 22M15 10a3 3 0 1 1-6 0 3 3 0 1 1 6 0',undo:'M3 10h12a6 6 0 0 1 0 12M9 4l-6 6 6 6',reset:'M3 10a9 9 0 1 1 2 8M3 4v6h6',pause:'M6 4h3v16H6zM15 4h3v16h-3z',play:'M6 3l15 9-15 9z',next:'M4 4l12 8-12 8zM20 4v16',plus:'M4 12h16M12 4v16',minus:'M4 12h16',alert:'M2 19L11 3q1-2 2 0l9 16q1 2-1 2H3q-2 0-1-2M12 9v5M12 17v.2',expand:'M3 9V3h6M15 3h6v6M3 15v6h6M15 21h6v-6',sun:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 1v2M12 21v2M1 12h2M21 12h2M4 4l2 2M18 18l2 2M4 20l2-2M18 6l2-2',down:'M6 9l6 6 6-6',list:'M3 6h1M8 6h13M3 12h1M8 12h13M3 18h1M8 18h13'}
const ic=(n,w=18,c='currentColor')=>`<svg width="${w}" height="${w}" viewBox="0 0 24 24" fill="${['pause','play','plane'].includes(n)?c:'none'}" stroke="${c}" stroke-width="1.8" stroke-linejoin="round" stroke-linecap="round"><path d="${icons[n]}"/></svg>`
const blue='#1866ec',orange='#df7712',green='#079370',red='#dc3545',colors=[blue,orange,green,red],names=['Arriving','Departing','Parked','Emergency'],rw=['09L / 27R','09R / 27L']
html('legend',names.map((n,i)=>`<span class=dot style="--c:${colors[i]}"><span>${n}</span></span>`).join(''))
html('panel',ic('list',21,blue)+'<h2>Flight queues</h2>')
html('actions',`<button class=primary onclick="formFlight()">${ic('plus')}Add aircraft</button><button class=danger onclick="formFlight(true)">${ic('alert')}Emergency landing</button>`)
html('zoom',['plus','minus','expand'].map((k,i)=>`<button class=icon title="${['Zoom in','Zoom out','Toggle full map'][i]}" onclick="magnify(${i})">${ic(k)}</button>`).join(''))
let scale=1,dx=0,dy=0,drag
function magnify(i){if(!flat&&i!==2){zoomBy(i?0.8:1.25);return}dirty=true;if(i===2){$('mapcard').classList.toggle('wide');scale=1}else scale=Math.min(3,Math.max(1,scale+(i?-.4:.4)));translate()}
function translate(){dx=Math.max(500*(1-scale),Math.min(500*(scale-1),dx));dy=Math.max(280*(1-scale),Math.min(280*(scale-1),dy));$('world').setAttribute('transform',`translate(${500+dx} ${280+dy}) scale(${scale}) translate(-500 -280)`)}
$('scene').onpointerdown=e=>{drag=[e.clientX,e.clientY,dx,dy];e.target.setPointerCapture(e.pointerId)}
$('scene').onpointermove=e=>{if(!drag)return;dx=drag[2]+(e.clientX-drag[0])*1000/$('scene').clientWidth;dy=drag[3]+(e.clientY-drag[1])*560/$('scene').clientHeight;translate()}
window.onpointerup=()=>drag=null
window.onkeydown=e=>{if(e.key==='Escape'&&$('mapcard').classList.contains('wide'))magnify(2)}
const rect=(x,y,w,h,c,r=0)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}" rx="${r}"/>`,path=(d,c,w,dash='')=>`<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-dasharray="${dash||'none'}"/>`,txt=(x,y,v,c='#fff',n=15)=>`<text x="${x}" y="${y}" fill="${c}" text-anchor="middle" font-family="Arial" font-weight="bold" font-size="${n}">${v}</text>`
let seed=34;function rnd(){seed=seed*16807%2147483647;return seed/2147483647}
const gate=i=>[368+i%3*132,i<3?216:344]
function airport(){
let a='<defs><pattern id="grass" width="46" height="46" patternUnits="userSpaceOnUse"><rect width="23" height="46" fill="#fff" opacity=".045"/></pattern><linearGradient id="roof" x2="0" y2="1"><stop stop-color="#fff"/><stop offset="1" stop-color="#acbbcc"/></linearGradient></defs>'+rect(0,0,1000,560,'#93bb78')+rect(0,0,1000,560,'url(#grass)')
for(let i=0;i<460;i++){let x=rnd()*1000,y=rnd()*560;if(y>68&&y<492&&(x>64&&x<936||y<175||y>385))continue;let r=3+rnd()*10;a+=`<circle cx="${x+3}" cy="${y+4}" r="${r}" fill="#48673266"/><circle cx="${x}" cy="${y}" r="${r}" fill="${['#568f54','#6fa458','#4b894e'][i%3]}"/><circle cx="${x-2}" cy="${y-3}" r="${r*.63}" fill="#bbdf7844"/>`}
for(let side=0;side<2;side++){
a+=`<g transform="${side?'translate(1000 560) rotate(180)':''}">`
let d='M133 122V151Q133 176 158 176H842Q867 176 867 151V122M228 122L276 176M772 122L724 176M228 176V280M772 176V280'
a+=path(d,'#808e88',25)+path(d,'#b5bcb9',22)+path(d,'#ffe288',2)+rect(85,91,830,62,'#bcc6b5',6)+rect(89,95,822,54,'#414b56',3)+rect(90,100,820,44,'#343e49')+path('M94 98H906M94 146H906','#fff',1.6)+path('M175 122H825','white',2.6,'20 17')
for(let i=0;i<8;i++)a+=rect(102,102+i*5.2,23,3.4,'white')+rect(875,102+i*5.2,23,3.4,'white')
for(let x of [192,240,746,794])a+=rect(x,104,15,5,'white')+rect(x,135,15,5,'white')
a+=txt(151,128,side?'27L':'09L','#fff',18)+`<g transform="rotate(180 849 122)">${txt(849,128,side?'09R':'27R','#fff',18)}</g>`
for(let x=95;x<910;x+=18)a+=rect(x,92,4,3,'#fffcd0')+rect(x,149,4,3,'#fffcd0')
for(let x of [128,790]){a+=rect(x,224,85,112,'#a2aaa8',8)+rect(x+6,230,73,100,'#65717d',4);for(let i=0;i<9;i++){a+=path(`M${x+7} ${235+i*11}h24m23 0h24`,'white',1)+rect(x+9,236+i*11,15,7,['#eee','#abc','#435','#dadada'][i%4],2)}}
a+='</g>'}
a+=rect(254,172,492,216,'#c6ccc8',22)+rect(210,253,580,54,'#a7b0af',7)
for(let x=270;x<745;x+=27)a+=path('M'+x+' 186v190','#b8bfbb',1)
for(let y=186;y<386;y+=26)a+=path('M262 '+y+'h476','#b8bfbb',1)
for(let i=0;i<6;i++){let [x,y]=gate(i);a+=rect(x-39,y-30,78,60,'#f4f4df',6)+rect(x-37,y-28,74,56,'#b9c2c1',5)+path('M'+x+' '+(i<3?176:384)+'V'+y,'#ffe063',3)+rect(x+10,i<3?228:299,13,34,'#82919d')+rect(x+10,i<3?228:299,10,30,'white')+rect(x-71,y-12,29,23,'#475663',4)+txt(x-56,y+4,'A'+(i+1),'white',13)}
a+=rect(285,260,440,54,'#64728088',9)+rect(280,251,440,54,'#476880',8)+rect(280,249,440,50,'url(#roof)',6)
for(let x=287;x<718;x+=13)a+=rect(x,252,2,44,'#a6b6c6')
a+=rect(417,240,166,78,'#576c81',9)+rect(417,236,166,74,'url(#roof)',8)+rect(427,245,146,55,'#455d73',6)+txt(500,279,'TERMINAL 1','#fff',18)
html('land',a)}
airport()
let s,historyStack=[],paused=false,speed=1,view=0,tab=0,dirty=true,timer
const cities=['Mumbai','Delhi','Hyderabad','Chennai','Kolkata','Dubai','Kochi','Pune'],codes=['AI','6E','UK','SG','QP','EK']
function list(head){let a=[];while(head){a.push(head);head=head.next}return a}
const all=()=>list(s.head),gates=()=>list(s.gates),find=id=>all().find(f=>f.id===id),fmt=t=>[Math.floor(t/60),Math.floor(t%60)].map(v=>String(v).padStart(2,'0')).join(':'),time=t=>String((10+Math.floor(t/3600))%24).padStart(2,'0')+':'+fmt(t%3600)
function log(msg){s.events.unshift([time(s.t),msg]);s.events.length=Math.min(100,s.events.length);dirty=true}
function insert(id,city,priority=0,g=-1,age=0){return captureAdd(id,city,priority,g,age)}
function dispatch(){schedule()}
function reset(){
beginTrace()
historyStack=[];s={head:null,gates:null,in:[],out:[],urgent:[],busy:[null,null],preferIn:true,turn:0,t:0,weather:0,events:[],arrival:14,count:0}
for(let i=5;i>=0;i--)s.gates={i,id:null,next:s.gates}
insert('AI202','Delhi');insert('6E531','Mumbai',0,4);dispatch();dispatch()
s.head.p=.58;s.head.next.p=.31
;['AI302','6E215','UK842','SG109'].forEach((id,i)=>insert(id,cities[i],0,-1,[162,119,84,36][i]))
insert('EK569','Dubai',0,1,110);insert('QP142','Kochi',0,5,63)
let f=insert('AI618','Pune',0,3);s.out.pop();f.state='parked';f.ready=22
paused=false;tab=0;speed=1;dirty=true;seedTrace()}
function nextId(){let n=0,id;do{id=codes[(s.count+n)%6]+(110+(s.count+n)*37%880);n++}while(find(id));return id}
function tick(dt){
s.t=Math.round((s.t+dt)*1e6)/1e6
for(let f of all()){
if(f.state==='parked'&&s.t>=f.ready){let before=order(s.out);f.state='out';f.since=s.t;s.out.push(f.id);trace('Departure queue',f.id,before,order(s.out),'s.out.push(f.id)','Queue '+f.id+' for takeoff','Turnaround is complete. Add the plane at the rear of the departure queue. It stays at its gate until cleared.','f.id = '+f.id);log(f.id+' is ready for departure.');continue}
if(!['landing','takeoff'].includes(f.state))continue
let prior=f.p;f.frameStart=prior
f.p+=dt/[24,34,44][s.weather]
if(f.p<1){
let cuts=f.state==='landing'?[.22,(f.g>=3)!==Boolean(f.r)?.46:.59,.85]:[(f.g>=3)!==Boolean(f.r)?.54:.41,.78,.9]
if(cuts.some(v=>prior<v&&f.p>=v))movement(f,prior)
continue}
finishRoute(f)
}
if(!lesson&&s.t>=s.arrival){if(s.in.length<5){insert(nextId(),cities[s.count%8]);s.count++}s.arrival=s.t+23}
if(!lesson||lesson.allow)dispatch()
}
function toast(str){$('notice').hidden=false;$('notice').textContent=str;clearTimeout(timer);timer=setTimeout(()=>$('notice').hidden=true,2600)}
function save(label){let before=stackValues();historyStack.push({label,data:structuredClone(s)});if(historyStack.length>30)historyStack.shift();trace('Undo stack','',before,stackValues(),'historyStack.push({label, data: structuredClone(s)})','Save a checkpoint','The stack holds copies of the airport before each command. Undo restores the newest one first. Up to 30 copies are kept.',label);dirty=true}
function undo(){if(!lesson&&!commandReady())return;let before=stackValues(),h=historyStack.pop();if(h){s=h.data;paused=true;trace('Undo stack','',before,stackValues(),'let h = historyStack.pop(); s = h.data','Restore the previous state','Pop removes the newest snapshot. The whole airport returns to the saved values, even its clock.','restored before '+h.label);log('Undid '+h.label+'.');toast('Undone · '+h.label)}}
function step(){if(!lesson&&!commandReady())return;if(lesson){page(0);showLesson();return}paused=true;save('5 second step');for(let i=0;i<50;i++)tick(.1);log('Advanced 5 simulation seconds.')}
function page(i){hold=0;cursor=-1;stopPlay();if(i===1&&lesson)liveMode=true;view=i;dirty=true;window.scrollTo(0,0)}
function popup(title,body,label,fn){
html('modal',`<form><h2>${title}</h2>${body}<div class=row><button type=button onclick="$('modal').close()">Cancel</button><button class="primary end">${label}</button></div></form>`)
$('modal').querySelector('form').onsubmit=e=>{e.preventDefault();if(fn()!==false)$('modal').close()};$('modal').showModal()}
function formFlight(em=false){if(!commandReady())return;
popup(em?'Emergency landing':'Add arriving aircraft',`<label>Flight number<input id=number maxlength=8 required pattern="[a-zA-Z0-9]{2,8}" value="${nextId()}"></label><label>Origin<input id=city required maxlength=22 pattern="[A-Za-z ]+" value="${cities[s.count%8]}"></label>${em?'<label>Priority<select id=priority><option value=2>Critical</option><option value=1>Urgent</option></select></label><p>Priority flights use the next available runway and gate.</p><br>':''}`,em?'Request landing':'Add aircraft',()=>{
let id=$('number').value.toUpperCase(),city=$('city').value.trim()
if(find(id)||!city){let el=find(id)?$('number'):$('city');el.setCustomValidity(find(id)?'Flight already active':'Enter a city');el.oninput=()=>el.setCustomValidity('');el.reportValidity();return false}
save('add '+id);insert(id,city,em?+$('priority').value:0);s.count++;tab=0;requestAnimationFrame(()=>{if(!view)$('mapcard').parentElement.scrollIntoView({block:'start'})});toast(id+' added to '+(em?'priority':'arrival')+' queue')})}
const weather=['Clear','Rain','Fog']
function forecast(){if(!commandReady())return;popup('Weather simulation','<label>Conditions<select id=conditions>'+weather.map((w,i)=>`<option ${i===s.weather?'selected':''} value="${i}">${w} · ${[24,34,44][i]}s per operation</option>`).join('')+'</select></label>','Apply',()=>{save('weather change');let prior=s.weather;s.weather=+$('conditions').value;trace('Weather setting','',[weather[prior]],[weather[s.weather]],"s.weather = +$('conditions').value",'Update weather','The weather index selects how long a flight takes. The saved command is on the undo stack.', 'duration = '+[24,34,44][s.weather]+' s');log('Conditions changed to '+weather[s.weather]+'.')})}
function draw(){
const poses=[]
let a=''
for(let f of all()){
if(f.state==='in')continue
let [x,y]=gate(f.g),angle=f.g<3?90:-90,k=f.priority?3:f.state==='landing'?0:f.state==='parked'?2:1,moving=f.state==='landing'||f.state==='takeoff',c=colors[k]
if(moving){
let r=f.r,u=r?438:122,v=r?384:176,dir=r?-1:1,landing=k!==1
let pts=landing?[[-40,u],[660,u],[724,v],[x,v],[x,y]]:[[x,y],[x,v],[276,v],[340,u],[1050,u]]
if(r)pts.forEach((p,i)=>{if(landing?i<3:i>1)p[0]=1000-p[0]})
let stops=landing?[0,.59,.69,.87,1]:[0,.13,.31,.41,1]
if((f.g>=3)!==Boolean(r)){
let side=landing?(r?228:772):(r?772:228),other=560-v
if(landing){pts.splice(3,1,[side,v],[side,other],[x,other]);stops=[0,.46,.53,.58,.75,.93,1]}
else{pts.splice(1,1,[x,other],[side,other],[side,v]);stops=[0,.07,.25,.42,.47,.54,1]}
}
let i=f.p>=1?stops.length-1:stops.findIndex(t=>t>f.p),b=pts[i],z=pts[i-1],t=(Math.min(1,f.p)-stops[i-1])/(stops[i]-stops[i-1])
x=z[0]+(b[0]-z[0])*t;y=z[1]+(b[1]-z[1])*t;angle=Math.atan2(b[1]-z[1],b[0]-z[0])*180/Math.PI
// Shortest-angle interpolation across taxiway bends. Reverse away from the stand first.
const heading=j=>Math.atan2(pts[j][1]-pts[j-1][1],pts[j][0]-pts[j-1][0])*180/Math.PI
const blend=(a,b,t)=>a+((b-a+540)%360-180)*t*t*(3-2*t)
if(!landing&&i===1)angle+=180
if(i>1&&t<.2)angle=blend(heading(i-1)+(!landing&&i===2?180:0),angle,.5+t*2.5)
if(i<pts.length-1&&t>.8)angle=blend(angle,heading(i+1),(t-.8)*2.5)
a+=path('M'+pts.slice(0,i).join(' L')+' L'+x+','+y,c,4,'10 7')
let lx=Math.max(50,Math.min(950,x)),ly=r?494:66
a+=path('M'+lx+' '+ly+'L'+x+' '+y,c,2)+rect(lx-43,ly-15,86,30,c,7)+txt(lx,ly+6,f.id,'white',17)
}
poses.push({f,x,y,angle,k,c,moving});if(!flat)continue
let shape='M40 0 Q37 -6 25 -6L9 -6 -10 -35 -17 -35 -9 -6 -26 -4 -34 -14 -39 -14 -36 0 -39 14 -34 14 -26 4 -9 6 -17 35 -10 35 9 6 25 6Q37 6 40 0Z'
a+=`<g transform="translate(${x} ${y}) rotate(${angle}) scale(${moving?1:.76})"><title>${f.id} · ${names[k]}</title><path d="${shape}" transform="translate(3 4)" fill="#15253b55"/>${rect(-3,-22,13,7,c,3)+rect(-3,15,13,7,c,3)}<path d="${shape}" fill="white" stroke="${c}" stroke-width="1.7"/><path d="M-20 -5L-26 -4 -34 -14 -39 -14 -36 0 -39 14 -34 14 -26 4 -20 5ZM-16 -34h6l4 6h-8ZM-16 34h6l4-6h-8Z" fill="${c}"/>${rect(-18,-2,42,4,c,2)+path('M29 -3Q35 0 29 3','#193756',3)}</g>`
}
if(!flat){paint(poses);return}
html('planes',a)
if(s.weather===1)html('sky',rect(0,0,1000,560,'#22436844')+Array.from({length:125},(_,i)=>path('M'+(i*157%1000)+' '+((i*79+s.t*300)%570)+'l-6 13','#ffffff99',1.7)).join(''))
else html('sky',s.weather?rect(0,0,1000,560,'#eff4f89a'):'')
}
function render(){
dirty=false
let arr=s.urgent.concat(s.in),q=tab?s.out:arr,avg=q=>q.reduce((a,id)=>a+s.t-find(id).since,0)/(q.length||1)
let titles=['Live simulator','DSA Visualizer','Activity log']
html('nav',titles.map((t,i)=>`<button class="${i===view?'on':''}" onclick="page(${i})">${ic(['grid','layers','log'][i])}${t}</button>`).join(''))
html('heading',view?titles[view]:lesson?'Flight AI302':'Airport & DSA')
$('home').classList.toggle('hidden',!!view)
html('status',lesson?'Guide':paused?'Paused':'Running');$('status').style.filter=paused?'grayscale(1)':''
html('clock',time(s.t)+' <span class=utc>IST</span>')
html('controls',lesson?'<button onclick="step()">Flight guide</button><button onclick="endLesson()">Exit guide</button>':`<button id=guide onclick="startLesson()">${ic('plane',16)}Flight guide</button><button class=primary onclick="goLive(paused)">${ic(paused?'play':'pause',16)}${paused?(cursor>=0&&cursor<trail.length-1?'Go live':'Resume'):'Pause'}</button><div class=group>${[1,2,4].map(v=>`<button class="${speed===v?'on':''}" onclick="speed=${v};dirty=true">${v}×</button>`).join('')}</div><button class=icon title="Step 5 seconds" onclick="step()">${ic('next')}</button><button class=icon title="Undo command" ${historyStack.length?'':'disabled'} onclick="undo()">${ic('undo')}</button><button class=icon title="Reset simulation" onclick="popup('Reset simulation?','<p>This clears the queues and command history and restarts the demo.</p><br>','Reset',reset)">${ic('reset')}</button>`)
let studying=view===1&&!liveMode
document.body.classList.toggle('study',studying)
html('locationText',studying?'Data structures and algorithms · Practice examples':!view&&!lesson?'Watch a flight, then step through the code that moves it.':ic('pin',16)+' Kempegowda International Airport · BLR')
if(studying){
html('clock','');html('status','Practice')
html('controls',lesson?'<button onclick="step()">Back to guide</button>':'<button onclick="page(0)">'+ic('plane',16)+' Open simulator</button>')
drawLearn();return}
if(view){
let before=historyStack.at(-1),prior=before?.label==='5 second step'?before.data:null
let block=(title,text,nodes,sep='→',old=[])=>`<div class="card pad"><h2>${title}</h2><p>${text}</p><div class=nodes>${prior&&old.length?'<small>Before · '+old.join(' → ')+'</small><br>':''}${nodes.length?nodes.map((v,i)=>'<span class="node '+(prior&&old[i]!==v?'changed':'')+'">'+v+'</span>').join(' '+sep+' '):'Empty'}</div></div>`
html('detail',view===2?'<div class="card pad">'+s.events.map(([t,m])=>`<div class=flight><time>${t}</time>${m}</div>`).join('')+'</div>':
learnBar()+`<div class="card pad"><div class="row toolbar"><h2>Simulation steps</h2><button class="primary end" onclick="step()">${lesson?"Back to guide":ic("next")+" Step 5s"}</button></div><p>${lesson?'These are the actual lists and queues for this guide step. Return to the guide to continue.':'DSA means data structures and algorithms. Each step advances five seconds and pauses. Green marks positions that changed since the saved step. Undo restores the previous state.'}</p><p class=mono>${s.events.slice(0,3).map(e=>e.join(' · ')).join('<br>')}</p></div>`+
block('Priority queue','Critical flights go first. Equal priorities keep their arrival order.',s.urgent.map(id=>id+(find(id).priority===2?' · Critical':' · Urgent')),'→',prior?.urgent.map(id=>id+(list(prior.head).find(f=>f.id===id).priority===2?' · Critical':' · Urgent')))+
block('Arrival queue','Read from left to right. The first flight leaves the queue when a landing slot and a gate are free.',s.in,'→',prior?.in)+block('Departure queue','After turnaround, flights join the back of the takeoff line.',s.out,'→',prior?.out)+
block('Circular queue','The runway pointer wraps around after each assignment. Busy runways are skipped.',[s.turn,1-s.turn].map(r=>rw[r]+' · '+(s.busy[r]||'Free')).concat('↻'),'→',prior?[prior.turn,1-prior.turn].map(r=>rw[r]+' · '+(prior.busy[r]||'Free')).concat('↻'):[])+
block('Linked list · Aircraft','Each arrow links one flight to the next. New aircraft go at the front. Departed aircraft are removed.',all().map(f=>f.id+' · '+f.state),'→',prior?list(prior.head).map(f=>f.id+' · '+f.state):[])+
block('Linked list · Gates','The first free gate is reserved before landing.',gates().map(g=>'A'+(g.i+1)+' · '+(g.id||'Free')),'→',prior?list(prior.gates).map(g=>'A'+(g.i+1)+' · '+(g.id||'Free')):[])+
block('Undo stack','Undo pops the most recent command and restores its saved state. The top is shown first.',historyStack.map(h=>h.label).reverse(),'→',prior?historyStack.slice(0,-1).map(h=>h.label).reverse():[]))
return}
html('detail','');$('inspector').hidden=!!lesson
html('stats',['Active aircraft','Arrival queue','Departure queue','Avg. wait time'].map((n,i)=>`<div class=metric><div class=sq style="color:${[blue,green,orange,'#8756dd'][i]};background:${['#eaf2ff','#dff8f0','#fff1df','#f1ebff'][i]}">${ic(['plane','land','up','time'][i],23)}</div><div><small>${n}</small><b>${[all().length,arr.length,s.out.length,fmt(avg(arr.concat(s.out)))][i]}</b></div></div>`).join(''))
viewControls()
html('floats',`<button onclick="switchMap()">${ic('layers',17,blue)}${flat?'Show 3D':'2D map'}</button><div class=row>${flat?'':'<button onclick="lightMode()">'+(night?'Day':'Night')+'</button>'}<button ${lesson?'disabled':''} onclick="forecast()">${s.weather?'':ic('sun',19,orange)}${weather[s.weather]} · ${[26,21,18][s.weather]}°C ${ic('down',15)}</button></div>`)
html('tabs',['Arrivals','Departures'].map((v,i)=>`<button class="${tab===i?'on':''}" onclick="tab=${i};dirty=true">${v}<em>${i?s.out.length:arr.length}</em></button>`).join(''))
html('queue',q.map(id=>{let f=find(id),c=f.priority?red:tab?orange:blue;return `<div class=flight><div class=sq style="color:${c};background:${c}13">${ic(f.priority?'alert':tab?'up':'land',20)}</div><div><b>${id}</b><small>${f.city}</small></div><div class=end style="text-align:right"><span class=mono>${fmt(s.t-f.since)}</span><small style="color:${f.priority?red:''}">${f.priority===2?'Critical':f.priority?'Urgent':'Waiting'}</small></div></div>`}).join('')||'<p>No flights waiting</p>')
renderTrace()
html('runways',rw.map((n,i)=>{let f=find(s.busy[i]);return `<div class=flight><b>${n}</b><span class=end>${f?f.id+' · '+(f.state==='landing'?'Landing':'Takeoff')+' · A'+(f.g+1):'Available'}</span></div>`}).join(''))
}
let last=performance.now(),lastDraw=0
function loop(now){let dt=Math.min(.2,(now-last)/1000)*speed;last=now
if(view===1&&!liveMode){if(dirty)render();requestAnimationFrame(loop);return}
if(lesson&&lesson.running&&!view)advanceLesson(dt);else if(!paused&&!$('modal').open){let t=Math.floor(s.t);liveTick(dt);if(t!==Math.floor(s.t))dirty=true}
updateScreen(now)
requestAnimationFrame(loop)}
