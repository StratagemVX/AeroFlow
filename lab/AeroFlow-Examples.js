// AeroFlow. Run with Node.js 18+ or use the accompanying standalone HTML.
// Each chapter is a small independent exercise from the video.
function run(ids = ['AI302','6E215','UK842'], priority = 2) {
  const [first,second,third] = ids;
  const steps = [];
  let chapter;
  function step(code, read, change, why) {
    const before = structuredClone(read());
    change();
    const after = structuredClone(read());
    steps.push({chapter, code, before, after, why});
  }
  chapter = '00:18 • Names and values';
  let flight;
  step('flight = first', () => ({flight: flight ?? 'undefined'}), () => flight = first,
    'The equals sign stores the value on its right under the name on its left.');
  let type;
  step('type = typeof flight', () => ({flight,type: type ?? 'unknown'}), () => type = typeof flight,
    'A string is text. An ID can contain letters and digits.');

  chapter = '00:36 • Array and queue';
  const q = [];
  let front = null;
  const line = () => ({q, size:q.length, first:q[0] ?? null});
  for(const id of ids) {
    step('q.push('+JSON.stringify(id)+')',line,() => q.push(id),
      'Push appends one ID. Its index equals the old length. The earliest flight stays in front.');
  }
  step('front = q[0]', () => ({q,front}), () => front = q[0],
    'A peek reads the first entry. Index zero means the first position.');
  chapter = '01:48 • Dequeue';
  let removed = null;
  step('if (q.length) removed = q.shift()', () => ({...line(),removed}),
    () => { if(q.length) removed = q.shift(); },
    'First in, first out. Shift returns the first ID. The rest move left.');

  chapter = '02:24 • Build the linked list';
  let head = null;
  const list = () => {
    const links = [];
    for(let n=head;n;n=n.next) links.push(n.id);
    return links.concat('null').join(' → ');
  };
  for(const id of [first,second]) {
    let node = null;
    const view = () => ({head:list(),newNode:node?.id ?? null,next:node?.next?.id ?? null});
    step('node = {id: "' + id + '", next: head}',view,() => node={id,next:head},
      'Preserve the old starting point in the next field.');
    step('head = node',view,() => head=node,
      'Move the starting reference to the new record. This does not change arrival order.');
  }
  chapter = '03:00 • Follow links';
  let node = head;
  while(node && node.id !== first) {
    step('node = node.next', () => ({list:list(),target:first,current:node?.id ?? null}),
      () => node=node.next, 'Move until the ID matches or the link is null. Head stays put.');
  }

  chapter = '03:36 • Gates';
  const gates = Array.from({length:6},(_,i) => ({name:'A'+(i+1),id:'busy'}));
  let free;
  const gateView = () => ({gates:gates.map(g=>g.id),match:free?.name ?? 'none',waiting:q});
  const search = () => free=gates.find(g=>!g.id);
  step('free = gates.find(g => !g.id)',gateView,search,'All six gates are occupied. Keep the requests in the queue.');
  step('gates[1].id = null',gateView,() => gates[1].id=null,'The second gate opens. Its index is 1.');
  step('free = gates.find(g => !g.id)',gateView,search,'Find stops at the first free gate. The simulator reads the gate chain into an array for this search.');

  chapter = '04:12 • Circular queue';
  const runways = ['09L','27L'];
  let turn = 0;
  for(let i=0;i<2;i++) {
    step('turn = (turn + 1) % 2',() => ({turn,next:runways[turn]}),() => turn=(turn+1)%2,
      'The remainder stays inside the ring. It alternates between 0 and 1.');
  }
  chapter = '04:30 • Busy runways';
  let r=turn;
  const busy=[first,'occupied'];
  const view=() => ({turn,checking:runways[r],busy,waiting:q,gateA2:gates[1].id});
  step('if (busy[r]) r = 1 - r',view,() => {if(busy[r]) r=1-r;},'With two slots, subtraction picks the other slot.');
  function clearance() {
    if(!free || free.id || busy[r] || !q.length) return;
    const id = q.shift();
    free.id = busy[r] = id;
    turn = (r+1)%2;
  }
  step('clearance()',view,clearance,'Neither runway is available, so no request leaves the line.');
  step('busy[1] = null',view,() => busy[1]=null,'Runway 27L clears.');
  step('clearance()',view,clearance,'Remove the front ID, reserve the gate, occupy the runway and advance the pointer.');

  chapter = '04:48 • Motion';
  let p=0;
  const motion=() => ({p,percent:p*100,runway:busy[r],gate:free.id});
  for(let i=0;i<4;i++) step('p += 6 / 24',motion,() => p+=6/24,'Six seconds cover a quarter of the clear-weather route.');
  step('if (p >= 1) busy[r] = null',motion,() => {if(p>=1) busy[r]=null;},'Release the runway and keep the gate occupied.');

  chapter = '05:24 • Departure queue';
  const out=[];
  let clock=24;
  const ready=clock+32;
  const departures=() => ({clock,ready,out,busy,gate:free.id});
  step('clock += 32',departures,() => clock+=32,'Wait through turnaround.');
  step('if (clock >= ready) out.push(free.id)',departures,() => {if(clock>=ready) out.push(free.id);},'Queue the aircraft for takeoff.');
  step('if (!busy[1]) busy[1] = out.shift()',departures,() => {if(!busy[1]) busy[1]=out.shift();},'The free runway receives the next departure.');
  step('free.id = null; busy[1] = null',departures,() => {free.id=null;busy[1]=null;},'When departure finishes, release both resources.');

  chapter = '05:42 • Unlink a node';
  head={id:second,next:{id:first,next:{id:third,next:null}}};
  const prev=head, f=prev.next;
  step('prev.next = f.next',() => ({chain:list()}),() => prev.next=f.next,'In a new three-node chain, bypass the middle node.');
  step('head = head.next',() => ({chain:list()}),() => head=head.next,'When the head leaves there is no previous node.');

  chapter = '06:18 • Priority queue';
  const rank={EM101:1,EM202:priority,EM303:2};
  const urgent=[];
  const emergency=() => ({line:urgent.map(x=>x+' • '+rank[x]),front:urgent[0] ?? null});
  for(const id of Object.keys(rank)) {
    step('urgent.push("'+id+'")',emergency,() => urgent.push(id),'Append an emergency request.');
    step('urgent.sort((a,b) => rank[b] - rank[a])',emergency,() => urgent.sort((a,b)=>rank[b]-rank[a]),
      'Higher scores go first. Stable sorting preserves the order of tied flights. Emergency requests still need space.');
  }
  chapter = '06:54 • Copies and references';
  const airport={weather:'clear'},alias=airport;
  let copy;
  const copies=() => ({airport:airport.weather,alias:alias.weather,copy:copy?.weather ?? null});
  step('alias.weather = "rain"',copies,() => alias.weather='rain','Both names refer to one object.');
  step('copy = structuredClone(airport)',copies,() => copy=structuredClone(airport),'Save an independent state.');
  step('airport.weather = "fog"',copies,() => airport.weather='fog','The copy stays rainy.');

  chapter = '07:30 • Undo stack';
  const stack=[];
  let s={weather:'clear',queue:[...q]};
  const saved=() => ({current:s.weather,stack:stack.map(x=>x.weather),depth:stack.length});
  for(const weather of ['rain','fog']) {
    step('stack.push(structuredClone(s))',saved,() => stack.push(structuredClone(s)),'Save the current state before a command.');
    step('s.weather = "'+weather+'"',saved,() => s.weather=weather,'Change only the current state.');
  }
  for(let i=0;i<3;i++) step('if (stack.length) s = stack.pop()',saved,() => {if(stack.length) s=stack.pop();},
    'Last in, first out. Restore the newest state first. Skip the third pop because the stack is empty.');

  chapter = '07:48 • Waiting time';
  const now=30, arrivals=[20,10];
  let waits=[],average=null;
  const times=() => ({now,arrivals,waits,average});
  step('waits = arrivals.map(t => now - t)',times,() => waits=arrivals.map(t=>now-t),'Subtract each arrival time from the same clock reading.');
  step('average = (waits[0] + waits[1]) / 2',times,() => average=(waits[0]+waits[1])/2,'The two flights waited 10 and 20 seconds. The average is 15 seconds.');
  return steps;
}
if(typeof window==='undefined') {
  for(const row of run()) console.log(row.chapter,row.code,'\n',row.before,'→',row.after,'\n',row.why,'\n');
}
