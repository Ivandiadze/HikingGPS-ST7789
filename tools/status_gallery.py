"""Generate review sheets from the actual 1-bit C++ renderer output."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path

src=Path('status_frames.raw').read_bytes()
assert len(src)==12*7200
try:
    font=ImageFont.truetype('DejaVuSans.ttf',20)
    bold=ImageFont.truetype('DejaVuSans-Bold.ttf',26)
except OSError:
    font=ImageFont.load_default(size=20)
    bold=ImageFont.load_default(size=26)
frames=[Image.frombytes('1',(240,240),src[i*7200:(i+1)*7200]).convert('RGB') for i in range(12)]
names=['Recording','Return home','Trail map','Compass','Elevation','GPS status','GPS search','Fix lost','Paused','Ready','2D fix / low voltage','Stop track']
for indices,name in [(range(6),'StatusUI-preview.png'),(range(6,12),'StatusUI-states.png')]:
    im=Image.new('RGB',(3*500+32,2*526+75),'#e7e7e7')
    d=ImageDraw.Draw(im)
    d.text((im.width//2,25),'HikingGPS · ST7789 / unified status',font=bold,fill='#151515',anchor='mm')
    for j,i in enumerate(indices):
        x=26+j%3*500;y=52+j//3*526
        d.text((x+240,y+8),names[i],font=font,fill='#181818',anchor='mm')
        im.paste(frames[i].resize((480,480),Image.Resampling.NEAREST),(x,y+24))
    im.save('docs/'+name)
