import {promisify} from 'node:util';
import {execFile} from 'node:child_process';
import {mkdir,realpath,readdir,stat} from 'node:fs/promises';
import {join,dirname,relative,resolve,isAbsolute,sep} from 'node:path';
import {randomUUID} from 'node:crypto';
import {review,locate,vendors} from './review.mjs';
const exec=promisify(execFile);
async function git(cwd,args){return (await exec('git',['-c','core.hooksPath='+ (process.platform==='win32'?'NUL':'/dev/null'),'-c','core.fsmonitor=false',...args],{cwd,timeout:60000,maxBuffer:4e6,windowsHide:true})).stdout.trim();}
export async function listWorktrees(cwd){
 const data=await git(cwd,['worktree','list','--porcelain','-z']);
 const trees=data.split('\0\0').map(block=>{const parts=block.split('\0');return {path:parts.find(s=>s.startsWith('worktree '))?.slice(9),branch:parts.find(s=>s.startsWith('branch refs/heads/workspace/'))?.slice(18)};}).filter(t=>t.path&&t.branch).slice(0,20);
 return Promise.all(trees.map(async t=>{const files=await git(t.path,['status','--porcelain','-uno']).catch(()=>null);const status=files===null?null:await git(t.path,['status','--porcelain','--untracked-files=normal']).catch(()=>null);return {...t,files:status===null?'?':status.split('\n').filter(Boolean).length};}));
}
const LIMITED=/usage limit|rate.?limit|quota|subscription sharing|resource.?exhausted|too many requests|\b429\b|limit (?:reached|exceeded)|out of (?:credits|budget)/i;
const SKIP=new Set(['.git','node_modules','.venv','venv','__pycache__','.desktop-worktrees','.cache','dist','build']);
// Files under dir modified after since, for folders without Git. Bounded walk.
async function touched(dir,since,limit=200){
 const out=[];let seen=0;const queue=[dir];
 while(queue.length&&seen<20000&&out.length<limit){
  const d=queue.shift();let entries=[];try{entries=await readdir(d,{withFileTypes:true});}catch{continue;}
  for(const e of entries){seen++;const p=join(d,e.name);
   if(e.isDirectory()){if(!SKIP.has(e.name))queue.push(p);}
   else if(e.isFile()){try{if((await stat(p)).mtimeMs>=since)out.push(relative(dir,p));}catch{}}
  }
 }
 return out;
}
async function gitRoot(cwd){try{return await realpath(await git(cwd,['rev-parse','--show-toplevel']));}catch{return null;}}
export function implementationTool(enabled,cwd,confirm,status){
 const allowed=vendors.filter(n=>enabled.includes(n)&&locate(n));
 if(!allowed.length)return;
 return {name:'implement_parallel',label:'Parallel implementation',executionMode:'sequential',description:'Delegate up to 3 independent implementation tasks to enabled CLI workers, in parallel. In a Git project each worker gets its own worktree and branch from committed HEAD (uncommitted changes are NOT included); changes stay there, NOT merged: review them, then integrate what is right into the main checkout. In a folder without Git, give each task its own existing subfolder ("folder"): the worker edits that subfolder in place and nothing else, so folders must not overlap. Workers do not see this chat: make each task self-contained (goal, files, how to verify). A worker that reports "limited" hit its usage limit: reassign that task to another worker or do it yourself.',
 parameters:{type:'object',properties:{tasks:{type:'array',minItems:1,maxItems:3,items:{type:'object',properties:{agent:{type:'string',enum:allowed},task:{type:'string',minLength:1,maxLength:8000},folder:{type:'string',maxLength:300,description:'Project-relative subfolder the worker owns. Required when the project has no Git.'}},required:['agent','task'],additionalProperties:false}},minutes:{type:'integer',minimum:5,maximum:60,description:'Time limit per worker (default 20).'}},required:['tasks'],additionalProperties:false},
 async execute(id,{tasks,minutes=20},signal){
  if(!Array.isArray(tasks)||!tasks.length||tasks.length>3||tasks.some(t=>!allowed.includes(t.agent)||typeof t.task!=='string'||!t.task.trim()||t.task.length>8000))throw Error('Invalid assignments');
  const limit=Math.min(60,Math.max(5,Number(minutes)||20))*60000;
  const root=await gitRoot(cwd);
  let jobs=[],base=null,note='';
  if(root){
   base=await git(root,['rev-parse','--verify','HEAD']).catch(()=>{throw Error('This Git repository has no commit yet. Commit once so workers can branch from it.');});
   const dirty=(await git(root,['status','--porcelain','--untracked-files=no']).catch(()=>'')).split('\n').filter(Boolean).length;
   if(dirty)note=`${dirty} uncommitted change(s) in the main checkout are not in the worktrees; commit first if workers need them.`;
   await confirm('implement_parallel',{tasks,base,root},signal);
   // Sibling directory keeps worktrees on the original volume, including mounted Windows drives.
   const area=join(dirname(root),'.desktop-worktrees');await mkdir(area,{recursive:true,mode:0o700});
   for(const t of tasks){
    signal?.throwIfAborted();const slug=t.agent+'-'+randomUUID().slice(0,10),branch='workspace/'+slug,path=join(area,slug);
    await git(root,['worktree','add','-b',branch,path,base]);
    jobs.push({...t,branch,path});status({id,name:t.agent,status:'prepared',branch,path});
   }
  }else{
   // No Git: workers share the folder, each confined by instruction to a distinct existing subfolder.
   const top=await realpath(cwd);
   const dirs=await Promise.all(tasks.map(async t=>{
    if(!t.folder?.trim())throw Error('This project has no Git. Give every task its own existing subfolder ("folder"), or run git init and commit first.');
    const p=await realpath(resolve(top,t.folder.trim())).catch(()=>{throw Error('Subfolder not found: '+t.folder);});
    const rel=relative(top,p);if(!rel||rel.startsWith('..')||isAbsolute(rel))throw Error('Each folder must be a subfolder inside the project: '+t.folder);
    if(!(await stat(p)).isDirectory())throw Error('Not a folder: '+t.folder);return p;
   }));
   for(let i=0;i<dirs.length;i++)for(let j=0;j<dirs.length;j++)if(i!==j&&(dirs[i]===dirs[j]||dirs[i].startsWith(dirs[j]+sep)))throw Error('Task folders overlap: '+tasks[i].folder+' and '+tasks[j].folder);
   await confirm('implement_parallel',{tasks,root:top,inPlace:true},signal);
   jobs=tasks.map((t,i)=>({...t,path:dirs[i],branch:null}));
   for(const j of jobs)status({id,name:j.agent,status:'prepared',path:j.path});
  }
  const started=Date.now();
  const reports=await Promise.all(jobs.map(async j=>{
   const meta={id,name:j.agent,path:j.path,branch:j.branch};status({...meta,status:'running'});
   const scope=j.branch?'':'You own only this folder: '+j.path+'. Do not create or change files outside it.\n\n';
   let report,failed=false;
   try{report=await review(j.agent,scope+j.task,j.path,signal,limit,true);}catch(e){failed=true;report=e.message;}
   const files=j.branch?await git(j.path,['status','--short','--untracked-files=all']).catch(e=>'Status unavailable: '+e.message):(await touched(j.path,started-2000)).join('\n');
   const state=failed?(LIMITED.test(report)?'limited':'failed'):files?'changed':'no changes';status({...meta,status:state});
   return {...meta,status:state,files:files.slice(0,5000),report:report.slice(0,14000)};
  }));
  return {content:[{type:'text',text:JSON.stringify({base,merged:false,inPlace:!root,note:note||undefined,reports},null,2)}],details:{reports}};
 }};
}
