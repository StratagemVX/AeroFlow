// Small, replayable examples keep practice independent of the live airport.
const lessons=[
{title:'Queue',goal:'Who lands first?',rule:'First in, first out (FIFO)',why:'For flights with equal urgency, arrival order is easy to explain and keeps new arrivals from jumping ahead. Departures use their own line.',alt:'Stack',other:'A stack serves the newest flight. If planes keep arriving, AI302 could wait indefinitely.',a:'AI302',b:'SG109',question:'A fourth plane arrives just before clearance. Which flight should land first?',answer:'AI302 joined first. Adding a flight at the back never changes who is first.',cost:'A deque can add and remove at opposite ends in O(1). This prototype uses an array, so removing the front can shift O(n) entries.'},
{title:'Priority queue',goal:'Who needs the runway most?',rule:'Highest urgency first',why:'An emergency cannot wait for every routine arrival. A priority queue serves the most urgent flight first. Equal priorities keep their arrival order.',alt:'Regular queue',other:'Arrival order alone would clear AI302 first, leaving the critical flight waiting.',a:'EM101',b:'AI302',question:'An urgent request is already waiting. A critical request arrives. Who gets the next free runway?',answer:'Critical outranks urgent. It does not interrupt a landing already in progress.',cost:'This demo sorts emergency requests after insertion. A binary heap can insert and remove in O(log n), using arrival order to break ties.'},
{title:'Linked list',goal:'How do we remove a flight?',rule:'Follow the next link',why:'Each record stores a flight and a link to the next record. Once the previous record is known, one link change removes the departed aircraft. The gate list also uses links to find the first free gate.',alt:'Packed array',other:'An ordered array also works. Removing a middle record shifts later entries left to fill the gap. Arrays are useful for direct access by position.',a:'1 link changed',b:'2 records moved',question:'6E215 is leaving. Which record should AI302 point to next?',answer:'UK842 is the successor of 6E215. Keep that link so the rest of the list stays reachable.',cost:'Finding a record takes O(n) in the worst case. Unlinking takes O(1) once its predecessor is known. The simulator also traverses the list to locate the predecessor.'},
{title:'Stack',goal:'Which command should Undo reverse?',rule:'Last in, first out (LIFO)',why:'Undo should reverse the most recent change while preserving earlier ones. The simulator saves the airport state before each command.',alt:'Queue',other:'Restoring the oldest snapshot first would erase both the aircraft addition and the weather change.',a:'Undo rain',b:'Undo aircraft',question:'You add AI302, then turn on rain. What should one Undo reverse?',answer:'The weather change is on top. The previous snapshot still contains AI302.',cost:'Push and pop at the end of an array are typically O(1) amortized. Copying an airport snapshot costs time and memory proportional to its size.'},
{title:'Circular queue',goal:'Which runway gets the next turn?',rule:'Move forward, then wrap around',why:'Rotating the starting position gives both runways a turn. If the next one is busy, the scheduler checks the other. When both are busy, the flight waits.',alt:'Fixed first choice',other:'Always starting with 09L would keep choosing it whenever both runways are free. The other runway could sit unused.',a:'09L, 27L, 09L',b:'09L, 09L, 09L',question:'The pointer is at index 1. With two runways, what comes after index 1?',answer:'Index 0. The remainder of 2 divided by 2 is 0, so the pointer wraps around.',cost:'Advancing the pointer takes O(1). Checking for a free runway can take O(r) for r runways. AeroFlow uses a two-slot rotation with a pointer.'}
]
let topic=0,frame=0,playing=0,choice='',liveMode=false
const record=(id,label='')=>({id,label})
function examples(i){
let seq=[],nodes=[],head='',result='',lane=0,extra=''
function add(title,desc,code,active='',action='Waiting',flight=active){
seq.push({title,desc,code,active,action,flight,head,result,lane,extra,nodes:structuredClone(nodes)})}
if(i===0){
nodes=['AI302','6E215','UK842'].map(id=>record(id))
add('Start at the front','AI302 arrived first. Read the line from left to right. New requests join the rear.','front = arrivals[0]','AI302')
nodes.push(record('SG109'))
add('Enqueue · add at the rear','SG109 has just arrived. It joins behind UK842. Three flights are still ahead of it.','arrivals.push("SG109")','SG109','Joining')
add('Peek · look at the front','The runway is clear. Read the first request without removing it. The queue still holds four flights.','next = arrivals[0]','AI302','Selected')
result=nodes.shift().id
add('Dequeue · remove the front','AI302 leaves the queue to land. 6E215 becomes the front and SG109 stays at the rear.','cleared = arrivals.shift()','6E215','Landing',result)
}else if(i===1){
nodes=[record('AI302','Routine'),record('6E215','Routine')]
add('Start with routine traffic','AI302 is first in the regular queue. A free runway would normally go to AI302.','next = regular[0]','AI302')
nodes.unshift(record('EM201','Urgent'))
add('Insert an urgent request','EM201 needs help. The scheduler checks emergency requests before the routine queue.','urgent.push("EM201")','EM201','Urgent')
nodes.unshift(record('EM101','Critical'))
add('Compare urgency','EM101 is critical, so it goes before the urgent flight. The two routine requests keep their order.','urgent.sort(highestPriorityFirst)','EM101','Critical')
nodes.splice(1,0,record('EM102','Critical'))
add('Break a tie by arrival time','EM102 is also critical. EM101 arrived earlier, so EM102 waits behind it.','sortBy(priority, arrivalTime)','EM102','Critical')
result=nodes.shift().id
add('Clear the highest priority','EM101 gets the free runway. EM102 is next. This diagram combines the emergency and regular lines in service order.','cleared = urgent.shift()','EM102','Landing',result)
}else if(i===2){
nodes=['AI302','6E215','UK842','SG109'].map(id=>record(id))
add('Read the head','The head is the first record. Its next link points to 6E215. We need to remove 6E215 after takeoff.','previous = head','AI302','Scanning')
add('Follow one link','The next record matches the departing flight. Keep AI302 as the previous record.','current = previous.next','6E215','Departing')
extra='UK842'
add('Remember the successor','Read the link stored in 6E215 before unlinking it. That link leads to UK842.','after = current.next','UK842','Next record')
result=nodes.splice(1,1)[0].id
add('Reconnect the chain','AI302 now points straight to UK842. SG109 stays connected. The departed record is no longer in the active list.','previous.next = after','AI302','Departed',result)
}else if(i===3){
add('Start with an empty stack','The sky is clear. No commands have run, so there is nothing to undo.','history = []','','Clear','No flights')
nodes.unshift(record('Add AI302','Saved empty airport'))
add('Push the first snapshot','Save the empty airport, then add AI302. The most recent command sits at the top.','save("Add AI302"); insert("AI302")','Add AI302','Clear','AI302')
nodes.unshift(record('Set rain','Saved AI302 in clear weather'))
add('Push another snapshot','Save the current state, then turn on rain. The weather command goes above the aircraft command.','save("Set rain"); weather = rain','Set rain','Rain','AI302')
result=nodes.shift().id
add('Pop the top snapshot','Undo restores clear weather. AI302 stays because its addition happened earlier.','state = history.pop().data','Add AI302','Clear','AI302')
result=nodes.shift().id
add('Undo once more','The earlier snapshot restores the empty airport. The stack is empty again.','state = history.pop().data','','Clear','No flights')
}else{
nodes=[record('09L','Free'),record('27L','Free')];head=0
add('Begin at index 0','Two slots form a loop. The pointer marks which runway to check first. Both are available.','turn = 0','09L','Next','AI302')
nodes[0].label='AI302';head=1
add('Assign 09L and move','AI302 takes runway 09L. Move from slot 0 to slot 1. The % sign means remainder after division.','turn = (0 + 1) % 2   // 1','27L','Landing','AI302')
nodes[0].label='Free';nodes[1].label='6E215';head=0;lane=1
add('Wrap back to zero','AI302 has finished. 6E215 takes 27L. Adding one gives 2, and 2 divided by 2 leaves remainder 0.','turn = (1 + 1) % 2   // 0','09L','Landing','6E215')
nodes[0].label='UK842';head=1;lane=0
add('Use the first runway again','UK842 takes 09L. Both runways are now occupied, so the next request waits.','if (bothBusy) wait()','27L','Landing','UK842')
nodes[0].label='Free';head=0
add('Skip a busy slot','09L becomes free first. The pointer checks 27L, sees 6E215 there and checks slot 0 instead.','if (busy[turn]) tryOtherSlot()','09L','Selected','SG109')
nodes[0].label='SG109';head=1
add('Assign the available runway','SG109 uses 09L. The next search starts at slot 1 again. Rotation sets the search order, not a guarantee of equal use.','turn = (assigned + 1) % 2','27L','Landing','SG109')
}
return seq}
function stopPlay(){clearInterval(playing);playing=0}
function selectTopic(i){stopPlay();topic=i;frame=0;choice='';liveMode=false;dirty=true}
function moveFrame(n){stopPlay();frame=n;dirty=true}
function playFrames(){if(playing){stopPlay();dirty=true;return}
let last=examples(topic).length-1
if(frame===last)frame=0
playing=setInterval(()=>{if(view!==1||liveMode)return stopPlay();frame++;if(frame===last)stopPlay();dirty=true},5000);dirty=true}
function learnBar(){
return '<div class="row studybar">'+lessons.map((v,i)=>`<button class="${!liveMode&&i===topic?'selected':''}" onclick="selectTopic(${i})">${v.title}</button>`).join('')+`<button class="watch ${liveMode?'selected':''}" onclick="stopPlay();liveMode=true;dirty=true">${ic('log')} Live airport</button></div>`}
function diagram(f){
if(topic===4)return `<div class=ring><svg viewBox="0 0 320 144" width="100%"><defs><marker id=tip markerWidth="7" markerHeight="7" refX="5" refY="3" orient="auto"><path d="M0 0L6 3L0 6" fill="#1760e9"/></marker></defs><g stroke="#1760e9" stroke-width="2.5" fill="none" marker-end="url(#tip)"><path d="M65 38 Q160 -21 255 38"/><path d="M255 106 Q160 165 65 106"/></g><text x="160" y="78" text-anchor="middle" fill="#475c76" font-size="14">turn = ${f.head}</text></svg>${f.nodes.map((n,i)=>`<div data-key="${n.id}" class="cell ring${i} ${f.active===n.id?'focus':''}"><small>Index ${i}</small><b>${n.id}</b><small>${n.label}</small></div>`).join('')}</div>`
if(!f.nodes.length)return '<div class="emptyStack">Empty stack</div>'
return `<div class="chain type${topic}">${f.nodes.map((n,i)=>{
let label=topic===3?i?'Earlier':'Top':topic===2?i?'Record':'Head':i===0?'Front':i===f.nodes.length-1?'Rear':'#'+(i+1)
return `<div class="cell ${f.active===n.id?'focus':''} ${n.label==='Critical'?'critical':''}" data-key="${n.id}"><small>${label}</small><b>${n.id}</b>${topic===2?'<small>next · '+(f.nodes[i+1]?.id||'null')+'</small>':n.label?'<small>'+n.label+'</small>':''}</div>`}).join(topic===2?'<span class=linker>→</span>':'')}</div>`}
function strip(f){
let color=f.action==='Critical'||f.flight.startsWith('EM')?'#ff9294':'#81ddff'
let x=({Landing:66,Departed:91,Departing:72,Selected:38,Joining:16})[f.action]||26
return `<div class="strip ${f.action==='Rain'?'wet':''}"><div class=airlabel>${f.flight} · ${f.action}</div><div class=runway><b>${f.lane?'27L':'09L'}</b><i></i><b>${f.lane?'09R':'27R'}</b></div>${f.flight==='No flights'?'':`<div data-key="jet" class=mini style="left:${x}%;color:${color}"><svg width="56" height="48" viewBox="0 0 80 72"><path fill="currentColor" d="M79 36Q78 31 67 30H49L28 1H21L30 30L12 32L4 22H0L3 36L0 50H4L12 40L30 42L21 71H28L49 42H67Q78 41 79 36Z"/><path d="M70 33q5 3 0 6M18 36h44" fill="none" stroke="#16396d" stroke-width="2"/></svg></div>`}</div>`}
function drawLearn(){
let data=lessons[topic],seq=examples(topic),f=seq[frame],end=frame===seq.length-1
let old=new Map([...document.querySelectorAll('#board [data-key]')].map(el=>[el.dataset.key,el.getBoundingClientRect()]))
let opts=[['AI302','SG109'],['EM101','EM201'],['UK842','SG109'],['Undo rain','Undo aircraft'],['Index 0','Index 2']][topic],correct=opts[0];if(topic%2)opts.reverse()
let body=learnBar()+`<div class=studio><div class="card demo"><div class="row studiotitle"><h2>${data.goal}</h2><small class=end>Step ${frame+1} of ${seq.length}</small></div>
<div id=board>${strip(f)}<div class=workspace><div class="row boardtitle"><b>${data.title}</b><small class=end>${topic===4?'Blue = next check':'Blue = current record'}</small></div><div class=diagram>${diagram(f)}</div>
<div class=outcome>${f.result?'Removed · '+f.result:topic===2?'Each arrow is a stored link. Null means end.':topic===3?'Add and remove at the top.':topic===4?'Follow the arrows around the loop.':topic===1?'Service order · emergencies before routine flights':'Front is served first · new arrivals join the rear'}</div></div></div>
<div class=brief><b>${f.title}</b>${f.desc}</div><div class=player><div class=markers>${seq.map((st,i)=>`<button aria-label="Step ${i+1}: ${st.title}" class="${i<=frame?'past':''}" onclick="moveFrame(${i})"></button>`).join('')}</div><div class=row><button onclick="moveFrame(0)" title="Restart example" class=icon>${ic('reset')}</button><button onclick="moveFrame(${frame-1})" ${!frame?'disabled':''}>Back</button><button class=end onclick="playFrames()">${ic(playing?'pause':'play',14)}${playing?'Pause':end?'Replay':'Play'}</button><button class=primary onclick="${end?'selectTopic('+(topic+1)%5+')':'moveFrame('+(frame+1)+')'}">${end?'Next concept':'Next step'}</button></div></div></div>
<div class="card notes"><div aria-live=polite><small>${data.rule}</small><h2>${f.title}</h2><p>${f.desc}</p><code>${f.code}</code></div><h3>Why use a ${data.title.toLowerCase()}?</h3><p>${data.why}</p><details><summary>How much work does it take?</summary><p>${data.cost}</p></details></div></div>
<div class="studio below"><div class="card notes"><h2>What if we used a ${data.alt.toLowerCase()}?</h2>${comparison(topic)}<p>${data.other}</p></div>
<div class="card notes"><h2>Predict the result</h2><p>${data.question}</p><div class=answers>${opts.map(v=>`<button class="${choice===v?v===correct?'right':'wrong':''}" onclick="stopPlay();choice='${v}';dirty=true">${v}</button>`).join('')}</div><p role=status>${choice?(choice===correct?'Correct. ':'Try again. ')+data.answer:''}</p></div></div>`
html('detail',body)
if(!matchMedia('(prefers-reduced-motion: reduce)').matches)for(let el of document.querySelectorAll('#board [data-key]')){
let a=old.get(el.dataset.key),b=el.getBoundingClientRect()
if(a&&a.left===b.left&&a.top===b.top){if(el.classList.contains('focus'))el.animate([{scale:1},{scale:1.06},{scale:1}],{duration:450});continue}
el.animate([a?{translate:(a.left-b.left)+'px '+(a.top-b.top)+'px'}:{translate:'0 -20px',opacity:0},{translate:'0 0',opacity:1}],{duration:650,easing:'cubic-bezier(.2,.7,.3,1)'})}
}
function comparison(i){
let paths=[
[['AI302','6E215','UK842','SG109'],['SG109','UK842','6E215','AI302']],
[['EM101','EM102','EM201','AI302','6E215'],['AI302','6E215','EM201','EM101','EM102']],
[['AI302','UK842','SG109'],['AI302','UK842','SG109']],
[['Set rain','Add AI302'],['Add AI302','Set rain']],
[['09L','27L','09L'],['09L','09L','09L']]
][i]
let d=lessons[i]
return '<p>'+['Landing order after SG109 joins','Landing order after all five requests','After deleting 6E215, both keep the same order. Highlighted records need updating.','Undo order after two commands','Three assignments with both runways free each time'][i]+'</p><div class=compare>'+paths.map((path,j)=>`<div><small>${j?d.alt:d.title} · ${j?d.b:d.a}</small><div class=route>${path.map((v,k)=>`<b class="${i===2?(j?k>0:k===0)?'lit':'':!k||i===4?'lit':''}">${v}</b>`).join('<span>→</span>')}</div></div>`).join('')+'</div>'
}
