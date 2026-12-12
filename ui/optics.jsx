import {memo,useEffect,useRef,useState} from 'react';
import {ArrowRight,Check,CircleDot,GitBranch,Radio} from 'lucide-react';
import {api,number,pretty} from './components';

// Each strand is a closed section of the same rotating, twisted toroidal surface.
export const Filament=memo(function Filament({still,dark,workers,live}){
 const ref=useRef();
 useEffect(()=>{
  const canvas=ref.current,ctx=canvas.getContext('2d');if(!ctx)return;
  const reduced=still||matchMedia('(prefers-reduced-motion: reduce)').matches;
  const d=Math.min(2,devicePixelRatio);canvas.width=280*d;canvas.height=120*d;ctx.scale(d,d);ctx.translate(140,60);
  const glow=ctx.createRadialGradient(0,0,1,0,0,53);glow.addColorStop(0,dark?'#7fe8ff33':'#6d9afc21');glow.addColorStop(1,'transparent');
  const color=ctx.createLinearGradient(-59,-28,58,27);
  for(const [pos,col] of (dark?['#72e4ff','#7bf5e3','#b0b4ff','#e3a7ff','#ffdfa9']:['#0279c3','#018d88','#535ad3','#963fc3','#df6946']).entries())color.addColorStop(pos/4,col);
  const ring=Array.from({length:105},(_,j)=>{const u=j*Math.PI/52;return {x:Math.cos(u),y:Math.sin(u),c:Math.cos(3*u),s:Math.sin(3*u)};});
  let timer,frame;
  function draw(){
   if(!document.hidden){const t=reduced?1.18:performance.now()*.00042;
    ctx.clearRect(-140,-60,280,120);ctx.globalCompositeOperation='source-over';ctx.globalAlpha=1;ctx.fillStyle=glow;ctx.fillRect(-70,-60,140,120);
    ctx.globalCompositeOperation=dark?'lighter':'source-over';ctx.lineWidth=.72;ctx.strokeStyle=color;
    const twistCos=Math.cos(t*.68),twistSin=Math.sin(t*.68);
    for(let i=0;i<90;i++){
     const b=i*Math.PI/45,cos=Math.cos(b+t*.42),sin=Math.sin(b+t*.42);ctx.globalAlpha=.105+.185*(.5+.5*Math.sin(b+t*2));ctx.beginPath();
     const phase=t+cos*.5,pc=Math.cos(phase),ps=Math.sin(phase);
     for(let j=0;j<=104;j++){
      const p=ring[j],r=34+11*cos+6*(p.s*twistCos+p.c*twistSin),x=r*p.x,y=r*p.y,z=13*sin+14*(p.c*pc-p.s*ps),zoom=170/(170-z*.45-y*.38);
      ctx.lineTo((x*1.17+y*.12)*zoom,(y*.66+z*.66-x*.2)*zoom);
     }ctx.stroke();
    }
    for(let i=0;i<workers;i++){const angle=t+i*2.4;ctx.fillStyle=['#fea46c','#91b6ff','#80d9ff'][i%3];ctx.globalAlpha=.9;ctx.beginPath();ctx.arc(Math.cos(angle)*81,31*Math.sin(angle)-12*Math.cos(angle),2.6,0,Math.PI*2);ctx.fill();}
   }
   if(!reduced)timer=setTimeout(()=>frame=requestAnimationFrame(draw),live||document.hasFocus()?38:900);
  }draw();return()=>{clearTimeout(timer);cancelAnimationFrame(frame);};
 },[still,dark,workers,live]);
 return <canvas className="filament" ref={ref} aria-hidden="true"/>;
});
export function Time({start}){const [now,set]=useState(Date.now);useEffect(()=>{const t=setInterval(()=>set(Date.now()),1000);return()=>clearInterval(t);},[]);const s=Math.max(0,Math.round((now-start)/1000));return <time>{Math.floor(s/60)}:{String(s%60).padStart(2,'0')}</time>;}
export function RunPulse({job,model,open}){
 const records=job.steps.slice(-4);
 return <div className="runPulse"><div className="row" role="button" tabIndex={0} title="View live activity" onClick={open} onKeyDown={e => { if (e.key === 'Enter') open(); }}><Radio className="accent"/><strong className="ellipsis">{job.stream?'Writing':job.status}</strong><span className="grow"/><small className="ellipsis">{pretty(model).split(' · ')[0]}</small><Time start={job.started}/></div>
 {records.length>0&&<div className="steps">{records.map(s=><span className={s.error?'error':s.done?'done':'now'} key={s.id} title={s.hint}>{s.done?<Check/>:<CircleDot/>}{s.name}</span>)}<button onClick={open}>{job.steps.length} actions <ArrowRight/></button></div>}
 {Object.entries(job.reviews).map(([name,state])=><div key={name} className="workerLine"><i className={'vdot '+(name==='agy'?'gemini':name)}/>{name} · {state}</div>)}
 </div>;
}
export function Cache({totals}){
 const total=totals.input+totals.hit+totals.write;
 return <div className="cacheStats"><header>Prompt cache <b>{total?Math.round(100*totals.hit/total)+'% reused':'No data'}</b></header><div className="cacheTrack"><i style={{width:(total?100*totals.hit/total:0)+'%'}}/><i style={{width:(total?100*totals.write/total:0)+'%'}}/></div>
 <small>{number(totals.hit)} read · {number(totals.write)} written · {number(totals.input)} fresh</small><small>{number(totals.output)} generated · provider-reported tokens</small></div>;
}
export function WorktreeList({cwd,busy,chooseFolder}){
 const [trees,setTrees]=useState([]);
 useEffect(()=>{let valid=true;setTrees([]);api('worktrees',{cwd}).then(list=>{if(valid)setTrees(list);}).catch(()=>{});return()=>{valid=false;};},[cwd,busy]);
 if(!trees.length)return null;
 return <><div className="sectionLabel">Isolated branches</div>{trees.map(t=><button key={t.path} className="branchRow" title={t.path} onClick={()=>chooseFolder(t.path)}><GitBranch/><span className="grow ellipsis">{t.branch}<small>{t.files} pending changes</small></span><ArrowRight/></button>)}<p>Open a worktree to inspect its diff. The main checkout is unchanged.</p></>;
}
