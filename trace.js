// A trace frame preserves the state at one instruction. Browsing a frame never
// rewinds the scheduler or changes its undo stack.
let hold=0,trail=[],cursor=-1,recording=false,serial=0
const current=()=>trail[cursor<0?trail.length-1:cursor]
const linked=()=>all().map(f=>f.id),slots=()=>gates().map(g=>'A'+(g.i+1)+' · '+(g.id||'free')),strips=()=>s.busy.map((v,i)=>(i?'27L':'09L')+' · '+(v||'free')),stackValues=()=>historyStack.map(h=>h.label).reverse()
const queueName=q=>q===s.urgent?'Priority queue':q===s.out?'Departure queue':'Arrival queue'
const keyName=q=>q===s.urgent?'s.urgent':q===s.out?'s.out':'s.in'
const order=q=>q.map(id=>q===s.urgent?id+(find(id).priority===2?' · critical':' · urgent'):id)
function trace(kind,id,old,now,code,title,why,value=''){
 if(!recording||lesson)return
 let snapshot=structuredClone({...s,events:s.events.slice(0,6)})
 trail.push({n:++serial,kind,id,old:[...old],now:[...now],code,title,why,value,snapshot})
 if(trail.length>100)trail.shift()
 dirty=true
}
function beginTrace(){hold=0;recording=false;trail=[];serial=0;cursor=-1}
function seedTrace(){
 if(lesson)return
 recording=true
 let f=find(s.busy[0])
trace('Linked list',f.id,linked(),linked(),'const f = find(id)','Meet '+f.id,'Each plane has a record in the active list. We look up AI202 by its flight number. Watch p below the airport. It tracks the route from 0 (start) to 1 (finish).','id = "'+f.id+'"  ·  f.state = "'+f.state+'"')
}
function movement(f,prior){
 let land=f.state==='landing',side=(f.g>=3)!==Boolean(f.r)
 let label=land?(f.p<.22?'Approaching':f.p<(side?.46:.59)?'Landing':'Taxiing to A'+(f.g+1)):(f.p< (side?.54:.41)?'Taxiing to runway':f.p<.78?'Taking off':'Climbing')
 let duration=[24,34,44][s.weather]
 trace('Aircraft record',f.id,['p = '+prior.toFixed(4)],['p = '+f.p.toFixed(4)],'f.p += dt / [24,34,44][s.weather]',label+' · '+f.id,'The plane’s record stores route progress as p, from 0 to 1. Add the elapsed seconds (dt) divided by the route duration. The queue stays unchanged.', 'dt = '+(duration*(f.p-prior)).toFixed(4)+' s  ·  duration = '+duration+' s')
}
function alignStep(){
 if(!view&&window.innerWidth<=900&&!lesson)requestAnimationFrame(()=>{if(!view&&!lesson)window.scrollTo(0,$('mapcard').parentElement.getBoundingClientRect().top+window.scrollY-3)})
}
function inspect(n){
 alignStep()
 hold=0;
 if(lesson)return
 paused=true;cursor=Math.max(0,Math.min(trail.length-1,n));dirty=true
}
function backLine(){inspect((cursor<0?trail.length-1:cursor)-1)}
function nextLine(){
 alignStep()
 hold=0;
 if(lesson)return
 paused=true
 if(cursor>=0&&cursor<trail.length-1){inspect(cursor+1);return}
 let n=serial
 // Stop on the first recorded instruction, even if a tick produced several.
 for(let i=0;i<1000&&serial===n;i++)tick(.05)
 let pos=trail.findIndex(f=>f.n>n)
 cursor=pos<0||pos===trail.length-1?-1:pos;dirty=true
}
function goLive(run=true){hold=0;if(!run&&cursor>=0){paused=true;dirty=true;return}cursor=-1;paused=!run;dirty=true}
function commandReady(){if(cursor>=0&&cursor<trail.length-1){toast('Return to the latest step before changing traffic.');return false}hold=0;cursor=-1;return true}
function captureAdd(id,city,priority,g,age){
 let prior=linked()
 let f={id,city,priority,g,since:s.t-age,state:g<0?'in':'out',next:s.head};s.head=f
 trace('Linked list',id,prior,linked(),'f.next = s.head; s.head = f','Add '+id+' at the head','The head is the first aircraft record. The new record points to the previous head so every older record is still reachable.','f.next = '+(f.next?.id||'null'))
 if(g>=0){gates()[g].id=id;s.out.push(id)}
 else{
 let q=priority?s.urgent:s.in,before=order(q)
 q.push(id)
 trace(queueName(q),id,before,order(q),'q.push(id)','Enqueue '+id,'A queue is a waiting line. Push adds a request at the rear. '+(priority?'The next instruction ranks the emergency requests.':'Earlier arrivals keep their place.'),'q = '+keyName(q)+'  ·  id = "'+id+'"')
 if(priority){
 before=order(q);q.sort((a,b)=>find(b).priority-find(a).priority)
 trace('Priority queue',id,before,order(q),'q.sort((a,b) => find(b).priority - find(a).priority)','Rank emergency requests','Critical (2) comes before urgent (1). Equal priorities keep their arrival order. Routine arrivals wait in a separate line.','priority = '+priority+'  ·  first = '+q[0])
 }}
 log(id+' joined the '+(priority?'priority':g<0?'arrival':'departure')+' queue.');return f
}
function schedule(){
 let r=s.turn;if(s.busy[r])r=1-r;if(s.busy[r])return
 let free=gates().find(g=>!g.id),incoming=free&&(s.in.length||s.urgent.length)
 let land=incoming&&(s.urgent.length||!s.out.length||s.preferIn)
 let q=land?(s.urgent.length?s.urgent:s.in):s.out
 if(!q.length)return
 let id=q[0],pre=order(q),v='q = '+keyName(q)+'  ·  q[0] = "'+id+'"'
 trace(queueName(q),id,pre,pre,'let id = q[0]','Peek at '+id,'Index 0 means the first position. Reading it leaves the line unchanged. '+(q===s.urgent?'Emergency requests take priority.':land?'A runway and a gate are free.':'This aircraft is ready to leave.'),v)
 let f=find(q.shift())
 trace(queueName(q),id,pre,order(q),'let f = find(q.shift())','Dequeue '+id,'Shift removes the first request. Find uses that flight number to locate the aircraft in the active list. The plane is still active.', 'removed = '+id+'  ·  new front = '+(q[0]||'empty'))
 if(land){
 let before=slots()
 free.id=f.id;f.g=free.i
 trace('Gate list',id,before,slots(),'free.id = f.id; f.g = free.i','Reserve gate A'+(free.i+1),'Each gate links to the next. Starting at A1, skip occupied gates and reserve the first free one. The plane will park there after landing.','free.i = '+free.i+'  ·  free.id = '+id)
 }
 let before=strips()
 f.state=land?'landing':'takeoff';s.busy[r]=f.id;f.r=r;f.p=0
 trace('Runway slots',id,before,strips(),'s.busy[r] = f.id; f.r = r; f.p = 0','Clear '+id+' for '+(land?'landing':'takeoff'),'The selected runway is now busy. This flight starts its route at progress 0. Other flights must use a different runway or wait.','r = '+r+'  ·  f.id = "'+id+'"')
 let last=s.turn;s.turn=(r+1)%2;s.preferIn=!land
 trace('Circular queue',id,['Next check · '+(last?'27L':'09L')],['Next check · '+(s.turn?'27L':'09L')],'s.turn = (r + 1) % 2','Rotate the runway pointer','The pointer tells us where to start the next search. % gives the remainder after division. After slot 1 we return to slot 0. A busy slot is skipped.','('+r+' + 1) % 2 = '+s.turn)
 log(f.id+' left the queue for '+(land?'landing':'takeoff')+' on '+rw[r]+' · Gate A'+(f.g+1))
}
function finishRoute(f){
 let before=strips();s.busy[f.r]=null
 trace('Runway slots',f.id,before,strips(),'s.busy[f.r] = null','Release '+(f.r?'27L':'09L'),'Null means empty. This operation frees the runway for another flight. It does not delete the aircraft record.','f.r = '+f.r+'  ·  f.id = '+f.id)
 if(f.state==='landing'){
 f.state='parked';f.ready=s.t+32;f.priority=0
 trace('Aircraft record',f.id,['landing'],['parked'],'f.state = "parked"; f.ready = s.t + 32','Park '+f.id+' at A'+(f.g+1),'The plane stays in the active list. After 32 simulated seconds it can join the departure queue.','ready at '+time(f.ready))
 log(f.id+' parked at A'+(f.g+1)+'.')
 }else{
 before=slots();gates()[f.g].id=null
 trace('Gate list',f.id,before,slots(),'gates()[f.g].id = null','Free gate A'+(f.g+1),'The aircraft has left. Clear the stored flight number so another flight can reserve this gate.','f.g = '+f.g)
 before=linked();let prev=all().find(x=>x.next===f)
 if(prev)prev.next=f.next;else s.head=f.next
 trace('Linked list',f.id,before,linked(),prev?'prev.next = f.next':'s.head = f.next','Unlink '+f.id,prev?'Connect the previous record to the departing record’s successor. The remaining aircraft stay linked.':'This was the first aircraft. Its successor becomes the new head.',(prev?prev.id+'.next':'head')+' = '+(f.next?.id||'null'))
 log(f.id+' departed and released A'+(f.g+1)+'.')
 }}
function values(row,other,kind){
 let chain=kind==='Linked list'||kind==='Gate list'
 return row.length?row.map((n,i)=>`<span class="token ${other.includes(n)?n===current().id?'located':'':'delta'}">${n}</span>`).join(chain?'<span class=wire>→</span>':''):'<span class=empty>Empty</span>'
}
function renderTrace(){
 let f=current()
 if(!f||lesson)return
 let {kind,id,n,old,now,code,title,why,value}=f
 let index=cursor<0?trail.length-1:cursor,review=index<trail.length-1
 let name=kind==='Undo stack'?'Stack':kind==='Circular queue'||kind==='Runway slots'?'Circular queue':kind==='Priority queue'?'Priority queue':kind.includes('queue')?'Queue':'Linked list'
 let hint=kind==='Undo stack'?'Top first':kind.includes('queue')&&kind!=='Circular queue'?'Front first':kind==='Linked list'?'Head first':''
 let codeText=code.replaceAll('>','&gt;')
 html('inspector',`<div class="row tracehead">${ic('layers',19,blue)}<b>${kind}</b><small class=end>#${n} · ${time(f.snapshot.t)}</small></div>
 <div class=story><h2>${title}</h2><p>${why}</p></div>
 <div class=changes><div class="row"><b>Before</b><small class=end>${hint}</small></div><div class="tokens prior">${values(old,now,kind)}</div>
 <b>After</b><div class="tokens after">${values(now,old,kind)}</div></div>
 <div class=snippet><small>JavaScript · ${name}</small><code>${codeText}</code><div>${value}</div></div>
 <div class="row tracebuttons"><button onclick="backLine()" ${!index?'disabled':''}>Back</button><button onclick="goLive(true)" class=end ${!paused?'disabled':''}>${review?'Go live':'Resume'}</button><button class=primary onclick="nextLine()">${ic('next',15)}Next step</button></div>`)
 html('trail',trail.slice(Math.max(0,index-11),index+1).reverse().map(t=>`<button class="${t===f?'selected':''}" onclick="inspect(trail.findIndex(item=>item.n===${t.n}))"><small>#${t.n} · ${time(t.snapshot.t)}</small>${t.title}</button>`).join(''))
 html('traceMode',review?(paused?'Reviewing a saved step':'Playing each operation'):paused?'Paused at the latest step':'Live · select a step to pause')
 $('home').classList.toggle('review',review)
 $('actions').querySelectorAll('button').forEach(b=>b.disabled=review)
 $('floats').querySelectorAll('button').forEach(b=>{if(b.getAttribute('onclick')==='forecast()')b.disabled=review})
 $('controls').querySelectorAll('button').forEach(b=>{if(b.title==='Undo command')b.disabled=review||!historyStack.length;if(b.title==='Step 5 seconds')b.disabled=review})
 if(review)html('status',paused?'Review':'Tracing')
 
}
function renderProgress(){
 if(lesson||view)return
 let f=current()
 if(f?.code.startsWith('f.p +=')&&cursor<0){
 let actual=find(f.id)
 if(actual&&actual.p<1&&actual.frameStart!==undefined){
 let from=actual.frameStart,to=actual.p,dt=(to-from)*[24,34,44][s.weather]
 $('inspector').querySelector('.prior .token').textContent='p = '+from.toFixed(4)
 $('inspector').querySelector('.after .token').textContent='p = '+to.toFixed(4)
 $('inspector').querySelector('.snippet div').textContent='dt = '+dt.toFixed(4)+' s  ·  duration = '+[24,34,44][s.weather]+' s'
 }
 }
 let tracks=s.busy.filter(Boolean).map(id=>find(id)).filter(Boolean)
 html('motion',tracks.map(a=>{
 let pct=Math.min(100,a.p*100),tag=a.state==='landing'?a.p<.22?'Approach':a.p<((a.g>=3)!==Boolean(a.r)?.46:.59)?'Landing':'Taxi to A'+(a.g+1):a.p<((a.g>=3)!==Boolean(a.r)?.54:.41)?'Taxi out':a.p<.78?'Takeoff':'Climb'
 return `<div class="motionrow ${a.id===f?.id?'match':''}"><b>${a.id}</b><span>${tag}</span><progress max=100 value="${pct.toFixed(1)}"></progress><code>p = ${Math.min(1,a.p).toFixed(4)}</code></div>`
 }).join('')||'<small>Both runways are free.</small>')
}
function updateScreen(now){
 let saveState=s
 if(!lesson&&!view&&cursor>=0)s=current().snapshot
 try{
 let repaint=!view&&(dirty||(!paused||lesson?.running)&&now-lastDraw>30)
 if(dirty)render()
 if(repaint){draw();renderProgress();lastDraw=now}
 }finally{s=saveState}
}

// Slow down simultaneous mutations without advancing the flight clock between them.
function liveTick(dt){
 if(view||lesson){tick(dt);return}
 if(hold>0){
   hold-=dt
   if(hold<=0){
    if(cursor>=0&&cursor<trail.length-1){cursor++;hold=1.8}
    else cursor=-1
    dirty=true
   }
   return
 }
 let before=serial
 tick(dt)
 if(serial>before+1){cursor=trail.findIndex(t=>t.n>before);hold=1.8}
}
