"""Build a self-contained comparison page outside PlatformIO's data directory."""
import sys,json,base64,csv
from pathlib import Path
root=Path(sys.argv[1])
def uri(p):return 'data:image/png;base64,'+base64.b64encode(p.read_bytes()).decode()
refs=list(json.loads((root/'layout.json').read_text('utf8'))['screens'].values())
stats=list(csv.DictReader(open('docs/comparison.csv')))
rows=[]
for i,p in enumerate(sorted(Path('docs/screens').glob('*.png'))):
    title=refs[i]['title_ru'] if i<56 else ['Длинные значения','Напряжение батареи','Расстояние в метрах'][i-56]
    rows.append([f'{i+1:02}  {title}',uri(p),uri(root/'screens'/p.name) if i<56 else '',stats[i]['different_pixels'] if i<56 else ''])
html="""<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>HikingGPS · ST7789</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;background:#eef0ef;color:#142520;max-width:1120px;padding:24px;font:16px system-ui}
header,nav,section{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
h1{font-size:24px;letter-spacing:-.7px}small{color:#50605a}nav{margin:20px 0}
button,select{cursor:pointer;background:white;font:inherit;border:1px solid #bec9c5;border-radius:8px;padding:10px}
button:hover,button[aria-current=true]{background:#175849;color:white}
select{max-width:75%;flex:1}
figure{margin:0;flex:1;min-width:240px}figcaption{margin-bottom:10px;font-weight:600}
img{image-rendering:pixelated;width:100%;display:block;border:6px solid #222;border-radius:8px}
#grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(115px,1fr));gap:10px;margin-top:22px}
#grid button{font-size:13px;text-align:left;padding:6px}#grid img{margin-bottom:6px;border:0;border-radius:4px}
</style>
<header><h1>HikingGPS · ST7789</h1><small>240 × 240 &nbsp; / &nbsp; 1 бит &nbsp; / &nbsp; 5 страниц MODE</small></header>
<nav><button id="prev" aria-label="Назад">←</button><select id="sel" aria-label="Кадр"></select><button id="next" aria-label="Вперёд">→</button></nav>
<section><figure><figcaption>Рендерер C++</figcaption><img id="live"></figure>
<figure id="ref"><figcaption>Макет 2.0</figcaption><img id="orig"></figure></section>
<p id="info"></p><small>Клавиши ← и → переключают кадры. Показания тестовые. На устройстве заряд отображается в вольтах. Кадр 06 есть только в галерее.</small>
<div id="grid"></div><script>
const data=DATASET, el=id=>document.getElementById(id), select=el('sel');
let index=0;
function show(i){
 index=(i+data.length)%data.length;let [title,src,ref,d]=data[index];select.selectedIndex=index;
 el('live').src=src;el('ref').hidden=!ref;if(ref)el('orig').src=ref;
 el('info').textContent=ref?'Различаются '+d+' из 57 600 пикселей.':'Дополнительная проверка без исходного макета.';
 Array.from(el('grid').children).forEach((b,j)=>b.setAttribute('aria-current',j===index));
}
data.forEach(([title,src],i)=>{
 select.add(new Option(title,i));let b=document.createElement('button'),img=new Image();img.src=src;b.append(img,title);
 b.onclick=()=>{show(i);window.scrollTo(0,0)};el('grid').append(b);
});
select.onchange=()=>show(+select.value);el('prev').onclick=()=>show(index-1);el('next').onclick=()=>show(index+1);
document.onkeydown=e=>{if(['ArrowRight','ArrowLeft'].includes(e.key)){e.preventDefault();show(index+(e.key==='ArrowRight'?1:-1))}};show(0);
</script></html>"""
Path('docs/Viewer.html').write_text(html.replace('DATASET',json.dumps(rows,ensure_ascii=False).replace('</','<\\/')),'utf8')
