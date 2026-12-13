// Optical bench light engine. See docs/DESIGN.md §2.
// The DOM layout is the scene: every element with data-glass="<height>" is a glass slab standing on
// the bench at that height (CSS px). Two passes share the same lamp:
//   bench  (behind the DOM): refracted silk, contact-hardening soft shadows of the real panels,
//          dispersive caustics from light that passed through them, analytic volumetric haze.
//   glints (over the DOM, screen-blended): Fresnel bevel highlights with chromatic fringes on panel edges.
// Cost control: adaptive resolution, 40 fps cap focused / 8 fps unfocused / 0 hidden, one still
// frame for reduced motion, panel rects re-read every few frames only.

const MAX = 12;
const VERT = `#version 300 es
in vec2 v;void main(){gl_Position=vec4(v,0.,1.);}`;

const COMMON = `#version 300 es
precision highp float;
uniform vec2 R;uniform float S;uniform float T;uniform vec3 L;uniform vec3 LC;uniform float E;uniform float D;
uniform int N;uniform vec4 B[${MAX}];uniform vec2 P[${MAX}];
out vec4 o;
float rr(vec2 p,vec2 b,float r){r=min(r,min(b.x,b.y));vec2 q=abs(p)-b+r;return length(max(q,0.))+min(max(q.x,q.y),0.)-r;}
float hash(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float vnoise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);}
vec2 px(){return vec2(gl_FragCoord.x,R.y-gl_FragCoord.y)/S;}
`;

const BENCH = `${COMMON}
// Caustic brightness of light refracted by a gently wavy glass surface: 1/|det(I + kH)|,
// H = Hessian of the surface height. Slightly different k per channel = dispersion.
vec3 caustic(vec2 q,float t,float k){
  vec2 w0=vec2(1.3,.4),w1=vec2(-.5,1.1),w2=vec2(.8,-1.2),w3=vec2(-1.4,-.7);
  float a0=sin(dot(w0,q)+t*.9),a1=sin(dot(w1,q)-t*.7+1.3),a2=sin(dot(w2,q)+t*.5+2.1),a3=sin(dot(w3,q)-t*1.1+.4);
  mat2 H=-.34*(a0*outerProduct(w0,w0)+a1*outerProduct(w1,w1)+a2*outerProduct(w2,w2)+a3*outerProduct(w3,w3));
  vec3 c;
  for(int i=0;i<3;i++){mat2 J=mat2(1.)+k*(1.+.07*float(i-1))*H;c[i]=1./max(abs(determinant(J)),.08);}
  return clamp((c-1.)*.085,0.,1.6);
}
// A ruled surface folded back on itself. Use the cross-section derivative to
// filter its fine fibres at adaptive resolution instead of sampling a noise texture.
vec3 silk(vec2 uv,float t,float phase,vec3 ink,vec3 highlight){
 float x=uv.x,y=uv.y;
 float centre=.28+.13*sin(5.4*x+t*.31+phase)+.095*sin(8.8*x-t*.21+phase*.61);
 float width=.11*sin(7.3*x+phase+t*.35)+.063*sin(13.*x-t*.2+phase);
 float f=(y-centre)/sqrt(width*width+.00055);
 float ax=abs(f),edge=abs(f-.81);
 float v=smoothstep(0.,1.,1.-ax);
 float contour=exp(-edge*31.)+.28*exp(-abs(f+.88)*46.);
 float q=128.*f+9.*sin(5.*f+5.*x+phase)+x*30.;
 float fibre=(.5+.5*cos(q))*(1.-smoothstep(.4,3.,fwidth(q)));
 float gleam=pow(max(0.,sin(7.5*x+t*.32+phase)),4.);
 vec3 col=mix(ink,highlight,clamp(.46+.44*f+.33*gleam,0.,1.));
 return col*((v*(.22+.13*fibre)+.065*exp(-f*f*.48))*(.68+.62*gleam)+(.06+.26*gleam)*contour+(.11+.22*gleam)*exp(-edge*6.));
}
void main(){
  vec2 p=px();
  float t=T*.65;
  vec3 trans=vec3(1.),caus=vec3(0.);
  float under=0.;
  vec3 glassT=mix(vec3(.80,.82,.87),vec3(.50,.54,.64),D);
  for(int i=0;i<${MAX};i++){
    if(i>=N)break;
    vec2 c=B[i].xy,b=B[i].zw;float r=P[i].x,h=P[i].y;
    if(rr(p-c,b,r)<0.)under=max(under,h);
    float s=h/max(L.z,h+1.);
    vec2 q=p+(L.xy-p)*s;                       // where the ray to the lamp crosses the slab's top
    float d=rr(q-c,b,r);
    float w=6.+.45*h+30.*h/max(L.z-h,12.);     // soft, contact-hardening penumbra (taller slabs blur more)
    float occ=1.-smoothstep(-w,w,d);
    if(occ<.002)continue;
    trans*=mix(vec3(1.),glassT,occ);
    caus+=occ*caustic((q-c)/70.+float(i)*3.7,t,.62+.3*E)*(1.-smoothstep(-26.,0.,d));
  }
  vec2 uv=p*S/R;vec2 focus=L.xy*S/R;
  vec2 a=uv+vec2(.026,.039)*(focus-.5);
  vec3 lamp=LC/(1.+LC);
  float d=length(p-L.xy)/max(L.z,.01);
  float fade=1./(1.+d*d*2.7);
  float glow=exp(-pow(length((uv-vec2(.62,.22))*vec2(2.2,3.5)),2.));
  vec3 haze=vec3(.083,.070,.19)*glow+vec3(.04,.09,.115)*exp(-4.*length(uv-vec2(.09,.6)));
  vec3 ribbons=silk(a,t,0.,vec3(.075,.34,.61),vec3(.65,.92,1.))
    +silk(a+vec2(0.,.06),t,1.35,vec3(.27,.13,.59),vec3(.72,.39,.96))
    +silk(vec2(1.-a.x,a.y+.04),t,3.75,vec3(.2,.22,.49),mix(vec3(.24,.56,.84),lamp,.64));
  float margins=smoothstep(.07,.35,abs(uv.x-.59));
  vec3 soft=(.27+.64*margins)*ribbons*(1.-.32*E);
  vec3 colour=vec3(.032,.046,.085)+haze+soft+lamp*fade*(.094+.055*E);
  vec3 sky=vec3(.948,.962,.992)-haze*.44-soft.bgr*vec3(.34,.23,.16)+lamp*fade*.028;
  vec3 col=mix(sky,colour,D);
  col*=mix(vec3(1.),trans,mix(.2,.33,D));     // lighter shadows on the pale sky
  col+=caus*fade*lamp*.076;
  // Scattered points on a second depth plane, gently parallaxed.
  vec2 z=(p-L.xy*.021)/47.;vec2 cell=floor(z);float star=hash(cell);
  float r=length(fract(z)-.21-.58*vec2(star,hash(cell+7.)));
  col+=D*smoothstep(.69,1.,star)*exp(-r*r*730.)*(.17+.11*sin(t*1.1+star*47.));
  col+=(hash(gl_FragCoord.xy)-.5)/145.;
  o=vec4(col,1.);
}`;

const GLINTS = `${COMMON}
void main(){
  vec2 p=px();
  vec3 col=vec3(0.);
  for(int i=0;i<${MAX};i++){
    if(i>=N)break;
    vec2 c=B[i].xy,b=B[i].zw;float r=P[i].x,h=P[i].y;
    float d=rr(p-c,b,r);
    const float bw=2.8;
    if(d>1.6||d<-bw-1.2)continue;
    vec2 e=vec2(.6,0.);
    vec2 g=normalize(vec2(rr(p+e.xy-c,b,r)-rr(p-e.xy-c,b,r),rr(p+e.yx-c,b,r)-rr(p-e.yx-c,b,r))+1e-5);
    float u=clamp(-d/bw,0.,1.);
    float ang=mix(1.3,.05,u);
    vec3 pos=vec3(p,h),ld=normalize(L-pos),hv=normalize(ld+vec3(0,0,1));
    vec3 sp;
    for(int k=0;k<3;k++){float a=ang+float(k-1)*.085;vec3 nk=vec3(g*sin(a),cos(a));sp[k]=pow(max(dot(nk,hv),0.),120.);}
    float fres=.04+.96*pow(1.-cos(ang),5.);
    float mask=smoothstep(1.6,-.2,d)*smoothstep(-bw-1.2,-bw+.3,d);
    float att=1./(1.+dot(L.xy-p,L.xy-p)/(L.z*L.z*2.5));
    col+=LC*sp*(.9+2.6*fres)*mask*att*mix(.35,.85,D);
    float facing=max(dot(g,normalize(L.xy-p)),0.);
    col+=LC*facing*att*smoothstep(1.1,0.,abs(d+.45))*mix(.04,.12,D);
  }
  o=vec4(col,1.);
}`;

function kelvin(k) {
  const t = k / 100;
  const r = t <= 66 ? 255 : 329.698727446 * Math.pow(t - 60, -0.1332047592);
  const g = t <= 66 ? 99.4708025861 * Math.log(t) - 161.1195681661 : 288.1221695283 * Math.pow(t - 60, -0.0755148492);
  const b = t >= 66 ? 255 : t <= 19 ? 0 : 138.5177312231 * Math.log(t - 10) - 305.0447927307;
  return [r, g, b].map((v) => Math.min(255, Math.max(0, v)) / 255);
}
export const sources = {
  claude:{k:3100,tint:[1,.63,.51],mix:.73},
  gemini:{k:7200,tint:[.63,.58,1],mix:.8},
  gpt:{k:6800,tint:[.37,.96,.87],mix:.88},
  local:{k:8000,tint:[.39,.78,1],mix:.9},
  none:{k:7400,tint:[.55,.71,1],mix:.88},
};
export function lampColor(source = "none") {
  const s = sources[source] || sources.none;
  const c = kelvin(s.k);
  return c.map((v, i) => v * (1 - s.mix) + s.tint[i] * s.mix);
}

function program(gl, frag) {
  const shader = (type, src) => {
    const s = gl.createShader(type);
    gl.shaderSource(s, src);
    gl.compileShader(s);
    if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(s));
    return s;
  };
  const prog = gl.createProgram();
  gl.attachShader(prog, shader(gl.VERTEX_SHADER, VERT));
  gl.attachShader(prog, shader(gl.FRAGMENT_SHADER, frag));
  gl.linkProgram(prog);
  if (!gl.getProgramParameter(prog, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(prog));
  gl.useProgram(prog);
  const buf = gl.createBuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER, buf);
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW);
  const loc = gl.getAttribLocation(prog, "v");
  gl.enableVertexAttribArray(loc);
  gl.vertexAttribPointer(loc, 2, gl.FLOAT, false, 0, 0);
  const U = {};
  for (const n of ["R", "S", "T", "L", "LC", "E", "D", "N", "B", "P"]) U[n] = gl.getUniformLocation(prog, n);
  return U;
}
function context(canvas, frag) {
  const gl = canvas?.getContext("webgl2", { antialias: false, alpha: false, depth: false, stencil: false, powerPreference: "low-power" });
  if (!gl) return null;
  try {
    return { gl, U: program(gl, frag), canvas };
  } catch (e) {
    console.warn("Lighting pass disabled:", e.message);
    return null;
  }
}

export function startLight(benchCanvas, glintCanvas, { onLight } = {}) {
  const bench = context(benchCanvas, BENCH);
  if (!bench) return null;
  const glints = context(glintCanvas, GLINTS);
  const state = {
    scale: 0.42,
    energy: 0,
    target: 0,
    hibernating: false,
    flash: 0,
    dark: 1,
    still: false,
    live: false,
    color: lampColor("none"),
    lamp: [innerWidth * 0.62, innerHeight * 0.3, 400],
    pointer: null,
  };
  const rects = new Float32Array(MAX * 4),
    props = new Float32Array(MAX * 2),
    gaps = new Float32Array(64);
  let count = 0,
    frame = 0, timer = 0,
    last = 0,
    rafLast = 0,
    gapCount = 0,
    cooldown = 0,
    n = 0,
    drawn = false,
    lastMove = -1e9,
    sent = "";
  const start = performance.now();

  function measure() {
    let i = 0;
    for (const el of document.querySelectorAll("[data-glass]")) {
      if (i >= MAX) break;
      const r = el.getBoundingClientRect();
      if (r.width < 8 || r.height < 8 || r.bottom < 0 || r.top > innerHeight) continue;
      const radius = parseFloat(getComputedStyle(el).borderTopLeftRadius) || 0;
      rects.set([r.left + r.width / 2, r.top + r.height / 2, r.width / 2, r.height / 2], i * 4);
      props.set([radius, Number(el.dataset.glass) || 40], i * 2);
      i++;
    }
    count = i;
  }
  function target(t) {
    const now = performance.now();
    if (!state.still && state.pointer && now - lastMove < 3500) return state.pointer;
    const busy = state.target > 0.5 && [...document.querySelectorAll("[data-lamp='work']")].pop();
    const rest = busy || document.querySelector("[data-lamp='rest']");
    const r = rest?.getBoundingClientRect();
    // At rest the lamp hangs up and to the right of the composer, clear of the text it lights.
    const x = r ? r.left + r.width * (busy ? 0.5 : 0.68) : innerWidth * 0.6;
    const y = r ? r.top - (busy ? 40 : 170) : innerHeight * 0.3;
    const sway = r ? Math.sin(t * 0.21) * r.width * 0.28 : Math.sin(t * 0.21) * innerWidth * 0.15;
    return [x + sway, y + Math.cos(t * 0.17) * 26];
  }
  function size(ctx, scale) {
    const w = Math.max(64, Math.round(innerWidth * scale)),
      h = Math.max(64, Math.round(innerHeight * scale));
    if (ctx.canvas.width !== w || ctx.canvas.height !== h) {
      ctx.canvas.width = w;
      ctx.canvas.height = h;
    }
    return w / innerWidth;
  }
  function draw(ctx, scale, t) {
    const { gl, U } = ctx;
    const s = size(ctx, scale);
    gl.viewport(0, 0, ctx.canvas.width, ctx.canvas.height);
    gl.uniform2f(U.R, ctx.canvas.width, ctx.canvas.height);
    gl.uniform1f(U.S, s);
    gl.uniform1f(U.T, t);
    gl.uniform3f(U.L, ...state.lamp);
    const boost = (state.dark ? 3.4 : 1.35) * (1 + 0.55 * state.energy + 0.9 * state.flash);
    gl.uniform3f(U.LC, ...state.color.map((c) => Math.pow(c, 2.2) * boost));
    gl.uniform1f(U.E, Math.min(1, state.energy + state.flash));
    gl.uniform1f(U.D, state.dark);
    gl.uniform1i(U.N, count);
    gl.uniform4fv(U.B, rects);
    gl.uniform2fv(U.P, props);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
  function tick(now) {
    frame = 0;
    if (document.hidden || state.hibernating) return;
    const moving = now - lastMove < 950 || state.flash > 0.03;
    const raw = rafLast ? now - rafLast : 16.7;
    rafLast = now;
    // "Keep animating in the background" (Settings → Appearance) treats a blurred window as focused.
    const focused = state.live || document.hasFocus();
    // Resolution follows frame delivery, not our own pacing: rAF keeps firing every display frame,
    // so intervals stretching past the display's refresh mean frames are being dropped.
    // Judged on a window of 64 intervals against their median, so the jitter of 144–240 Hz displays
    // does not read as dropped frames; a median under ~45 fps counts as overloaded on any display.
    const interactive = focused && !state.still && moving;
    if (interactive) frame = requestAnimationFrame(tick);
    else timer = setTimeout(schedule, state.still || !focused ? 1500 : state.energy > .1 ? 65 : 115);
    if (interactive && raw < 60) {
      gaps[gapCount++ % gaps.length] = raw;
      if (gapCount >= gaps.length && gapCount % 32 === 0 && now > cooldown) {
        const sorted = Array.from(gaps).sort((a, b) => a - b);
        const median = sorted[gaps.length >> 1];
        const dropped = sorted.filter((x) => x > median * 1.7).length / gaps.length;
        if ((dropped > 0.12 || median > 22) && state.scale > 0.2) {
          state.scale = Math.max(0.2, state.scale * 0.85);
          cooldown = now + 1500;
        } else if (dropped < 0.03 && median < 22 && state.scale < 0.6) {
          state.scale = Math.min(0.6, state.scale * 1.06);
          cooldown = now + 2500;
        }
      }
    }
    // Preserve full-resolution lighting on interaction; don't poll at display Hz while idle.
    if (interactive && drawn && now - last < 19) return;
    const dt = Math.min(120, now - last || 25);
    last = now;
    drawn = true;
    const t = state.still ? 0 : (now - start) / 1000;
    if(n++%4===0||state.still||!focused)measure();
    const [gx, gy] = target(t);
    const k = state.still ? 1 : 1 - Math.exp(-dt / (state.pointer && now - lastMove < 3500 ? 160 : 900));
    if(!window.getSelection()?.toString()){state.lamp[0]+=(gx-state.lamp[0])*k;state.lamp[1]+=(gy-state.lamp[1])*k;}
    state.lamp[2] = state.dark ? 380 + Math.sin(t * 0.3) * 40 - 60 * state.energy : 760;
    state.energy += (state.target - state.energy) * (1 - Math.exp(-dt / 700));
    state.flash *= Math.exp(-dt / 260);
    // CSS lighting vars repaint every glass panel, so they move in ~1% steps, not every frame.
    if (n % 3 === 0 || state.still) {
      const key = `${(state.lamp[0] / innerWidth).toFixed(2)} ${(state.lamp[1] / innerHeight).toFixed(2)} ${(Math.round(state.energy * 20) / 20).toFixed(2)}`;
      if (key !== sent) {
        sent = key;
        onLight?.(state.lamp[0] / innerWidth, state.lamp[1] / innerHeight, state.energy);
      }
    }
    draw(bench, devicePixelRatio * state.scale, t);
    if(glints)draw(glints,Math.min(devicePixelRatio,1.45)*.85,t);
  }
  function schedule() {
    clearTimeout(timer);
    if (!frame && !document.hidden && !state.hibernating) frame = requestAnimationFrame(tick);
  }
  const move = (e) => {
    state.pointer = [e.clientX, e.clientY];
    lastMove = performance.now();
    if (!state.still && (state.live || document.hasFocus())) schedule();
  };
  const wake = () => {
    drawn = false;
    last = 0;
    schedule();
  };
  addEventListener("pointermove", move, { passive: true });
  addEventListener("resize", wake);
  document.addEventListener('visibilitychange', wake);
  addEventListener('focus', wake);
  schedule();
  return {
    set({ energy, dark, still, source, flash, live, hibernating }) {
      if (live !== undefined) state.live = !!live;
      if (energy !== undefined) state.target = energy;
      if (dark !== undefined) state.dark = dark ? 1 : 0;
      if (still !== undefined) state.still = still;
      if (source !== undefined) state.color = lampColor(source);
      if (flash) state.flash = 1;
      if (hibernating !== undefined) state.hibernating = !!hibernating;
      if (state.hibernating) {
        clearTimeout(timer);
        cancelAnimationFrame(frame);
        frame = 0;
        return;
      }
      wake();
    },
    refresh: wake,
    stop() {
      clearTimeout(timer);
      cancelAnimationFrame(frame);
      document.removeEventListener('visibilitychange', wake);
      removeEventListener('focus', wake);
      removeEventListener("pointermove", move);
      removeEventListener("resize", wake);
      for (const c of [bench, glints]) c?.gl.getExtension("WEBGL_lose_context")?.loseContext();
    },
  };
}
