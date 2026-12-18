"""Compile layout v2 to typed calls. No test route, readings or screenshots go into src."""
from PIL import Image,ImageFont,ImageDraw
import json,sys,math
from pathlib import Path
root=Path(sys.argv[1])
layout=json.loads((root/'layout.json').read_text('utf8'))
assert layout['version']=='2.0'
screens=list(layout['screens'].values())
bits=[]
def encode(im):
    off=len(bits)
    bits.extend(im.tobytes())
    return off

def symbol(name,w,h):
    im=Image.new('1',(w,h))
    d=ImageDraw.Draw(im)
    def pts(*v):
        return [(round(x*(w-1)/30),round(y*(h-1)/30)) for x,y in zip(v[::2],v[1::2])]
    def line(*v,t=2):d.line(pts(*v),1,t)
    def poly(*v):d.polygon(pts(*v),1)
    if name=='satellite':
        poly(0,26,8,17,13,22,5,30)
        poly(17,8,25,0,30,5,22,13)
        poly(8,13,14,8,23,17,17,22)
        for r in [10,15]:d.arc(pts(15-r,15-r,15+r,15+r),5,86,1,2)
    elif name=='timer':
        d.ellipse(pts(1,6,29,30),outline=1,width=2)
        line(10,1,20,1);line(15,1,15,6);line(23,9,27,5);line(15,11,15,19)
    elif name=='house':
        poly(0,17,15,0,30,17,26,17,26,30,18,30,18,21,12,21,12,30,4,30,4,17)
    elif name=='elevation':line(0,30,9,10,13,18,19,1,30,30)
    elif name=='map':
        line(0,6,10,0,20,6,30,0,30,24,20,30,10,24,0,30,0,6)
        line(10,0,10,24);line(20,6,20,30)
    elif name=='play':poly(2,0,29,15,2,30)
    elif name=='pause':
        for x in [4,18]:d.rectangle(pts(x,2,x+8,28),1)
    elif name=='stop':d.rectangle(pts(3,2,27,28),1)
    elif name=='record':d.ellipse(pts(2,2,28,28),1)
    elif name=='check':line(1,14,11,26,29,3,t=4)
    elif name=='trash':
        line(2,5,28,5);line(11,1,19,1);line(5,8,7,29,23,29,25,8)
        for x in [12,18]:line(x,10,x,24)
    elif name=='compass':
        d.ellipse(pts(0,0,30,30),outline=1,width=2);poly(6,24,12,12,24,6,18,18)
    elif name=='up':poly(0,12,15,0,30,12,18,10,18,30,12,30,12,10)
    elif name=='north':
        line(8,9,8,0,22,9,22,0);poly(1,30,15,13,29,30,15,26)
    else: raise ValueError(name)
    return encode(im)

symbols={}
sizes={13,14,15,16,17}
out=[]
for k in [1,2,3,4,5,6,7,8,9,10,12,13,15,21,22,23,26,27,28,29,30,31,32,33,34,35,36,37,38,41,49,50,53,54]:
    s=screens[k-1]
    if k==6:out.append('#ifdef HOST_TEST')
    out.append('void view_'+s['basename'][3:]+'(){')
    selected='false'
    for i in s['items']:
        op=i['op']; b=i.get('box',[]);args=','.join(map(str,b));key=i.get('bind','')
        if op=='line':
            (x,y),(u,v)=i['points'];t=i['width']
            code=f'box({x},{y},{max(t,u-x+1)},{max(t,v-y+1)})'
        elif op=='icon':
            a=i['name'];x,y,r,d=b;w=r-x+1;h=d-y+1
            if a=='battery':code=f'battery({args})'
            else:
                if (a,w,h) not in symbols:symbols[a,w,h]=symbol(a,w,h)
                code=f'bitmap({x},{y},{w},{h},{symbols[a,w,h]})'
        elif op=='selection':
            selected='!discard' if b[0]<100 else 'discard'
            code=f'option({args},{selected})'
        elif op=='text':
            t=i['text'];val=json.dumps(t)
            if key=='start':continue
            if key=='state' and k==15:key='mapState'
            if key=='state' and t=='1273 m':key='elev'
            if t in ['1600','1150','700']:key={'1600':'top','1150':'mid','700':'bottom'}[t]
            if key=='distance':key='footer' if k==15 else 'kmValue' if t=='12.34' else '' if t=='km' else 'trip'
            if key=='home' and t=='km':key='unit'
            if key=='gps_signal' and k in [7,33,49]:key='sats'
            if key not in ('','state'):val='field_'+key+'()'
            if k==41 and key=='heading':val='isfinite(heading)?field_heading():field_next_bearing()'
            if k==41 and t=='HEADING':val='isfinite(heading)?"HEADING":"NEXT BRG"'
            if k==41 and t=='GAP':val='isfinite(heading)?"GAP":"N UP GAP"'
            size=i['px'];sizes.add(size)
            align=['left','center','right'].index(i['align'])
            code=f'textBox({args},{size},{round(i["sx"]*100)},{align},{val},{selected})'
        elif op in ['quality','sat_bars']:code=f'{op}({args})'
        elif op=='rose':code='rose()'
        elif op=='arrow':code=f'pointerBox({args},heading,true)' if k==4 else f'pointerBox({args},direction())'
        elif op=='profile':code='profile()'
        elif op in ['path','map']:code=f'trail::draw({str(k==3).lower()})'
        elif op=='ruler':code=f'ruler({i["right"]},{i["bottom"]},{i["tick"]})'
        else:continue
        out.append('  '+code+';')
    out.append('}')
    if k==6:out.append('#endif')
Path('src/views.h').write_text('\n'.join(out)+'\n')
rows=[]
glyphs=[]
chars=' '+''.join(chr(x) for x in range(33,127))
for size in sorted(sizes):
    font=ImageFont.truetype(str(root/layout['font']['file']),size)
    rows.append(f'  case {size}: return glyphs+{len(rows)*len(chars)};')

    for c in chars:
        v='°' if c=='~' else c
        im=Image.new('L',(2*size,2*size))
        if size<=35 or c in '0123456789.~:- km':
            ImageDraw.Draw(im).text((size//3,size),v,font=font,fill=255,anchor='ls')
        im=im.point(lambda x:255 if x>=128 else 0,'1')
        x,y,r,d=im.getbbox() or (0,0,0,0)
        glyphs.append('{%d,%d,%d,%d,%d,%d}'%(encode(im.crop((x,y,r,d))) if r else 0,x-size//3,y-size,r-x,d-y,round(font.getlength(v)*16)))
with open('src/roboto.h','w') as f:
    f.write('// Generated by tools/generate.py. Roboto Bold, OFL in tools/. ASCII ~ denotes degree.\n')
    f.write('struct Glyph {unsigned offset; int8_t x,y; uint8_t w,h; uint16_t advance;};\nstatic const Glyph glyphs[]={\n')
    for j in range(0,len(glyphs),6):f.write(','.join(glyphs[j:j+6])+',\n')
    f.write('};\nconst Glyph *fontAt(int size){switch(size){\n'+'\n'.join(rows)+'\n default:return glyphs;}}\nstatic const uint8_t ink[]={\n')
    for j in range(0,len(bits),32):f.write(','.join(map(str,bits[j:j+32]))+',\n')
    f.write('};\n')
