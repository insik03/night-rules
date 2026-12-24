"""Windows only. Requires pywin32. Run from repository root with a packaged build name.
Only the QA child processes use the disposable, inactive desktop. Never switch desktops.
"""
import re
import sys
build=sys.argv[1]
if not re.fullmatch('[A-Za-z0-9_-]+',build):raise ValueError("Expected a folder name under Builds")
import win32service as ws, win32process as wp, win32event as we,win32con as wc,win32api as wa
from pathlib import Path
import subprocess,uuid,sys
name='NightRulesQA_'+uuid.uuid4().hex
desk=ws.CreateDesktop(name,0,wc.GENERIC_ALL,None)
if ws.GetUserObjectInformation(desk,wc.UOI_NAME)!=name:raise RuntimeError("QA desktop mismatch")
si=wp.STARTUPINFO()
si.lpDesktop=name
si.dwFlags=wc.STARTF_USESHOWWINDOW
si.wShowWindow=wc.SW_HIDE
def launch(args):
 proc,thread,pid,tid=wp.CreateProcess(str(args[0]),subprocess.list2cmdline(args),None,None,False,subprocess.CREATE_NO_WINDOW|subprocess.IDLE_PRIORITY_CLASS,None,str(Path.cwd()),si)
 thread.Close()
 while we.WaitForSingleObject(proc,5000)==wc.WAIT_TIMEOUT: pass
 code=wp.GetExitCodeProcess(proc)
 proc.Close()
 return code
probe='import win32service as w,win32api as a,win32con as c,sys;sys.exit(0 if w.GetUserObjectInformation(w.GetThreadDesktop(a.GetCurrentThreadId()),c.UOI_NAME)==sys.argv[1] else 3)'
if launch([sys.executable,'-c',probe,name])!=0:raise RuntimeError("Separate desktop unavailable")
print('Separate QA desktop verified',flush=True)
from datetime import datetime
import re
exe=Path('Builds',build,'Windows/NightRulesPrototype/Binaries/Win64/NightRulesPrototype.exe').resolve(strict=True)
d=Path('Builds/StoryChecks').resolve()/datetime.now().strftime('%Y%m%d-%H%M%S')
d.mkdir()
print(d,flush=True)
cases=['Finale','Campaign','FinaleWalk','NightlyInk','Event','Choice202','ComplaintLog','InvestigationPlan','Rescue','Visit','StoryProps','Hands','Feedback','Smoke','Demo']
cases += [f'{b}{i}' for b in ['Paper','Turned','Video'] for i in range(1,6)]
cases+=['SaveWrite','SaveRead','RecentAssets']
failed=[]
for case in cases:
 log=d/(case+'.log')
 branch=case[:-1] if re.fullmatch(r'(Paper|Turned|Video)[1-5]',case) else 'Checks'
 flags=['-NR'+case+'Test'] if branch=='Checks' else ['-NRSaveDay='+case[-1]]
 if case in ('SaveWrite','SaveRead'):
  branch='Recovery'
  flags=['-NR'+case]
 if branch=='Video':flags.append('-NRSaveCCTV')
 if branch=='Turned':flags.append('-NRSaveTurnNote')
 code=launch([str(exe),*flags,'-nullrhi','-unattended','-NoInput','-DeterministicAudio' if case=='Demo' else '-nosound','-NoSplash','-NoLoadingScreen','-NoCrashDialog','-NoSteam','-NoHardwareSurvey','-UserDir='+str(d/'User'/branch),'-abslog='+str(log)])
 t=log.read_text(encoding='utf8',errors='replace') if log.exists() else ''
 errors=[l for l in t.splitlines() if re.search(r'NR_\w+ FAIL|Fatal error|Assertion failed|Error:',l)]
 print(case,code,re.findall(r'NR_\w+_COMPLETE failures=\d+',t),errors[:4],flush=True)
 if code or errors or not re.search(r'NR_\w+_COMPLETE failures=0\b',t):failed.append(case)
 if case=='Demo' and "platform API: 'NonRealtime'" not in t:failed.append('DemoAudio')
 if branch!='Checks' and case[-1] in '2345':
  if f"NR_REPLY_SAVED day={case[-1]} heard={int(branch=='Video')} match=1" not in t:failed.append(case+'Reply')
 if branch!='Checks' and case[-1] in ('4','5'):
  expected=f"NR_NOTE_SAVED day={case[-1]} front={int(branch!='Video')} back={int(branch=='Turned')} match=1"
  if expected not in t:failed.append(case+'Note')
 if not t or 'Fatal error' in t:break
desk.CloseDesktop()
if failed:sys.exit("Failed: "+str(failed))
print("Running route, handover and dimensions checks",flush=True)
cmd=['powershell.exe','-NoProfile','-NonInteractive','-File',str(Path('tools/read_story_checks.ps1').resolve()),'-LogDirectory',str(d),'-RequireCurrent']
if build.casefold()!='journalreview':cmd.append('-RequireRetry')
sys.exit(subprocess.run(cmd,creationflags=subprocess.CREATE_NO_WINDOW).returncode)
