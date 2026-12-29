const fs=require('fs'), path=require('path'), {MeshoptDecoder: decoder}=require('meshoptimizer');
const folder=path.resolve(__dirname,'../../Art/Library');
async function convert(){
 await decoder.ready;
 for(const f of fs.readdirSync(folder).filter(n=>n.endsWith('.glb'))){
  const data=fs.readFileSync(path.join(folder,f)),len=data.readUInt32LE(12);
  const model=JSON.parse(data.subarray(20,20+len)),buf=data.subarray(28+len);
  const views=model.bufferViews.map(v=>{
   const ex=v.extensions.EXT_meshopt_compression;
   const out=new Uint8Array(v.byteLength);
   decoder.decodeGltfBuffer(out,ex.count,ex.byteStride,buf.subarray(ex.byteOffset||0,(ex.byteOffset||0)+ex.byteLength),ex.mode,ex.filter);
   return out;
  });
  function read(i){
   const a=model.accessors[i],n={SCALAR:1,VEC3:3,VEC4:4}[a.type];
   if(!n||a.componentType!==5126)throw Error(JSON.stringify(a));
   const array=new Float32Array(views[a.bufferView].buffer,a.byteOffset||0,n*a.count);
   return n===1?[...array]:Array.from({length:a.count},(_,j)=>[...array.subarray(j*n,j*n+n)]);
  }
  let anim=model.animations[0],tracks=[];
  for(let {sampler,target} of anim.channels){
   let a=anim.samplers[sampler];tracks.push([target.node,target.path,read(a.input),read(a.output)]);
  }
  console.log(f,Math.max(...tracks.map(x=>x[2].at(-1))).toFixed(3),model.nodes.length);
  fs.writeFileSync(path.join(folder,f.replace('.glb','.json')),JSON.stringify({nodes:model.nodes,tracks}));
 }
}
convert().catch(e=>{console.error(e);process.exitCode=1});
