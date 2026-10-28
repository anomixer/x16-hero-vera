import fs from 'node:fs';
import assert from 'node:assert/strict';
import {convertZsmFile} from './zsm2vera.mjs';
for(const name of ['TITLE','HIGHSCORE','GAMEOVER','KILLED','LEVELCOMPLETE']) {
  const raw=fs.readFileSync(`assets/${name}.ZSM`);
  const {data,loopStreamOffset}=convertZsmFile(`assets/${name}.ZSM`);
  function frames(zsm) {
    const bytes=zsm?raw:data, regs=new Uint8Array(320), out=[];
    const loop=zsm?(raw[3]|raw[4]<<8|raw[5]<<16):loopStreamOffset;
    let p=zsm?16:0,pass=0,keys=[];
    while(p<bytes.length) {
      let b=bytes[p++];
      const write=(fm,r,v)=>{regs[(fm?64:0)+r]=v;if(fm&&r===8)keys.push(v);};
      if(zsm) {
        if(b<64)write(false,b,bytes[p++]);
        else if(b===64){const ext=bytes[p++];p+=ext&63;}
        else if(b<128){for(let n=b&63;n--;){const r=bytes[p++];write(true,r,bytes[p++]);}}
        else if(b===128){if(loop && pass++<1){p=loop;continue;}break;}
        else {for(let n=b&127;n--;){out.push({regs:Buffer.from(regs),keys});keys=[];}}
      } else {
        if(b<128){for(let n=b+1;n--;){out.push({regs:Buffer.from(regs),keys});keys=[];}}
        else if(b<192)write(false,b&63,bytes[p++]);
        else if(b<224){for(let n=(b&31)+1;n--;){const r=bytes[p++];write(true,r,bytes[p++]);}}
        else if(b===255){if(loop && pass++<1){p=loop;continue;}break;}
      }
    }
    return out;
  }
  const a=frames(true),b=frames(false);
  assert.equal(b.length,a.length,`${name} tick count`);
  for(let t=0;t<a.length;t++)assert.deepEqual(b[t],a[t],`${name} tick ${t}`);
  console.log(`${name}: ${a.length} ticks including loop, register images and FM key events match`);
}
