import test from 'node:test';
import assert from 'node:assert/strict';
import {mkdtemp,writeFile,rm,mkdir} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {runTurn} from '../desktop/cli.mjs';

test('CLI streams retain post-tool answers without a final newline and flag cutoffs', {skip:process.platform==='win32'}, async t=>{
  const home=await mkdtemp(join(tmpdir(),'uad-stream-'));
  const old=process.env.HOME;
  process.env.HOME=home;
  t.after(async()=>{process.env.HOME=old;await rm(home,{recursive:true,force:true});});
  const bin=join(home,'.local/bin');await mkdir(bin,{recursive:true});
  for (const [provider,command,events] of [
    ['claude-code','claude',[
      {type:'assistant',message:{content:[{type:'text',text:'Checking'},{type:'tool_use',id:'a',name:'Read',input:{path:'test'}}]}},
      {type:'user',message:{content:[{type:'tool_result',tool_use_id:'a',content:'ok'}]}},
      {type:'result',subtype:'success',result:'Finished'}]],
    ['antigravity','agy',[
      {event:'step_update',step_update:{step_type:'agent_response',text_delta:'Checking',state:'DONE'}},
      {event:'step_update',step_update:{step_type:'tool',step_index:2,tool_name:'Read',tool_info:{output:'ok'},state:'DONE'}},
      {event:'result',result:{status:'SUCCESS',response:'Finished'}}]]]) {
    const fixture=async rows=>{
      await writeFile(join(bin,command),`#!/bin/sh\ncat >/dev/null\nprintf '%s' '${rows.map(r=>JSON.stringify(r)).join('\n')}'`,{mode:0o755});
      const seen=[];
      const result=await runTurn({provider,id:'default',mode:'plan',cwd:home,prompt:'test',on:name=>seen.push(name)});
      assert.deepEqual(seen,['delta','tool','cliResult','toolEnd']);
      return result;
    };
    const good=await fixture(events);
    assert.equal(good.text,'Checking\n\nFinished');assert.equal(good.error,'');
    const truncated=await fixture(events.slice(0,-1));
    assert.match(truncated.error,/without a completion/);
    assert.equal(truncated.needsSummary,false);
    const end=command==='agy'?{event:'result',result:{status:'SUCCESS',conversation_id:'id'}}:{type:'result',subtype:'success',session_id:'id'};
    const silent=await fixture([...events.slice(0,-1),end]);
    assert.equal(silent.needsSummary,true);
    assert.match(silent.error,/without a final answer/);
  }
});
