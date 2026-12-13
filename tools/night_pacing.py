"""Estimate time in the game per day using local play_5s samples, excluding offscreen tests."""
from pathlib import Path
from collections import Counter
import json, argparse

TARGET=(22,23,25,25,25)
def runs(lines):
    samples=Counter()
    last=0
    for line in lines:
        try:
            entry=json.loads(line.lstrip('\ufeff'))
        except ValueError:
            continue
        if entry.get('event')!='play_5s':
            continue
        day=entry.get('day')
        if day not in range(1,6):continue
        if day<last:
            yield samples
            samples=Counter()
        samples[day,entry.get('detail')]+=1
        last=day
    if samples:yield samples

def report(samples):
    for day,goal in enumerate(TARGET,1):
        secs=[5*samples[day,k] for k in ('world','read','cctv','pursuit')]
        print(f'DAY {day}   {sum(secs)/60:5.1f}분 / 목표 {goal}분   현장 {secs[0]}초  문서 {secs[1]}초  CCTV {secs[2]}초  추격 {secs[3]}초')
    print(f'합계 {5*sum(samples.values())/60:.1f}분 / 목표 {sum(TARGET)}분')
if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    parser=argparse.ArgumentParser()
    parser.add_argument('log',type=Path,nargs='?',default=root/'Builds/Windows/NightRulesPrototype/Saved/NightRules/actions.jsonl')
    args=parser.parse_args()
    rows=list(runs(args.log.read_text(encoding='utf-8-sig',errors='replace').splitlines())) if args.log.exists() else []
    if not rows:print('실제 플레이 표본이 아직 없습니다.')
    for i,row in enumerate(rows,1):
        print(f'\n기록 {i}  ·  같은 밤 재시도와 화면을 켜 둔 시간 포함')
        report(row)

