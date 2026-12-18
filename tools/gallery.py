"""Export the host binary's frame stream and compare with the supplied reference."""
from pathlib import Path
import json,sys
from PIL import Image,ImageDraw,ImageFont,ImageChops
root=Path(sys.argv[1])
layout=json.loads((root/'layout.json').read_text('utf8'))
screens=list(layout['screens'].values())
out=Path('docs/screens')
out.mkdir(exist_ok=True)
raw=Path('frames.raw').read_bytes()
assert len(raw)==59*7200
frames=[]
report=['frame,different_pixels,white_iou']
for i in range(59):
    im=Image.frombytes('1',(240,240),raw[i*7200:(i+1)*7200])
    x,y,r,b=im.getbbox()
    assert x>=8 and y>=8 and r<=232 and b<=232 and len(im.getcolors())==2
    frames.append(im)
    name=(screens[i]['basename'] if i<56 else ['57_limits','58_voltage','59_metres'][i-56])+'.png'
    im.save(out/name)
    if i<56:
        ref=Image.open(root/'screens'/name).convert('1')
        diff=ImageChops.logical_xor(im,ref).histogram()[255]
        union=ImageChops.logical_or(im,ref).histogram()[255]
        report.append(f'{name},{diff},{1-diff/union:.3f}')
Path('docs/comparison.csv').write_text('\n'.join(report)+'\n')
def sheet(name,title,ids,cols,scale=1):
    w=240*scale
    space=24*scale
    top=52*scale
    canvas=Image.new('RGB',(cols*(w+space)+space,top+((len(ids)+cols-1)//cols)*(w+space)),'#e3e3e3')
    d=ImageDraw.Draw(canvas)
    font=ImageFont.truetype(str(root/layout['font']['file']),21*scale)
    d.text((canvas.width/2,22*scale),title,font=font,anchor='mm',fill='#151515')
    for j,k in enumerate(ids):
        x=space+j%cols*(w+space);y=top+j//cols*(w+space)
        a=5*scale
        d.rounded_rectangle((x-a,y-a,x+w+a-1,y+w+a-1),a,fill='#282828')
        canvas.paste(frames[k-1].resize((w,w),Image.Resampling.NEAREST),(x,y))
    canvas.save('docs/'+name+'.png')
sheet('ST7789',layout['presentation']['title'],[1,2,3,4],2,3)
sheet('preview','HIKING GPS — ST7789   /   SCREEN 06 IS A HISTORICAL SKETCH',[1,2,4,3,5,6],3)
sheet('controls','HIKING GPS — CONTROLS',range(7,15),4)
sheet('Zoom','HIKING GPS — TRAIL MAP',range(15,21),3)
sheet('Satellites','HIKING GPS — SATELLITES',range(21,25),2)
sheet('states','HIKING GPS — ADDITIONAL STATES',range(25,57),4)
sheet('overview','HIKING GPS — ST7789 UI OPTIONS',[1,2,3,4],2)
print('59 binary frames within margins. Largest differences:')
print(sorted(report[1:],key=lambda s:int(s.split(',')[1]),reverse=True)[:8])
