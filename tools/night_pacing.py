"""Local play time samples. No network, no dependence on the in-story clock."""
from collections import Counter
from pathlib import Path
import argparse
import json
import os

TARGET = (22, 23, 25, 25, 25)
MODES = ('world', 'read', 'cctv', 'pursuit')


# These marks describe witnessed actions. No inferred route from absent events.
MARKS = {
    1: {
        ('read', 'first_call'): '첫 민원', ('read', '202_safe_report'): '202호 비진입 보고',
        ('read', 'dream_wake'): '관리실에서 깨어남', ('read', 'cctv_recovered'): 'CCTV 복구 기록',
        ('read', 'service_ledger'): '점검 장부',
    },
    2: {('night_clue', k): v for k, v in [
        ('wet', '샤워실'), ('pipe', '배관'), ('west_route', '서쪽 도면 대조'), ('voice', '203호 응답'),
        ('part', '209호 패킹'), ('washer', '옥상 밸브'), ('repair', '수리'), ('tools', '공구 확보')]} | {
        ('night_clue', 'pipe_upper'): '3층 샤워실 배관음',
        ('night_clue', 'pipe_reply'): '203호의 응답 대조',
        ('night_clue', 'west_panel'): '서편 공사 스티커',
        ('night_clue', 'west_105'): '정숙의 증언',
        ('night_clue', 'west_105_return'): '창가 계단 소리 증언',
        ('night_clue', 'west_105_exit'): '비상문 재탐문',
        ('night_clue', 'west_105_window'): '옛 문 재탐문',
        ('night_clue', 'ledger'): '창고 장부',
        ('night_clue', 'west_exit'): '현재 비상문',
        ('encounter', 'west_jamb'): '옛 문 철물',
        ('evidence', 'west_scan'): '점검구 UV 기록',
        ('resident', 'minseo_before'): '주방 민서 대면',
        ('resident', 'minseo_after'): '203호 목소리 대조',
        ('agreement', 'knock_pact'): '노크 약속',
        ('choice', '203_stepped_away'): '203호에서 물러남',
    },
    3: {
        ('night_clue', '105'): '105호 대화', ('night_clue', 'port'): '반환 단자',
        ('sighting', 'cam06_return'): '복도 감지', ('sighting', 'cam01_return'): '관리실 영상 대조',
        ('night_clue', 'note'): '302호 쪽지', ('read', 'doyun_reverse'): '도윤 쪽지 뒷면', ('night_clue', 'return_cut'): '모니터 차단',
        ('night_clue', 'key'): '열쇠', ('night_clue', 'box'): '회선함',
    },
    4: {
        ('night_clue', 'hood'): '주방 후드', ('night_clue', 'receipt'): '310호 영수증',
        ('night_clue', 'saved'): '민서 안내', ('rescue', 'shower_released'): '바깥 걸쇠 해제',
        ('night_clue', 'tools'): '공구 확보', ('night_clue', 'seal'): '봉인 해제',
        ('knock', 'kitchen_reply'): '주방 신호 확인', ('knock', 'shower_reply'): '샤워실 신호 확인',
    },
    5: {('read', k): v for k, v in [
        ('doyun_front', '302호 쪽지'), ('doyun_reverse', '도윤 쪽지 뒷면'), ('final_key_taken', '열쇠'), ('final_line_off', '회선 차단'), ('final_connected', '반환선 연결'),
        ('final_exit_open', '비상문 개방'), ('final_evac_start', '대피 시작'),
        ('final_report_submitted', '종료 보고')]} | {
        ('resident', 'rail_front'): '311호 앞줄 확인', ('resident', 'rail_rear'): '308호 뒷줄 확인',
        ('knock', 'rail_begin'): '난간 신호 시작',
    },
}


def runs(lines):
    """Track samples until the first ending, including time spent retrying."""
    data = {}
    for line in lines:
        try:
            e = json.loads(line.lstrip('\ufeff'))
        except ValueError:
            continue
        if not isinstance(e, dict) or e.get('automation') is not False:
            continue
        run, day = e.get('run'), e.get('day')
        if not isinstance(run, str) or not run or type(day) is not int or not 1 <= day <= 5:
            continue
        event, detail = e.get('event'), e.get('detail')
        if not isinstance(event, str) or not isinstance(detail, str):
            continue
        row = data.setdefault(run, {'id': run, 'time': Counter(), 'done': set(), 'ending': '', 'new': False,
                                    'order': [], 'marks': {d: [] for d in MARKS}, 'deaths': Counter()})
        if row['ending']:
            continue
        if event == 'play_begin' and detail == 'new' and day == 1 and not row['time'] and not row['done']:
            row['new'] = True
        if event == 'play_5s' and detail in MODES:
            row['time'][day, detail] += 5
        if event == 'death':
            row['deaths'][day] += 1
        mark = MARKS[day].get((event, detail))
        if event == 'demo_end' and day == 1:
            route = {'avoided_202': '202호 회피', 'investigated': '202호 진입'}.get(detail.split('_307_')[0])
            phone = {'ignored': '307호 미수신', 'answered': '307호 수신'}.get(detail.split('_307_')[-1])
            mark = ' · '.join(x for x in (route, phone) if x) or '첫날 인계'
        if event == 'ending_action' and day == 5 and detail.split(' / ')[0] in ('BLACK', 'RED', 'TRUE'):
            fields = detail.split(' / ')
            if len(fields)==2 and fields[1] in map(str,range(16)):
                mark = f'결말 선택 · 대피 {fields[1]}명'
        if mark and all(old != mark for _, old in row['marks'][day]):
            elapsed = sum(row['time'][day, mode] for mode in MODES)
            row['marks'][day].append((elapsed, mark))
        closing = ((event == 'demo_end' and day == 1) or
                   (event == 'handover' and day in (2, 3, 4)) or
                   (event == 'ending_complete' and day == 5 and detail in ('BLACK', 'RED', 'TRUE')))
        if closing and day not in row['done']:
            row['done'].add(day)
            row['order'].append(day)
            if day == 5:
                row['ending'] = detail
    return [row for row in data.values() if row['time']]


def report(row):
    secs = row['time']
    durations = [sum(secs[d, k] for k in MODES) for d in range(1, 6)]
    complete = row['new'] and row['order'] == [1, 2, 3, 4, 5] and all(durations)
    print('시작부터 첫 엔딩까지' if complete else '일부 구간만 기록됨', row['ending'])
    for day, (goal, duration) in enumerate(zip(TARGET, durations), 1):
        if duration:
            modes = [secs[day, k] for k in MODES]
            print(f'DAY {day}  {duration/60:5.1f}분 / 목표 {goal}분   현장 {modes[0]}초  문서 {modes[1]}초  CCTV {modes[2]}초  추격 {modes[3]}초')
            if row['marks'][day]:
                print('  ' + ' → '.join(f'{t//60:02d}:{t%60:02d} {name}' for t, name in row['marks'][day]))
            if row['deaths'][day]:
                print(f"  사망 {row['deaths'][day]}회")
    print(f'기록 합계 {sum(durations)/60:.1f}분')
    if complete:
        print(f'120분 목표와의 차이 {(sum(durations)/60-120):+.1f}분')
    return complete


if __name__ == '__main__':
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser()
    parser.add_argument('log', type=Path, nargs='?')
    args = parser.parse_args()
    logs = [args.log] if args.log else [
        *sorted((root/'Builds').glob('*/Windows/NightRulesPrototype/Saved/NightRules/actions.jsonl')),
        root/'Builds/Windows/NightRulesPrototype/Saved/NightRules/actions.jsonl',
        root/'NightRulesPrototype/Saved/NightRules/actions.jsonl']
    if not args.log and os.getenv('LOCALAPPDATA'):
        logs.append(Path(os.environ['LOCALAPPDATA'])/'NightRulesPrototype/Saved/NightRules/actions.jsonl')
    if args.log and not args.log.is_file():
        parser.error(f'기록 파일을 찾을 수 없습니다. {args.log}')
    samples = {}
    for path in logs:
        if not path.is_file():
            continue
        with path.open(encoding='utf-8-sig', errors='replace') as f:
            rows = runs(f)
        for i, row in enumerate(rows, 1):
            label = path.parents[4].name if len(path.parents)>4 and path.parents[3].name=='Windows' else path.name
            print(f'\n{label}  ·  기록 {i}')
            if report(row):
                samples.setdefault(row['id'], [sum(row['time'][d, k] for k in MODES) for d in MARKS])
    count = len(samples)
    samples = list(samples.values())
    if count:
        from statistics import median
        print(f'완주 기록 {count}건 · 전체 중앙값 {median(map(sum, samples))/60:.1f}분')
        for day, times in enumerate(zip(*samples), 1):
            minutes = median(times)/60
            print(f'DAY {day}  중앙값 {minutes:.1f}분  목표 대비 {minutes-TARGET[day-1]:+.1f}분')
    if not count:
        print('새 게임부터 첫 엔딩까지 확인된 기록이 없습니다.')
    print('시각은 그날 시작 후 첫 관찰까지의 누적 시간. 5초 간격 추정치. 재시도와 화면을 켜 둔 시간 포함. 자동 검사와 구형 무표식 기록 제외.')
