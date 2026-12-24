"""Check document dimensions and line budgets from production assets without opening Unreal."""
from pathlib import Path
import json
import re

from PIL import ImageFont

game = Path(__file__).resolve().parents[1] / 'NightRulesPrototype'
src = game/'Source/NightRulesPrototype'
data = json.loads((game/'Content/Data/endings.json').read_text(encoding='utf8'))['documents']
front = [s for s in data['doyun_front'].splitlines() if s]
assert len(front) == 5 and '307호' in front[0] and '내가 받았다.' == front[-1]
assert '문을 닫고 다시 걸어' in data['doyun_reverse']
assert '문을 닫고 다시 걸어' not in data['doyun_front']
desk = (src/'NRDeskView.cpp').read_text(encoding='utf8')
world = (src/'NREndings.cpp').read_text(encoding='utf8')
assert 'Documents.FindRef(TEXT("doyun_front"))' in desk
assert 'NRDoyunNote::Open(*this,false)' in world and 'NRDoyunNote::Open(*this,false)' in (src/'NRCampaign.cpp').read_text(encoding='utf8')
block = desk.split('void ANRGameMode::DrawShiftPapers()', 1)[1].split('++ShiftPrintPass',1)[0]
strings = re.findall(r'Line\(Bag\?TEXT\("([^"]+)"\):Note\?[^:]+:TEXT\("([^"]+)"\)',block)
assert len(strings)==3
assert 'B.GetSize().X*14' in block and '.Padding(14)' in block
# Use the same face extents, subtract both margins and the padded divider.
for key, idx, pts, hands in [
    ('shift_packet',0,(21,16,14),(False,True,False)),
    ('final_note',None,(19,23,26),(True,True,True)),
    ('shift_receipt',1,(19,13,14),(False,False,False))]:
    sizes = re.search(r'Paper\(TEXT\("'+key+r'"\).*?FVector\(([\d.,]+)\)',world)
    w,h,t = map(float,sizes[1].split(','))
    usable, height = round(w*14)-28,round(h*14)-44
    sections = [front[:1],front[1:4],front[4:]] if idx is None else [s[idx].split('\\n') for s in strings]
    max_width = total = 0
    for lines,pt,hand in zip(sections,pts,hands):
        font = ImageFont.truetype(str(game/'Content/Fonts'/('NanumBrushScript-Regular.ttf' if hand else 'NanumMyeongjo-Bold.ttf')), round(pt*96/72))
        for line in lines:
            left,top,right,bottom = font.getbbox(line)
            max_width = max(max_width,right-left)
            total += max(sum(font.getmetrics()),bottom-top)
    print(f'{key} {w:g} x {h:g} x {t:g} cm | text {max_width} x {total} | space {usable} x {height}')
    assert max_width<=usable and total<=height, key

