import test from 'node:test';
import assert from 'node:assert/strict';
import {contextWindow,installAdaptive,controller} from '../desktop/adaptive.mjs';
const result=(text,isError=false)=>({role:'toolResult',toolName:'read',isError,content:[{type:'text',text}]});

test('archive recovers exact branch-local slices after reload; keep recent outputs, failures and multimodal blocks',async()=>{
 const body='Z'.repeat(5500)+'exact middle'+'A'.repeat(4000);
 const messages=[{role:'user',content:'keep verbatim'},result(body),result('err'.repeat(1300),true),{...result('pic'.repeat(1200)),content:[{type:'image',data:'abc'}]},...['a','b','c','d'].map(c=>result(c.repeat(4300)))];
 const branch=()=>messages.map(message=>({message}));
 const view=contextWindow(branch).project(messages,8192);
 assert.equal(view.count,1);
 assert.equal(messages[1].content[0].text,body);
 const id=view.messages[1].content[0].text.match(/id=(\w+)/)[1];
 assert.equal((await contextWindow(branch).tool.execute('',{id,offset:5500,limit:12})).content[0].text,'exact middle');
 await assert.rejects(contextWindow(()=>[]).tool.execute('',{id}),/branch/);
 for(const i of [0,2,3,4,5,6,7]) assert.equal(view.messages[i],messages[i]);
 assert.equal(contextWindow(branch).project(messages,192000).omitted,0);
});

test('per-inference switching on tool feedback and model hints preserves fixed efforts',async()=>{
 for(const auto of [true,false]) {
  const model={id:'model',provider:'local',contextWindow:8192};let emit;
  const session={agent:{prepareRequest:async r=>({...r,model,thinkingLevel:'medium',context:{messages:[]}})},model,subscribe:f=>{emit=message=>f({type:'message_end',message});},thinkingLevel:'medium',supportsThinking:()=>true,getAvailableThinkingLevels:()=>['low','medium','high']};
  const policy=installAdaptive(session,null,auto,()=>{});
  const levels=[];
  for(const [failure,hint] of [[null],[false],[false],[true],[true],[false],[false,'routine'],[false,'diagnose']]){
    if(failure!==null)emit(result('test',failure));
    policy.suggest(hint);
    const p=await session.agent.prepareRequest({});levels.push(p.thinkingLevel);
    emit({role:'assistant',timestamp:levels.length,usage:{reasoning:11}});
  }
  assert.deepEqual(levels,auto?['medium','low','low','medium','high','high','low','high']:Array(8).fill('medium'));
  assert.equal(policy.trace.length,8);
  assert.equal(policy.trace[0].reasoning,11);
 }
});

test('version deltas keep latest read exact and recover previous version',async()=>{
 const read=(id,word)=>[{role:'assistant',content:[{type:'toolCall',id,name:'read',arguments:{path:'app.js'}}]},
  {...result('a'.repeat(3000)+word+'b'.repeat(3000)),toolCallId:id}];
 const rows=[...read('a','OLD'),...read('b','NEW')];
 const archive=contextWindow(()=>[]);
 const view=archive.project(rows,192000);
 assert.equal(view.messages.at(-1),rows.at(-1));
 const excerpt=view.messages[1].content[0].text;
 assert.match(excerpt,/previous middle="OLD"/);
 assert.equal((await archive.tool.execute('',{id:excerpt.match(/id=(\w+)/)[1]})).content[0].text,rows[1].content[0].text);
 assert.equal(archive.project(rows,192000,.9).count,0);
});

test('economy trims first noisy result, preserves diagnostics and retrieves exact windows',async()=>{
 const text='x'.repeat(5000)+'\nFAIL: something important\n'+'y'.repeat(3000)+'needle'+'z'.repeat(5000);
 const log={...result(text),toolName:'bash'};
 const a=contextWindow(()=>[],true);
 const view=a.project([log],196608);
 const excerpt=view.messages[0].content[0].text;
 assert.match(excerpt,/FAIL: something important/);assert.ok(view.omitted>11000);
 const id=excerpt.match(/id=(\w+)/)[1];
 const match=await a.tool.execute('',{id,find:'needle',limit:50});
 assert.match(match.content[0].text,/needle/);assert.ok(match.content[0].text.length<130);
 assert.equal(a.project([{...log,isError:true}],196608).count,0);
 assert.equal(contextWindow(()=>[]).project([log],196608).count,0);
 assert.equal(a.project([result(text)],196608).count,0);
});

test('bounded synthetic long session: compare transmitted text, do not estimate billing',()=>{
 const messages=[];const archive=contextWindow(()=>[]);
 let raw=0,projected=0;
 for(let i=0;i<60;i++){
  messages.push({role:'user',content:'check '+i},result('file '+(i%20)+'\n'+'x'.repeat(8000)));
  const p=archive.project(messages,196608);
  const size=JSON.stringify(messages).length;raw+=size;projected+=JSON.stringify(p.messages).length;
  assert.equal(p.messages.at(-1),messages.at(-1));
 }
 assert.ok(projected<raw*.55);
 console.log({raw,projected,reduction:1-projected/raw});
});

test('long sessions fold older write toolCall payloads and older PDF/text attachments with exact recall_output recovery',async()=>{
 const pdfBody='TITLE\n'+'chapter '.repeat(1500)+'SECRET-SPEC-99\n'+'appendix '.repeat(1200);
 const writeBody='// generated\n'+'const x = 1;\n'.repeat(1200)+'EXPORT_TOKEN=42;\n';
 const messages=[
  {role:'user',content:`Summarize this spec.\n\n--- Attached file: spec.pdf ---\n${pdfBody}\n--- End attachment ---`},
  {role:'assistant',content:[{type:'toolCall',id:'w1',name:'write',arguments:{path:'out.js',content:writeBody}}]},
  {role:'toolResult',toolCallId:'w1',toolName:'write',isError:false,content:[{type:'text',text:'ok'}]},
  {role:'assistant',content:[{type:'text',text:'Written.'}]},
  {role:'user',content:'Now explain line 5.'},
  {role:'assistant',content:[{type:'text',text:'Latest reply'}]},
 ];
 const branch=()=>messages.map(message=>({message}));
 const view=contextWindow(branch,true).project(messages,32768);
 assert.ok(view.omitted>30000,`expected >30k chars omitted, got ${view.omitted}`);
 // User question kept verbatim; old attachment folded
 assert.match(view.messages[0].content,/^Summarize this spec\./);
 const attId=view.messages[0].content.match(/Historical attachment .*?id=([a-f0-9]{24})/)[1];
 // Old write payload folded while preserving path
 const writeStub=view.messages[1].content[0].arguments.content;
 assert.match(writeStub,/Historical write .*?path=out\.js/);
 const writeId=writeStub.match(/id=([a-f0-9]{24})/)[1];
 // Original messages untouched
 assert.equal(messages[1].content[0].arguments.content,writeBody);
 // Fresh contextWindow recovers BOTH from session branch after reload!
 const reloaded=contextWindow(branch,true);
 const attHit=await reloaded.tool.execute('',{id:attId,find:'SECRET-SPEC-99',limit:60});
 assert.match(attHit.content[0].text,/SECRET-SPEC-99/);
 const writeHit=await reloaded.tool.execute('',{id:writeId,find:'EXPORT_TOKEN=42',limit:60});
 assert.match(writeHit.content[0].text,/EXPORT_TOKEN=42/);
});

test('controller breaks repeated tool loops, drops to low after verified green tests, and drops faster in lean mode',()=>{
 const r=controller(['low','medium','high'],'medium',true);
 // 1 clean read-only shortcut drops to low in lean mode
 assert.deepEqual(r([{role:'toolResult',toolName:'locate_symbol',isError:false,content:[{type:'text',text:'ok'}]}],undefined,'locate:a'),['low','routine']);
 // Repeating exact same call signature escalates to high to break loop
 assert.deepEqual(r([{role:'toolResult',toolName:'locate_symbol',isError:false,content:[{type:'text',text:'ok'}]}],undefined,'locate:a'),['high','break loop']);
 // After loop window clears, passing bash tests drop to low
 r([{role:'toolResult',toolName:'edit',isError:false,content:[{type:'text',text:'ok'}]}],undefined,'edit:x');
 assert.deepEqual(r([{role:'toolResult',toolName:'bash',isError:false,content:[{type:'text',text:'# pass 42\n# fail 0'}]}],undefined,'bash:test'),['low','verified']);
 // Low maxTokens model drops reasoning to off on failed write/edit instead of escalating to high truncation loop
 const small=controller(['off','low','high'],'low',true,true);
 assert.deepEqual(small([{role:'toolResult',toolName:'write',isError:true,content:[{type:'text',text:'invalid json'}]}],undefined,'write:big'),['off','output budget']);
});

test('controller keeps high for planning and diagnosis, steps down for execution',()=>{
 const res=(toolName,isError=false,text='ok')=>[{role:'toolResult',toolName,isError,content:[{type:'text',text}]}];
 const r=controller(['low','medium','high'],'high',false);
 assert.deepEqual(r([]),['high','initial']);
 assert.deepEqual(r(res('write'),undefined,'w1'),['medium','after edit']);
 assert.deepEqual(r(res('bash',false,'built'),undefined,'b1'),['medium','execute']);
 assert.deepEqual(r(res('bash',true,'FAIL'),undefined,'b2'),['high','failed check']);
 assert.deepEqual(r(res('bash',true,'FAIL'),undefined,'b3'),['high','diagnosis']);
 assert.deepEqual(r(res('edit'),undefined,'e1'),['high','diagnosis']);
 assert.deepEqual(r(res('bash',false,'PASS\nexit code 0'),undefined,'b4'),['low','verified']);
 const lean=controller(['low','medium','high'],'high',true);
 lean([]);
 assert.deepEqual(lean(res('edit'),undefined,'e'),['low','after edit']);
});
