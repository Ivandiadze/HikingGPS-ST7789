// Run with Node after export_test. Exercise the shipped JavaScript offline.
import { readFileSync } from 'node:fs';
import { strict as assert } from 'node:assert';
import { runInNewContext } from 'node:vm';
const html = readFileSync('web/index.html','utf8');
const code = html.split('<script>')[1].split('</script>')[0];
const data = JSON.parse(readFileSync('.pio/test.json'));
for (const track of [data, {...data,points:[data.points[0]]}, null]) {
  const elements = {};
  let strokes=0;
  const canvas = {
    scale(){}, fillText(){}, moveTo(){}, stroke(){strokes++}, beginPath(){},
    arc(){}, fill(){}, fillRect(){},
    lineTo(x,y){assert(Number.isFinite(x) && Number.isFinite(y))}
  };
  const doc = {getElementById(id){
    assert(html.includes('id="'+id+'"'));
    return elements[id] ??= {clientWidth:320,clientHeight:100,getContext:()=>canvas};
  }};
  const fetch = async path=>{
    if(path==='/disconnect')return {ok:true};
    assert.equal(path,'/track.json');
    return {ok:!!track,status:track?200:404,json:async()=>track};
  };
  runInNewContext(code,{document:doc,window:{addEventListener(){}},devicePixelRatio:3,fetch,URLSearchParams});
  await new Promise(resolve=>setImmediate(resolve));
  if(track){
    assert.equal(elements.download.download,track.name+'.gpx');
    assert.equal(elements.plot.hidden,track.points.length===1);
    assert.equal(strokes,track.points.length===1?1:2);
  }else assert.match(elements.message.textContent,/No track/);
  await elements.stop.onclick();
  assert.equal(elements.state.textContent,'Offline');
}
console.log('Portal JS passed: full track, missing elevation, empty storage, disconnect');
