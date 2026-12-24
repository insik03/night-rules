"""Synthetic log tests only, not a playtime estimate."""
from night_pacing import runs, report
from contextlib import redirect_stdout
from io import StringIO
import json


def event(day, name='play_5s', detail='world', run='a', auto=False):
    return json.dumps(dict(day=day, event=name, detail=detail, run=run, automation=auto))


def complete(row):
    with redirect_stdout(StringIO()):
        return report(row)


rows = [event(1, 'play_begin', 'new'), event(1), event(1, 'demo_end', 'avoided_202')]
for day in range(2, 6):
    rows.extend([event(day, 'play_begin', 'resume'), event(day, detail='read')])
    if day != 5:
        rows.append(event(day, 'handover', str(day)))
rows += [event(5, 'ending_complete', 'TRUE'), event(5), event(5, 'ending_complete', 'RED')]
result = runs(rows)
assert len(result) == 1 and complete(result[0])
assert result[0]['ending'] == 'TRUE' and sum(result[0]['time'].values()) == 25
assert not complete(runs(rows[1:])[0])
assert not complete(runs([x for x in rows if '"day": 2' not in x])[0])
assert not runs(['{', '[]', '{"event":"play_5s","day":1}', event(2, auto=True)])
assert len(runs([event(1), event(1, run='b'), event(1, run='b')])) == 2
assert sum(runs([event(1), event(1, 'session', 'start'), event(1)])[0]['time'].values()) == 10
print('PACING_OK new, resume, repeat ending, missing days, automation, old logs, independent starts')
# A saved run can revisit a clue, but not double-count that first observation.
sample = [event(1,'play_begin','new'), event(1), event(1,'read','first_call'),
          event(1,'demo_end','avoided_202_307_ignored'), event(3,'play_begin','resume'),
          event(3,detail='cctv'),event(3,'sighting','cam01_return'),event(3,'death','caught'),
          event(3,detail='read'), event(3,'sighting','cam01_return'),event(3,'night_clue','note'),
          event(5,'ending_action','TRUE / 15'),event(5,'ending_complete','TRUE'),event(5,'death','caught')]
record = runs(sample)[0]
assert record['marks'][1][-1] == (5,'202호 회피 · 307호 미수신')
assert record['marks'][3] == [(5,'관리실 영상 대조'),(10,'302호 쪽지')]
assert record['marks'][5] == [(0,'결말 선택 · 대피 15명')]
assert record['deaths'] == {3:1}
assert not complete(runs([rows[0], *rows[3:6], *rows[1:3], *rows[6:]])[0])
assert not complete(runs([event(1), *rows])[0])
assert not runs([event(True),event(1,detail=[]),event(1,name={})])
print('TIMELINE_OK repeat clues, unordered handovers, both evidence paths, first ending, invalid events')

# Visiting Minseo before hearing 203 does not imply that a signal was agreed.
before = [event(2, 'resident', 'minseo_before'), event(2), event(2,'night_clue','voice'),
          event(2,'choice','203_stepped_away'), event(2,'night_clue','repair')]
assert [s for _,s in runs(before)[0]['marks'][2]] == ['주방 민서 대면','203호 응답','203호에서 물러남','수리']
later = before + [event(2,'resident','minseo_after'),event(2,'agreement','knock_pact'),
                  event(4,'knock','kitchen_reply'),event(5,'resident','rail_front'),event(5,'knock','rail_begin')]
marks = runs(later)[0]['marks']
assert marks[2][-2:] == [(5,'203호 목소리 대조'),(5,'노크 약속')]
assert marks[4] == [(0,'주방 신호 확인')]
assert marks[5] == [(0,'311호 앞줄 확인'),(0,'난간 신호 시작')]
print('SIGNALS_OK separate encounter, corroboration, pact and replies')

# Distinguish optional west survey routes and physical collection of the kit.
scanned = runs([event(2),event(2,'night_clue','ledger'),event(2,'night_clue','west_exit'),
                event(2,'evidence','west_scan'),event(2,'night_clue','west_route')])[0]
assert [v for _,v in scanned['marks'][2]] == ['창고 장부','현재 비상문','점검구 UV 기록','서쪽 도면 대조']
touched = runs([event(2),event(2,'encounter','west_jamb'),event(2,'night_clue','west_105'),
                event(2,'night_clue','west_105_exit'),event(2,'night_clue','west_exit'),
                event(2,'night_clue','west_route'),event(2,'night_clue','tools')])[0]
assert [v for _,v in touched['marks'][2]] == ['옛 문 철물','정숙의 증언','비상문 재탐문','현재 비상문','서쪽 도면 대조','공구 확보']
print('WEST_OK separate site, witness, UV and tool pickup')
upper = before + [event(2,'night_clue','pipe_upper')]
assert runs(upper)[0]['marks'][2][-1] == (5,'3층 샤워실 배관음')
both = upper + [event(2),event(2,'night_clue','pipe_reply'),event(2,'night_clue','pipe_reply')]
assert runs(both)[0]['marks'][2][-2:] == [(5,'3층 샤워실 배관음'),(10,'203호의 응답 대조')]
print('PIPE_OK optional second listen, independent timestamps, no duplicate')
