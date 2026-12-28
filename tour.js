// The lesson runs the same scheduler in an isolated, repeatable scenario.
let lesson=null
const steps=[
['Join the line','You manage two runways and six parking gates. AI302 from Mumbai wants to land. It arrived before 6E215, so it waits at the front. The planes in this line are still in the air.','Queue','Think of a ticket counter. The first person in line is served first.','Clear AI302 to land'],
['Choose a runway','AI302 leaves the line and lands on 09L. Gate A1 is reserved. Watch its wheels touch the runway.','Circular queue','The pointer moves to the second runway. After that it wraps back to the first, skipping busy runways.','Taxi to the gate'],
['Park at A1','AI302 follows the taxiway to its parking spot. The runway is free again. Passengers can now get off.','Linked list','Each gate points to the next. Starting at A1, the simulator looks for the first free spot.','Prepare for takeoff'],
['Join the departure line','After 32 simulated seconds at the gate, AI302 is ready to leave. It joins a separate line for takeoff.','Departure queue','An emergency arrival can go ahead of regular requests. There is no emergency in this example.','Clear for takeoff'],
['Leave the airport','AI302 taxis to 27L, accelerates and climbs. After departure the simulator releases A1 and removes AI302 from the active aircraft list.','Linked list','Removing a flight connects its previous neighbor to the next one. The other flights keep their order.','Try an emergency'],
['Give a flight priority','A new flight, EM101, needs urgent help. It is selected before 6E215, even though 6E215 has waited longer.','Priority queue','Critical flights come before urgent flights. Within each priority level, the oldest request wins.','Undo emergency'],
['Go back one command','EM101 is gone and 6E215 is still waiting. You just restored the airport to the moment before the emergency.','Stack','Like a stack of plates, the last item put on top comes off first. Finish to return to your original simulation.','Finish guide']]
function startLesson(){
page(0)
let backup={trail,serial,s,historyStack,paused,speed,tab,mode,flat,yaw,tilt,zoom,focusId,night}
lesson={backup,i:0,allow:false,running:false}
reset();paused=true;s.head=null;s.events=[];s.in=[];s.out=[];s.busy=[null,null];s.turn=0;s.preferIn=true
gates().forEach(g=>g.id=null)
insert('AI302','Mumbai',0,-1,20);insert('6E215','Delhi',0,-1,10)
$('home').classList.add('learning');$('regular').hidden=true;$('lesson').hidden=false
camera(0);showLesson()
}
function endLesson(){
;({trail,serial,s,historyStack,paused,speed,tab,mode,flat,yaw,tilt,zoom,focusId,night}=lesson.backup)
lesson=null;recording=true;$('regular').hidden=false;$('lesson').hidden=true;$('home').classList.remove('learning');page(0)}
function showLesson(){
if(!view&&window.innerWidth<=900)requestAnimationFrame(()=>{if(lesson&&!view)window.scrollTo(0,$('mapcard').parentElement.offsetTop)})
let {i,running}=lesson,[title,body,concept,explain,next]=steps[i]
let nodes=[s.in,['09L · AI302','27L next'],['A1 · AI302','A2 free','A3 free'],s.out,find('AI302')?['AI302 · 27L']:['A1 free','6E215 waiting'],['EM101 · Critical','6E215 waiting'],['6E215 waiting']][i]
html('lesson',`<div class=row><b style="color:#1461ea">Flight guide · ${i+1} of 7</b><button class=end onclick="endLesson()">Exit</button></div><div class=track>${steps.map((_,j)=>'<i class="'+(j<=i?'passed':'')+'"></i>').join('')}</div><h2>${title}</h2><p>${body}</p><div class=nodes>${nodes.map(n=>'<span class=node>'+n+'</span>').join(' → ')}</div><div class=note><b>${concept}</b>${explain}</div><div class=actions><button class=primary onclick="nextLesson()">${running?'Skip animation':next}</button><button onclick="page(1)">See data structures</button></div>`)
dirty=true
}
function nextLesson(){
if(lesson.running){while(lesson.running)advanceLesson(.15);return}
let i=++lesson.i
if(i===7)return endLesson()
if(i===1||i===4)dispatch()
if(i===5){save('emergency');insert('EM101','Chennai',2);dispatch()}
if(i===6)undo()
camera([0,1,1,3,1,1,0][i],i===5?'EM101':'AI302')
lesson.running=[1,2,3,4,5].includes(i);showLesson()
}
function advanceLesson(dt){
let i=lesson.i
tick(dt*[0,2,3,10,4,2][i]);dirty=true
if(s.t>=[0,8,24.2,56.5,81,89][i]){lesson.running=false;showLesson()}
}
reset()
requestAnimationFrame(loop)
