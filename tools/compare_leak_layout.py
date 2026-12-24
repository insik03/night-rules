# Compare measured world bounds in a campaign run to the current floor plan (cm).
import json
import re
import sys
from pathlib import Path

def compare(path):
    root = Path(__file__).resolve().parents[1]
    layout = json.loads((root/'Art/EnvironmentConcepts/unified-v15/furniture-layout.json').read_text(encoding='utf8'))
    if layout['unit'] != 'cm':
        raise ValueError('Expected cm')
    log = path.read_text(encoding='utf8', errors='replace')
    if 'NR_SHIFT_COMPLETE failures=0' not in log:
        raise ValueError('Use a successful Campaign.log')
    vector = r'X=(-?[\d.]+) Y=(-?[\d.]+) Z=(-?[\d.]+)'
    pattern = rf'NR_SHIFT_TRACE (counter|recent_washer) center={vector} size={vector} hit=NRProp'
    measured = {}
    for name, *values in re.findall(pattern, log):
        x, y, z, w, d, h = map(float, values)
        key = (1+round((z-h/2)/320), '조리대' if name == 'counter' else '세탁기')
        if measured.setdefault(key, (x,y,w,d,h)) != (x,y,w,d,h):
            raise ValueError(f'Inconsistent samples {key}')
    for key in [(2,'조리대'),(3,'조리대'),(4,'세탁기')]:
        item, = [i for i in layout['items'] if (i['floor'],i['name'])==key]
        target = [item[k] for k in ['x','y','width','depth','height']]
        actual = measured[key]
        print(*key, item['status'], 'cm (X Y 폭 깊이 높이)')
        print('  도면', *target, ' 실측', *actual, ' 차이', *[round(a-t,3) for a,t in zip(actual,target)])
        print('  복도 쪽 끝 Y', round(actual[1]+actual[3]/2,3), '도면',target[1]+target[3]/2)

if __name__ == '__main__':
    compare(Path(sys.argv[1]))
