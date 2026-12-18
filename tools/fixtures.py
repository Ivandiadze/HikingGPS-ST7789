import json,sys
from pathlib import Path
screens=json.loads((Path(sys.argv[1])/'layout.json').read_text('utf8'))['screens']
out=['void fixture(int n){switch(n){']
for v in screens.values():
    n=v['index']
    d=v['demo']
    out.append(f'case {n}:')
    if d.get('cn') is not None:
        out.append(f'sky.gotGsv=true;sky.lastGsv=now;sky.visible={len(d["cn"])};')
        for i,c in enumerate(d['cn']):out.append(f'sky.cn[{i}]={c};')
    if 'z_m' in d:
        out.append(f'st.n={len(d["z_m"])};')
        for i,z in enumerate(d['z_m']):
            out.append(f'path[{i}]=xy(0,0,{z if z!=None else -32768},{int(i in d["gap_indices"])});')
    if 'route_en_m' in d or n==3:
        if n==3:
            pts=[(x/.14,-y/.14) for x,y in d['points_px']]
            x,y=d['current_px'];x,y=x/.14,-y/.14
        else:
            pts=d['route_en_m'];x,y=d['position_en_m']
        z=[0,50,200,500,1000].index(d.get('viewport_width_m',0))
        out.append(f'page=2;active={int(n!=3)};flashErr={int(n==51)};zoomLevel={z};st.n={len(pts)};target={d.get("target",0)};')
        out.append(f'pos=xy({x},{y});fixed={int(d["fixed"])};back={int(d.get("back",False))};heading={d["heading_deg"] if d["heading_deg"]!=None else "NAN"};')
        for i,(x,y) in enumerate(pts):
            out.append(f'path[{i}]=xy({x},{y},0,{int(i in d["gap_indices"])});')
    out.append('break;')
Path('tools/fixtures.inc').write_text('\n'.join(out+['}}']))
