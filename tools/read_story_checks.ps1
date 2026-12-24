param([Parameter(Mandatory)][string]$LogDirectory,[switch]$RequireCurrent,[switch]$RequireRetry)
# Read existing logs only. Never launch or attach to the game.
$ErrorActionPreference='Stop'
function Read-Result($Name,$Tag) {
    $log=Get-Content -LiteralPath (Join-Path $LogDirectory "$Name.log") -Raw
    if($log -notmatch "NR_$($Tag)_COMPLETE failures=0\b" -or $log -match 'Fatal error|NR_\w+ FAIL\b|Assertion failed|Missing nightly rule sheet'){
        throw "Invalid result in $Name"
    }
    return $log
}
foreach($pair in 'NightlyInk INK','Event EVENTS','Finale FINALE','Visit VISIT','Rescue RESCUE','StoryProps STORY_PROPS','Demo DEMO','Hands HANDS','Feedback FEEDBACK','Smoke SMOKE'){
    $name,$tag=$pair.Split(' ')
    $null=Read-Result $name $tag
}
$withReply=Test-Path (Join-Path $LogDirectory 'Choice202.log')
if($RequireCurrent -or $withReply){ $null=Read-Result Choice202 CHOICE202 }
if($RequireCurrent -or (Test-Path (Join-Path $LogDirectory 'SaveWrite.log')) -or (Test-Path (Join-Path $LogDirectory 'SaveRead.log'))){
    $null=Read-Result SaveWrite HANDOVER
    $null=Read-Result SaveRead HANDOVER
}
if(Test-Path (Join-Path $LogDirectory 'ComplaintLog.log')){
    $null=Read-Result ComplaintLog COMPLAINT_LOG
    $null=Read-Result InvestigationPlan INVESTIGATION_PLAN
}
$campaign=Read-Result Campaign SHIFT
$withNote=$RequireCurrent -or (Test-Path (Join-Path $LogDirectory 'Turned1.log')) -or
    (Select-String -LiteralPath (Join-Path $LogDirectory 'Paper4.log') -SimpleMatch 'NR_NOTE_SAVED' -Quiet)
$checkRetry=$RequireRetry -or $campaign.Contains('NR_SHIFT_RETRY ')
foreach($route in 'PAPER','CCTV'){
    foreach($end in 'BLACK','RED','TRUE'){
        if(!$campaign.Contains("NR_SHIFT_ROUTE $end actual=$end card=1 branch=$route")){throw "$route $end failed"}
        if($checkRetry -and !$campaign.Contains("NR_SHIFT_RETRY $end branch=$route match=1")){throw "$route $end retry failed"}
    }
}
$branches=@('Paper','Video')
if($withNote){ $branches+='Turned' }
foreach($prefix in $branches){
    $front=[int]($prefix -ne 'Video')
    $back=[int]($prefix -eq 'Turned')
    $video=1-$front
    foreach($day in 1..5){
        $log=Read-Result "$prefix$day" HANDOVER
        $result=if($day -eq 5){'outcome=TRUE evac=15'}else{'outcome= evac=0'}
        if($log -notmatch "NR_RESUME day=$day restored=$day $result\b"){throw "Wrong restored day or ending in $prefix$day"}
        if($withReply -and $day -ge 2 -and !$log.Contains("NR_REPLY_SAVED day=$day heard=$video match=1")){throw "Wrong testimony in $prefix$day"}
        if($day -lt 4){continue}
        if(!$log.Contains("NR_RETURN_SAVED day=$day video=$video match=1")){throw "Lost evidence in $prefix$day"}
        if($withNote -and !$log.Contains("NR_NOTE_SAVED day=$day front=$front back=$back match=1")){throw "Wrong note side in $prefix$day"}
    }
}
# World-space centers and collision extents, in cm. The west panels face +X.
$geometry=@{
    port=@(-25,-625,146,8,26,34)
    isolator=@(-25,-770,146,8,26,34)
    box=@(1739,78,790,8,35,46)
    tools=@(3550,-188,1090,42,12,48)
    seal=@(-490,-35,780,8,24,32)
    depart=@(-793,-135,788,4,24,20)
    key=@(1785,-95,640.8,15.8,4.5,1.4)
    phone=@(1785.75,185.939,721.316,27.5,20.388,12.041)
    note=@(638,183,715.275,26.6,19,0.35)
}
$walk=Read-Result FinaleWalk FINALE_WALK
$vec='X=(-?[\d.]+) Y=(-?[\d.]+) Z=(-?[\d.]+)'
foreach($prop in 'port','isolator','box','phone','note','tools','seal','key','depart'){
    $hits=[regex]::Matches($walk,"NR_PROP_CM final_$prop center=$vec size=$vec reach=([\d.]+) ok=1\b")
    if($hits.Count -ne 1){throw "Expected one successful trace for $prop"}
    $values=foreach($i in 1..7){[double]::Parse($hits[0].Groups[$i].Value,[cultureinfo]::InvariantCulture)}
    $x,$y,$z,$w,$d,$h,$reach=$values
    for($i=0;$i -lt 6;$i++){
        if([Math]::Abs($values[$i]-$geometry[$prop][$i]) -gt 0.05){
            throw "Unexpected geometry for $prop at component $i in cm. Expected $($geometry[$prop][$i]), measured $($values[$i])"
        }
    }
    if($w -le 0 -or $d -le 0 -or $h -le 0 -or $reach -le 0 -or $reach -gt 260){throw "Invalid measurements for $prop"}
    [pscustomobject]@{Id="final_$prop";X_cm=$x;Y_cm=$y;Z_cm=$z;SizeX_cm=$w;SizeY_cm=$d;SizeZ_cm=$h;Reach_cm=$reach}
}
