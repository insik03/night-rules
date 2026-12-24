"""Measured elevations from FinaleWalk logs. Review only. No UE or DCC process."""
import csv,sys
from pathlib import Path
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
import fitz
root=Path(__file__).resolve().parents[1]
out=root/'Art/StoryProps/finale-panels'
out.mkdir(exist_ok=True)
with open(sys.argv[1],encoding='utf-8-sig') as f:
 rows={row['Id']:row for row in csv.DictReader(f)}
fm.registerFont(TTFont('KR',str(root/'NightRulesPrototype/Content/Fonts/NanumMyeongjo-Bold.ttf')))
file=out/'elevations.pdf'
c=Canvas(str(file),pagesize=(1280,740))
bg='#131c1e';brass='#cba975';cream='#e9e2ce';dark='#252824';metal='#909188';rim='#555950';black='#12191a';rust='#873c29'
def rect(x,y,w,h,col,r=0):
 c.setFillColor(HexColor(col));c.roundRect(x,y,w,h,r,fill=1,stroke=0)
def circle(x,y,r,col):
 c.setFillColor(HexColor(col));c.circle(x,y,r,fill=1,stroke=0)
def line(x,y,a,b,col,w=0.2):
 c.setStrokeColor(HexColor(col));c.setLineWidth(w);c.line(x,y,a,b)
def label(x,y,t,s,col=cream,center=True):
 c.setFillColor(HexColor(col));c.setFont('KR',s)
 (c.drawCentredString if center else c.drawString)(x,y,t)
def screw(x,y):
 circle(x,y,.51,dark);circle(x,y,.37,metal);line(x-.23,y-.19,x+.23,y+.19,black,.12)
def lamp(x,y):
 circle(x,y,1.25,black);circle(x,y,.89,rust);circle(x-.21,y+.25,.35,'#e59e71')
rect(0,0,1280,740,bg)
label(42,686,'해담고시원   /   회선과 비상문',29,cream,False)
label(1237,690,'',12)
label(970,689,'정면도     01     /     동일 축척     ·     단위 cm',15,brass,False)
line(42,659,1238,659,rim,1)
for i,(key,name,area,desc) in enumerate([
 ('port','반환 단자','1층   관리실','수화기를 내려도 남는 통화등'),
 ('isolator','회선 차단기','1층   관리실','위아래로 움직이는 긴 레버'),
 ('box','307호 회선함','3층   307호','전용 열쇠와 분리된 반환선'),
 ('tools','비상계단 정비함','옥상   계단 옆','공구를 꺼내면 비는 걸이')]):
 row=rows['final_'+key]
 w,d,h=[float(row['Size'+axis+'_cm']) for axis in ('XYZ' if key=='tools' else 'YXZ')]
 assert (w,d,h)==[(26,8,34),(26,8,34),(35,8,46),(42,12,48)][i]
 x=188+302*i
 rect(x-146,101,292,532,'#1c282a',7)
 label(x,598,f'0{i+1}     {area}',15,brass)
 c.saveState();c.translate(x-w*3.1,262);c.scale(6.2,6.2)
 rect(0,0,w,h,dark,.6);rect(.2,.3,w-.4,h-.5,metal,.4)
 rect(.8,.9,w-1.6,h-1.8,rim,.3);rect(1.1,1.1,w-2.2,h-2.5,['#b7b4a1','#acae9d','#99a29e','#8a9389'][i],.24)
 for xx in (2,w-2):
  for yy in (2,h-2):screw(xx,yy)
 rect(4,h-7,w-8,4.5,dark,.3);label(w/2,h-5.6,['관리실  /  반환','307  회선','307호  회선함','비상문  정비'][i],1.9)
 if i==0:
  rect(4,10,18,14,dark,.5)
  for xx in (8,13,18):
   for yy in (14,19):
    circle(xx,yy,1.64,metal);circle(xx,yy,1.12,black);circle(xx,yy,.55,rim)
  lamp(7,6);label(15,5.3,'통화 중',1.8,dark)
 elif i==1:
  rect(8,5,10,19,metal,.6);rect(11,6,4,17,black,.6)
  line(13,14,13,21,brass,1.3);rect(7,18,12,4,dark,.75);rect(7.6,20.5,10.8,.7,rust)
  label(5,19,'연결',1.47,dark);label(5,7,'차단',1.47,dark)
 elif i==2:
  rect(4,11,27,25,dark,1)
  for xx in (11,24):
   circle(xx,29,2.75,brass);circle(xx,29,1.76,black)
  label(11,33,'307',1.6);label(24,33,'반환',1.6)
  for col,sw in [(black,1.65),('#ac6343',1.1)]:
   c.setStrokeColor(HexColor(col));c.setLineWidth(sw);c.bezier(11,29,7,12,19,11,23,19)
  line(23,19,24.5,22,brass,1.2);circle(26,6,2.2,rim);line(26,5,26,7,black,.64)
  label(12,5.4,'회선함 전용',1.7,dark)
 else:
  rect(4,7,34,31,dark,.5)
  for xx in range(7,37,3):
   for yy in range(10,37,3):circle(xx,yy,.29,rim)
  for xx in (12,21,30):
   rect(xx-2,31,4,.75,brass);rect(xx-1,13,2,17,metal,.5)
  for xx in (12,21):
   circle(xx,29,2.55,metal);circle(xx,29,1.45,dark);rect(xx-1.4,12,2.8,10,rust,.7)
  rect(28.6,11,2.8,10,brass,.8);rect(29,29,2,5,metal)
  for j in range(6):rect(8+4.6*j,3.5,3.6,.55,dark)
 c.restoreState()
 line(x-w*3.1,245,x+w*3.1,245,brass,1)
 for end in (x-w*3.1,x+w*3.1):line(end,241,end,249,brass,1)
 label(x,218,f'{w:g} × {d:g} × {h:g}',18,brass)
 label(x,168,name,24);label(x,133,desc,15,'#c4c8be')
label(43,53,'폭 × 깊이 × 높이     /     현행 게임의 외곽 치수 기준     ·     부품 배치는 검토용',16,cream,False)
label(1120,53,'야간수칙',17,brass,False)
c.save()
with fitz.open(file) as pdf:pdf[0].get_pixmap().save(out/'elevations.png')
