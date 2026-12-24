param([string]$Build="CounterFit")
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$exe=(Resolve-Path "$root/Builds/$Build/Windows/NightRulesPrototype/Binaries/Win64/NightRulesPrototype.exe").Path
$dir=New-Item -ItemType Directory -Force -Path "$root/Builds/StoryChecks/$(Get-Date -Format yyyyMMdd-HHmmss)"
Write-Output $dir.FullName
function Invoke-StoryCheck([string]$name,[string]$flags,[string]$expect) {
    $log=Join-Path $dir.FullName "$name.log"
    $sound=if($name -eq 'Demo'){'-DeterministicAudio'}else{'-nosound'}
    $branch=if($name -match '^(Paper|Turned|Video)[1-5]$'){$Matches[1]}elseif($name -in 'SaveWrite','SaveRead'){'Recovery'}else{'Checks'}
    $userDir=Join-Path $dir.FullName "User/$branch"
    $p=Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList "$flags -nullrhi -NoSplash -unattended $sound -NoLoadingScreen -NoInput -NoCrashDialog -NoSteam -UserDir=""$userDir"" -abslog=""$log"""
    if(!$p.WaitForExit(85000)){throw "Timeout in $name"}
    $lines=Get-Content $log -Raw
    if($p.ExitCode -ne 0 -or $lines -notmatch "NR_$($expect)_COMPLETE failures=0\b" -or $lines -match 'Fatal error|NR_\w+ FAIL\b|Assertion failed'){
        throw "Failed $name, see $log"
    }
    if($name -eq 'Campaign'){
        foreach($path in 'CCTV','PAPER'){
            foreach($end in 'RED','BLACK','TRUE'){
                if(!$lines.Contains("NR_SHIFT_ROUTE $end actual=$end card=1 branch=$path")){throw "$path $end missing"}
            }
        }
    }
    if($name -eq 'FinaleWalk' -and ([regex]::Matches($lines,'NR_PROP_CM .+ ok=1')).Count -ne 9){throw 'Nine reachable props expected'}
    if($name -match '^(Paper|Turned|Video)(4|5)$' -and !$lines.Contains('match=1')){throw "Clue loss $name"}
    Write-Output "$name passed"
}
foreach($case in @('NightlyInk INK','Event EVENTS','Choice202 CHOICE202','ComplaintLog COMPLAINT_LOG','InvestigationPlan INVESTIGATION_PLAN','Campaign SHIFT','Finale FINALE','FinaleWalk FINALE_WALK','Visit VISIT','Rescue RESCUE','StoryProps STORY_PROPS','Demo DEMO','Hands HANDS','Feedback FEEDBACK','Smoke SMOKE','RecentAssets RECENT_ASSETS')){
    $name,$prefix=$case.Split(' ')
    Invoke-StoryCheck $name "-NR$($name)Test" $prefix
}
foreach($branch in 'Paper','Turned','Video'){
    $option=if($branch -eq 'Video'){'-NRSaveCCTV'}elseif($branch -eq 'Turned'){'-NRSaveTurnNote'}else{''}
    foreach($day in 1..5){Invoke-StoryCheck "$branch$day" "-NRSaveDay=$day $option" 'HANDOVER'}
}
Invoke-StoryCheck 'SaveWrite' '-NRSaveWrite' 'HANDOVER'
Invoke-StoryCheck 'SaveRead' '-NRSaveRead' 'HANDOVER'
& (Join-Path $PSScriptRoot 'read_story_checks.ps1') -LogDirectory $dir.FullName -RequireCurrent -RequireRetry:($Build -ne "JournalReview")
