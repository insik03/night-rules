import json,pathlib,html,shutil,re
from PIL import Image,ImageDraw,ImageFont
R=pathlib.Path('C:/Users/dbdls/Projects/night-rules');O=R/'Art/GeneratedProps/repaired-20261209';S=pathlib.Path(__file__).parent
rows=json.loads((O/'repair-report.json').read_text(encoding='utf8'));validation=json.loads((O/'validation.json').read_text(encoding='utf8'));assert len(rows)==len(validation)==15
prior={x['id']:x for x in json.loads((R/'Art/GeneratedProps/batch-20261204/dimension-audit.json').read_text(encoding='utf8'))}
font=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',24);small=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',18)
cards=[];allim=Image.new('RGB',(1500,1900),'#11191f');draw=ImageDraw.Draw(allim)
for i,x in enumerate(rows):
 id=x['id'];folder=O/id;stem='../Art/GeneratedProps/repaired-20261209/'+id
 old=S/'repair-inspect-20261209'/(id+'-iso.png')
 if old.exists():shutil.copy2(old,folder/'before.png');before=stem+'/before.png'
 else:before='../Art/GeneratedProps/batch-20261204/'+id+'/preview.png'
 changed=x['method']!='uniform_fit';dim=' × '.join(f'{v:g}' for v in x['after_cm']);target=' × '.join(map(str,x['target_cm']))
 badge='목표 치수 일치' if x['exact_target_dimensions'] else '점유 범위 이내 · 실측 확인'
 extra=f'<figure><img loading="lazy" src="{stem}/open.png"><figcaption>열림 상태 — Blender</figcaption></figure>' if (folder/'open.png').exists() else ''
 cards.append(f'<article id="{id}"><header><h2>{html.escape(x["name"])}</h2><span>{badge}</span></header><div class="views"><figure><img loading="lazy" src="{before}"><figcaption>수정 전 생성 모델</figcaption></figure><figure><img loading="lazy" src="{stem}/closed.png"><figcaption>수정 후 — Blender</figcaption></figure>{extra}</div><p class="dims">목표 {target} cm<br><b>실측 {dim} cm</b></p><p>{html.escape(x["note"])}</p><p class="muted">{len(x["parts"])}개 메시 · {x["triangles"]:,} triangles · GLB/FBX 재반입 치수·UV 확인</p><div class="links"><a href="{stem}/asset.blend">Blender 원본</a><a href="{stem}/asset.glb">GLB</a><a href="{stem}/asset.fbx">FBX</a><a href="{stem}/audit.json">치수·수정 기록</a></div></article>')
 im=Image.open(folder/'closed.png').convert('RGB');im.thumbnail((475,290));cx=(i%3)*500;cy=(i//3)*380;allim.paste(im,(cx+(500-im.width)//2,cy));draw.text((cx+15,cy+296),x['name'],font=font,fill='white');draw.text((cx+15,cy+333),dim+' cm',font=small,fill='#a9c6c2')
allim.save(O/'all-repaired.jpg',quality=94)
hero=Image.new('RGB',(1600,1000),'#11191f');hd=ImageDraw.Draw(hero)
for i,(id,state,label) in enumerate([('13-ac-unit','closed','실외기 80×32×55cm'),('14-meter-box','open','계량기함: 우측 힌지 105°'),('08-storage-box','open','종이상자: 본체 + 덮개 4개'),('20-retaining-wall','closed','옹벽 200×30×200cm')]):
 im=Image.open(O/id/(state+'.png')).convert('RGB');im.thumbnail((770,440));xx=(i%2)*800;yy=(i//2)*500;hero.paste(im,(xx+(800-im.width)//2,yy));hd.text((xx+30,yy+450),label,font=font,fill='white')
hero.save(O/'repair-highlights.jpg',quality=94)
page='''<!doctype html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>야간수칙 · 에셋 수정 검토</title><style>body{margin:0;background:#10171d;color:#e2e9ed;font:16px/1.7 system-ui}main{max-width:1440px;margin:auto;padding:36px}h1{font-size:36px}.summary{padding:24px;background:#1b2b32;border-left:4px solid #8ac7b5}.hero{width:100%;margin-top:26px}section{display:grid;gap:26px;margin-top:30px}article{padding:24px;background:#1b232a;border:1px solid #34414a;border-radius:12px}header{display:flex;align-items:center;justify-content:space-between;gap:16px}h2{margin:0 0 14px}span{color:#9ccab9;font-size:14px}.views{display:flex;gap:14px}figure{margin:0;flex:1;min-width:0}figure img{width:100%;height:340px;object-fit:contain;background:#313b43}figcaption{font-size:14px;color:#a8b4bc}.dims{background:#132027;padding:16px}.muted{color:#a4b4be}.links{display:flex;gap:20px}a{color:#a9d9cd}.note{color:#f1cf9a} @media(max-width:760px){.views{flex-direction:column}header{display:block}main{padding:18px}}</style><main><h1>문제 에셋 수정 검토</h1><div class="summary"><b>2026-12-09 · 추가 생성 크레딧 0 · 게임 런타임 미적용</b><br>구조 수정 7종: 종이상자·운반 상자·실외기·계량기함·환기 덕트·옹벽·운동화.<br>그 외 8종은 원래 비율을 보존한 균등 단위/크기 조정. 전체 15종을 새 폴더에 저장했고, 생성 원본의 해시는 변경되지 않았습니다.<br>5종은 도면 목표 치수와 일치합니다. 나머지는 목표 점유 공간을 넘지 않지만 목표 형상과 정확히 동일하지 않습니다. 이것을 최종 설계 승인으로 취급하지 않습니다.<br>15종의 GLB·FBX 재반입 치수와 UV 확인. 상자 4개 덮개 및 계량기함 문의 105도 회전, 빈 상자 바닥, 열린 계량기함 정면 접근을 검사했습니다.<br><span class="note">남은 작업: 재제작 표면의 게임 조명 아래 질감 확인, 문·뚜껑 이동 구간 전체 충돌 및 플레이어 통행 검사, UE 임포트·배치·상호작용 연결. FBX는 닫힘 상태 분리 메시, GLB와 Blender에는 개폐 키가 포함됩니다. 생성 원본에는 없던 보정용 외함·프레임은 이번 수정안입니다.</span></div><img class="hero" src="../Art/GeneratedProps/repaired-20261209/repair-highlights.jpg"><section>'''+''.join(cards)+'</section></main></html>'
p=R/'docs/repaired-assets-20261209.html';p.write_text(page,encoding='utf8')
for src in ['repair_assets_20261209.py','validate_repaired_20261209.py','render_repair_sources.py','publish_repair_20261209.py']:shutil.copy2(S/src,O/src)
links=re.findall(r'(?:src|href)="([^"]+)"',page);missing=[v for v in links if not (p.parent/v).exists()];assert not missing,missing
print('PAGE_OK',len(links),'MODELS',len(rows),'EXACT',sum(x['exact_target_dimensions'] for x in rows),'REBUILT_OR_EDITED',sum(x['method']!='uniform_fit' for x in rows))
