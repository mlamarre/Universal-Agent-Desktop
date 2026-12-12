// Static Model2Vec vectors: offline WordPiece tokenization + normalized mean pooling.
import { readFileSync, mkdirSync, writeFileSync, renameSync, rmSync } from 'node:fs';
import { createHash, randomUUID } from 'node:crypto';
import { join } from 'node:path';
let weights,vocab;
function load(){
 if(weights)return;
 const bin=readFileSync(new URL('../assets/model.safetensors',import.meta.url));
 const offset=8+Number(bin.readBigUInt64LE());
 const meta=JSON.parse(bin.toString('utf8',8,offset));
 const tokens=JSON.parse(readFileSync(new URL('../assets/tokenizer.json',import.meta.url),'utf8')).model.vocab;
 if(meta.embeddings.dtype!=='F32'||meta.embeddings.shape.join()!=='29528,256'||bin.length-offset!==29528*256*4)throw Error('Invalid embedding model');
 vocab=new Map(Object.entries(tokens));weights=new Float32Array(bin.buffer,bin.byteOffset+offset,29528*256);
}
export function embed(text){
 load();const vec=new Float32Array(256);
 const words=text.slice(0,6000).normalize('NFD').replace(/\p{M}/gu,'').toLowerCase().match(/[\p{L}\p{N}]+|[^\s\p{L}\p{N}]/gu)||[];
 for(const word of words.slice(0,512)){
  if(word.length>80)continue;
  let start=0;
  while(start<word.length){let end=word.length,id;
   while(end>start){id=vocab.get((start?'##':'')+word.slice(start,end));if(id!==undefined)break;end--;}
   if(id===undefined)break;
   for(let i=0;i<256;i++)vec[i]+=weights[id*256+i];start=end;
  }
 }
 const norm=Math.hypot(...vec)||1;return vec.map(x=>x/norm);
}
export const similarity=(a,b)=>a.reduce((v,x,i)=>v+x*b[i],0);
// Do not ingest attachments, tool logs, or obvious credentials into cross-session memory.
function excerpt(raw,limit){
 const clean=raw.split(/--- Attached file:|--- Sunflower|```/)[0].replace(/\s+/g,' ').trim();
 if(/(?:authorization:|Bearer\s+\S+|\b(?:password|secret|token|api.?key|mot de passe)\s*[:=]|-----BEGIN|\b(?:sk-|ghp_|AIza|ya29\.)[\w-]{10}|https?:\/\/[^\s]+\?[^\s]*code=)/i.test(raw))return '';
 return clean.slice(0,limit);
}
const hash=x=>createHash('sha256').update(x).digest('hex');
export function memoryStore(root){
 const file=cwd=>join(root,hash(cwd)+'.json');
 function read(cwd){try{return JSON.parse(readFileSync(file(cwd),'utf8'));}catch(e){if(e.code==='ENOENT')return [];throw e;}}
 function store(cwd,items){mkdirSync(root,{recursive:true,mode:0o700});const tmp=file(cwd)+randomUUID();writeFileSync(tmp,JSON.stringify(items),{mode:0o600});renameSync(tmp,file(cwd));}
 function capture(cwd,session,question,answer){
  if(/--- Sunflower|--- Connected source|--- Attached file:|(?:do not|don['’]t|never) (?:memorize|remember|save|store)|ne (?:retiens|mémorise) pas/i.test(question))return;
  const q=excerpt(question,340),a=excerpt(answer,850);if(!q||!a||a.length<12)return;
  const body=`${q}\n${a}`,id=hash(body);const items=read(cwd);if(items.some(m=>m.id===id))return;
  const vector=Buffer.from(embed(body).buffer).toString('base64');
  store(cwd,[{id,session,body,vector,time:Date.now()},...items].slice(0,320));
 }
 function search(cwd,prompt,skipSession){
  const items=read(cwd);if(!items.length)return [];
  const query=embed(prompt),needle=prompt.toLowerCase();
  return items.filter(m=>m.session!==skipSession).map(({vector,...m})=>{
   const data=Buffer.from(vector,'base64');const v=new Float32Array(data.buffer,data.byteOffset,256);
   const score=similarity(query,v);return {...m,score,exact:m.body.toLowerCase().includes(needle)};
  }).filter(m=>m.score>.24||m.exact).sort((a,b)=>Number(b.exact)-Number(a.exact)||b.score-a.score);
 }
 function recall(cwd,session,prompt){
  const question=prompt.split(/--- Attached file:|--- Sunflower|--- Connected source/)[0].trim();
  if(question.length<6)return [];
  return search(cwd,question,session).filter(m=>m.score>.36||m.exact).slice(0,4);
 }
 return {capture,recall,search,list:cwd=>read(cwd).map(({vector,...m})=>m),forget(cwd,id){if(id==='all')rmSync(file(cwd),{force:true});else store(cwd,read(cwd).filter(m=>m.id!==id));}};
}
