// WebGL adapter only: the layout, text, particles, hit testing and animation are C++.
const canvas=document.querySelector("canvas"),error=document.querySelector("#error");
async function start(){
  const gl=canvas.getContext("webgl",{alpha:false,antialias:false});
  if(!gl)throw Error("WebGL is unavailable.");
  const response=await fetch("specimen.wasm");
  if(!response.ok)throw Error("Could not load specimen.wasm");
  const compiled=await WebAssembly.compile(await response.arrayBuffer());
  const clock={clock_time_get(){return 52},fd_fdstat_get(){return 8},fd_close(){return 8},fd_seek(){return 8},
               fd_write(){return 8},proc_exit(n){throw Error("WASI exit "+n)}};
  const {exports:e}=await WebAssembly.instantiate(compiled,{wasi_snapshot_preview1:clock});
  e._initialize();
  const fontResp=await fetch("Karla-Regular.ttf");
  if(!fontResp.ok)throw Error("Could not load the demo font.");
  const font=new Uint8Array(await fontResp.arrayBuffer()), p=e.allocate_font(font.length);
  new Uint8Array(e.memory.buffer,p,font.length).set(font);e.demo_init(p,font.length);
  const shader=(type,src)=>{const s=gl.createShader(type);gl.shaderSource(s,src);gl.compileShader(s);
    if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));return s;};
  const vs=shader(gl.VERTEX_SHADER,`attribute vec2 p,uv;attribute vec4 c;uniform vec2 size;varying vec2 t;varying vec4 color;void main(){t=uv;color=c;gl_Position=vec4(p.x*2./size.x-1.,1.-p.y*2./size.y,0.,1.);}`);
  const fs=shader(gl.FRAGMENT_SHADER,`precision mediump float;uniform sampler2D atlas;varying vec2 t;varying vec4 color;void main(){gl_FragColor=vec4(color.rgb,color.a*texture2D(atlas,t).a);}`);
  const program=gl.createProgram();gl.attachShader(program,vs);gl.attachShader(program,fs);gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));gl.useProgram(program);
  const texture=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,texture);gl.pixelStorei(gl.UNPACK_ALIGNMENT,1);
  const aw=e.atlas_width(),ah=e.atlas_height();gl.texImage2D(gl.TEXTURE_2D,0,gl.ALPHA,aw,ah,0,gl.ALPHA,gl.UNSIGNED_BYTE,new Uint8Array(e.memory.buffer,e.atlas_data(),aw*ah));
  for(const f of [gl.TEXTURE_MIN_FILTER,gl.TEXTURE_MAG_FILTER])gl.texParameteri(gl.TEXTURE_2D,f,gl.LINEAR);
  for(const w of [gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(gl.TEXTURE_2D,w,gl.CLAMP_TO_EDGE);
  const vb=gl.createBuffer(),ib=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,vb);gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,ib);
  for(const [name,n,type,norm,offset] of [["p",2,gl.FLOAT,false,0],["uv",2,gl.FLOAT,false,8],["c",4,gl.UNSIGNED_BYTE,true,16]]){
     const loc=gl.getAttribLocation(program,name);gl.enableVertexAttribArray(loc);gl.vertexAttribPointer(loc,n,type,norm,20,offset);}
  const size=gl.getUniformLocation(program,"size");gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);
  const pointer=(ev)=>{const r=canvas.getBoundingClientRect();e.pointer(ev.clientX-r.left,ev.clientY-r.top,(ev.buttons&1)?1:0);};
  canvas.onpointerdown=ev=>{canvas.focus();canvas.setPointerCapture(ev.pointerId);pointer(ev);};
  canvas.onpointermove=pointer;canvas.onpointerup=pointer;canvas.onpointercancel=()=>e.pointer(-10000,-10000,0);
  canvas.onpointerleave=ev=>{if(!ev.buttons)e.pointer(-10000,-10000,0);};
  const keyMap=["Tab","Enter"," ","Shift","ArrowLeft","ArrowRight","ArrowUp","ArrowDown"];
  function key(ev){const code=keyMap.indexOf(ev.key);if(code<0)return;ev.preventDefault();e.key(code,ev.type==="keydown"?1:0);}
  canvas.onkeydown=key;canvas.onkeyup=key;canvas.onfocus=()=>e.focus(1);canvas.onblur=()=>e.focus(0);canvas.focus();
  let last=performance.now();
  function render(t){const rect=canvas.getBoundingClientRect(),w=Math.max(1,Math.round(rect.width)),h=Math.max(1,Math.round(rect.height)),d=Math.min(devicePixelRatio||1,2);
    if(canvas.width!==Math.round(w*d)||canvas.height!==Math.round(h*d)){canvas.width=Math.round(w*d);canvas.height=Math.round(h*d);}
    gl.viewport(0,0,canvas.width,canvas.height);gl.uniform2f(size,w,h);gl.disable(gl.SCISSOR_TEST);gl.clearColor(.06,.08,.12,1);gl.clear(gl.COLOR_BUFFER_BIT);gl.enable(gl.SCISSOR_TEST);
    e.frame(w,h,Math.min(.10,Math.max(.001,(t-last)/1000)));last=t;
    for(let i=0;i<e.lists();++i){gl.bufferData(gl.ARRAY_BUFFER,new Uint8Array(e.memory.buffer,e.vtx(i),e.vtx_bytes(i)),gl.STREAM_DRAW);
      gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,new Uint8Array(e.memory.buffer,e.idx(i),e.idx_bytes(i)),gl.STREAM_DRAW);
      for(let j=0;j<e.cmds(i);++j){const l=Math.max(0,Math.floor(e.clip(i,j,0)*d)),b=Math.max(0,Math.floor(canvas.height-e.clip(i,j,3)*d));
        const r=Math.min(canvas.width,Math.ceil(e.clip(i,j,2)*d)),a=Math.min(canvas.height,Math.ceil(canvas.height-e.clip(i,j,1)*d));
        if(r<=l||a<=b)continue;gl.scissor(l,b,r-l,a-b);gl.drawElements(gl.TRIANGLES,e.count(i,j),gl.UNSIGNED_SHORT,e.idx_offset(i,j));}}
    canvas.dataset.phase=["hidden","revealing","revealed"][e.state()];
    canvas.dataset.spoilerBounds=[0,1,2,3].map(i=>e.bound(i)).join(",");
    requestAnimationFrame(render);}
  error.remove();requestAnimationFrame(render);
}
start().catch(err=>{error.textContent=String(err);console.error(err);});
