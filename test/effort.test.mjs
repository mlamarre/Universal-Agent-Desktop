import test from 'node:test';
import assert from 'node:assert/strict';
import {effortFor} from '../ui/effort.mjs';

test('adaptive effort is bounded by model support, manual choices and last turn',()=>{
 const model={reasoning:true,levels:['off','low','medium','high']};
 const task=(s,rows=[])=>effortFor(model,'auto',s,rows);
 assert.equal(task('bonjour'),'off');
 assert.equal(task('rename this file'),'low');
 assert.equal(task('implement a game'),'medium');
 assert.equal(task('debug a race condition'),'high');
 const errors=[{role:'user'},{failed:true},{failed:true}];
 assert.equal(task('continue',errors),'high');
 assert.equal(task('continue',[...errors,{role:'user'}]),'low');
 assert.equal(effortFor(model,'low','architecture',errors),'low');
 assert.equal(effortFor({...model,levels:['low']},'auto','architecture'),'low');
 assert.equal(effortFor({reasoning:false},'auto','debug'),'off');
});
