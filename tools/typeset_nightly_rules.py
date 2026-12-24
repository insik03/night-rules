"""Typeset the paper used by both UE rules materials. No fonts from the host."""
from pathlib import Path
from PIL import Image,ImageFont,ImageDraw
import json,zlib
ROOT=Path(__file__).resolve().parents[1]
CONTENT=ROOT/'NightRulesPrototype/Content'
ART=ROOT/'Art/StoryProps'
DATA=json.loads((CONTENT/'Data/day1.json').read_text(encoding='utf8'))
# Day, clause, first hand, second hand. Author identities never appear on paper.
lines=[
 (2,6,'이 규칙은 거짓말입니다. 표시를 따라가.','아니야, 거긴 막혔어.'),
 (3,3,'끄지 마. 돌아오는 걸 봐야 해.','꺼. 네 뒤에 있어.'),
 (4,4,'두 번 두드리면 대답해 줘.','그 소리도 배웠어.'),
 (5,5,'받아도 돼. 문을 닫지 마.','닫아야 들려. 끝까지 연결해.')]
def font(n,hand=False,bold=False):
    family='NanumBrushScript-Regular' if hand else 'NanumMyeongjo-'+('Bold' if bold else 'Regular')
    return ImageFont.truetype(str(CONTENT/'Fonts'/(family+'.ttf')),n)
W,H=1024,1320
page=Image.new('RGB',(W,H),(226,219,198))
draw=ImageDraw.Draw(page)
ink=(33,31,26)
sep=(103,87,62)
red=(139,25,22)
def put(x,y,text,f,c=ink,limit=969):
    rect=draw.textbbox((x,y),text,font=f)
    assert rect[2]<limit and rect[3]<1290,(text,rect)
    draw.text((x,y),text,font=f,fill=c)
draw.rectangle((28,28,995,1291),outline=sep,width=2)
put(58,40,'해담고시원',font(25),sep)
put(55,86,'야 간 수 칙',font(73,bold=True))
put(750,48,'야간총무 숙지용',font(22),sep)
draw.line((58,181,965,181),fill=sep,width=2)
draw.line((65,1210,959,1210),fill=sep)
put(65,1237,'근무 종료 전 관리실에 비치할 것.',font(25),sep)
y=233
rows={}
for i,t in enumerate(DATA['documents']['rules'].splitlines()[2:],1):
    put(65,y,str(i)+'.',font(43,bold=True))
    put(128,y+3,t.split('. ',1)[1],font(36))
    rows[i]=y+52
    y+=76+(80 if i==2 else 70 if i in (3,4,5,6) else 0)
assert rows[2]==361 and y<1200
# BGRA paper, followed by one byte of handwriting coverage per pixel per clause strip.
blob=bytearray(page.convert('RGBA').tobytes('raw','BGRA'))
metadata=[]
for day,i,first,reply in lines:
    band=Image.new('L',(W,64))
    pen=ImageDraw.Draw(band)
    f=font(40,hand=True)
    pen.line((91,20,117,17),255,3)
    for x,t,limit in ((124,first,603),(620,reply,964)):
        l,top,r,b=pen.textbbox((x,2),t,font=f)
        assert l>=80 and r<limit and top>=0 and b<64,(t,l,top,r,b)
        pen.text((x,2),t,font=f,fill=255)
    blob.extend(band.tobytes())
    metadata.append(dict(day=day,rule=i,y=rows[i],first=first,reply=reply))
    page.paste(red,(0,rows[i],W,rows[i]+64),band)
    if day==2:
        day2=page.copy()
for doc in (page,day2):
    draw=ImageDraw.Draw(doc)
    draw.line((91,380,120,377),fill=red,width=3)
    for x,k in [(132,'denial'),(655,'reply')]:
        put(x,356,DATA['rule_annotation'][k],font(53,hand=True),red)
ART.mkdir(exist_ok=True,parents=True)
day2.save(ART/'rules-west-typeset.png')
page.save(ART/'rules-all-typeset.png')
(CONTENT/'Data/rules-print.bin').write_bytes(zlib.compress(blob,9))
(CONTENT/'Data/rules-print.json').write_text(json.dumps(metadata,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
print(rows,len(blob))
