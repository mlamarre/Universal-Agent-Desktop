import {useEffect,useRef,useState} from 'react';
import {api} from './components';
// Chat events are scoped to a request, not the visible thread. The SDK's persistent
// session ID may not exist until the first response; runId exists before launch.
export function useJobs({setCurrent,putCard,toastMsg,setError,notify,draftId,backend,persist}){
 const jobs=useRef(new Map()),view=useRef(null),frame=useRef(0);
 const [,redraw]=useState(0);const refresh=()=>redraw(v=>v+1);
 const active=jobs.current.get(view.current);
 function paint(){if(!frame.current)frame.current=requestAnimationFrame(()=>{frame.current=0;refresh();});}
 useEffect(()=>window.desktop.listen(({event,data,runId})=>{
  const j=jobs.current.get(runId);if(!j)return;
  switch(event){
   case 'start':j.session=data.id;j.status='Thinking…';j.snapshot={...j.snapshot,recalled:data.recalled};break;
   case 'message':if(data.role==='assistant'){j.stream='';j.snapshot={...j.snapshot,rows:j.snapshot.rows.filter(r=>!r.live)};}if(data.role==='toolResult'){const step=j.steps.find(s=>s.id===data.call);if(step)step.error=data.failed;}j.snapshot={...j.snapshot,rows:[...j.snapshot.rows,data]};break;
   case 'delta':j.stream+=data;j.status='Responding…';break;
   case 'cliResult':{const step=j.steps.find(s=>s.id===data.call);if(step)step.error=data.failed;j.snapshot={...j.snapshot,rows:[...j.snapshot.rows,data]};break;}
   // CLI turns stream text and tools in one run: park the text said so far above the tool, as in a chat.
   case 'tool':if(data.cli||j.stream.trim()){j.snapshot={...j.snapshot,rows:[...j.snapshot.rows,{role:'assistant',id:'live:'+data.id,body:j.stream.trim(),live:true,calls:data.cli?[data]:[]}]};j.stream='';}j.steps.push(data);j.tools=[...j.tools,data.id];j.status='Running '+data.name+'…';break;
   case 'toolEnd':{const step=j.steps.find(s=>s.id===data);if(step)step.done=true;j.tools=j.tools.filter(id=>id!==data);j.status=j.tools.length?'Running tools…':'Thinking…';break;}
   case 'review':j.reviews={...j.reviews,[data.name]:data.status};break;
   case 'status':j.status=data;break;
   default:return;
  }
  if(view.current===runId||event!=='delta')paint();
 }),[]);
 function focus(job){view.current=job?.runId||null;refresh();}
 function lookup(id){return id&&[...jobs.current.values()].find(j=>j.session===id||j.runId===id);}
 function enqueue(prompt,opts){if(active&&!active.queue){active.queue={prompt,opts};refresh();}}
 function clearQueue(){if(active)active.queue=null;refresh();}
 // background: run without taking over the view (supergoal rounds). Resolves to how the run ended.
 async function launch(snapshot,opts,restore,{background=false,tag=null}={}){
  if(jobs.current.size>=4||lookup(opts.id)){if(!background)toastMsg('Up to four independent sessions can run at once.');restore?.();return {busy:true};}
  const runId=crypto.randomUUID();
  const j={runId,steps:[],session:opts.id,opts,snapshot:{...snapshot,title:opts.id?snapshot.title:opts.prompt.slice(0,90)},stream:'',status:opts.compact?'Compacting…':'Starting…',tools:[],reviews:{},started:Date.now()};
  j.tag=tag;jobs.current.set(runId,j);if(background)refresh();else focus(j);let error=null;
  try{
   while(true){
    const result=await api('run',{...j.opts,runId});
    j.snapshot=result;j.stream='';j.session=result.id;putCard(result);
    if(result.memoryError)toastMsg('Memory: '+result.memoryError);
    if(view.current===runId){draftId.current=`draft:${backend}:${result.id}`;setCurrent(result);j.snapshot=result;}
    if(result.rows.at(-1)?.error)j.failed=true;
    if(!j.queue||j.cancelled||result.rows.at(-1)?.error)break;
    j.opts={...j.queue.opts,id:result.id,prompt:j.queue.prompt,images:[],compact:false};j.queue=null;
    j.started=Date.now();j.steps=[];j.reviews={};j.nextModel=null;j.status='Starting follow-up…';paint();
   }
   if(!j.cancelled&&notify&&!tag)api('notify');
   if(view.current!==runId&&!tag)toastMsg((j.cancelled?'Stopped · ':j.failed?'Failed · ':'Finished · ')+j.snapshot.title.slice(0,50));
  }catch(e){error=e.message;
   if(view.current===runId){setError(e.message);if(j.opts===opts)restore?.();}
   else {if(!opts.compact&&!tag)persist(`draft:${backend}:${j.opts.id||opts.cwd}`,j.opts.prompt);toastMsg(j.snapshot.title.slice(0,30)+': '+e.message);}
  }finally{
   if(j.queue)persist(`draft:${backend}:${j.session||opts.cwd}`,j.queue.prompt);
   jobs.current.delete(runId);if(view.current===runId)view.current=null;refresh();
  }
  return {snapshot:j.snapshot,cancelled:!!j.cancelled,failed:!!j.failed,error};
 }
 function stop(j=active){if(!j)return;j.cancelled=true;j.status='Stopping…';refresh();api('stop',{runId:j.runId}).catch(e=>toastMsg(e.message));}
 return {all:[...jobs.current.values()],focus,lookup,launch,active,enqueue,clearQueue,stop};
}
