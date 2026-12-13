param([string]$Mode='tests',[string]$Only='')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
$taskOut=Join-Path $taskRoot 'Art/GeneratedProps/repaired-20261209/runtime'
New-Item -ItemType Directory -Force -Path $taskOut | Out-Null
$taskExe=Join-Path $taskRoot 'Builds/Windows/NightRulesPrototype/Binaries/Win64/NightRulesPrototype.exe'
$taskCases=@()
if($Mode -eq 'tests') {
 foreach($flag in @('NRRepairedAssetsTest','NRRecentAssetsTest','NRArchitectureTest')) {$taskCases+=@{Name=$flag;Args=@("-$flag")}}
} else {
 $taskCases=@(
 @{Name='carton-closed-map';Args=@('-NRRepairedReview','-NRRepairMap')},
 @{Name='carton-open-map';Args=@('-NRRepairedReview','-NRRepairMap','-NRRepairOpen')},
 @{Name='meter-closed-review';Args=@('-NRRepairedReview','-NRRepairIndex=7')},
 @{Name='meter-open-review';Args=@('-NRRepairedReview','-NRRepairIndex=7','-NRRepairOpen')},
 @{Name='crate-map';Args=@('-NRRepairedReview','-NRRepairId=repaired_crate_1f')},
 @{Name='mop-map';Args=@('-NRView=-280,-540,90,-25,-153')},
 @{Name='vent-roof-map';Args=@('-NRRepairedReview','-NRRepairId=repaired_vent_roof')},
 @{Name='ac-exterior-map';Args=@('-NRRepairedReview','-NRRepairId=repaired_ac_1f')},
 @{Name='trash-map';Args=@('-NRRepairedReview','-NRRepairId=repaired_trash_exterior')},
 @{Name='ashtray-map';Args=@('-NRRepairedReview','-NRRepairId=repaired_ashtray_exterior')},
 @{Name='crate-review';Args=@('-NRRepairedReview','-NRRepairIndex=5')}
 )
}
if($Only){$taskCases=$taskCases | Where-Object {$_.Name -eq $Only}}
foreach($case in $taskCases) {
 $log=Join-Path $taskOut ($case.Name+'.log');$started=Get-Date
 $taskArgs=$case.Args+@('-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-unattended','-nosplash','-NoSound','-stdout',"-abslog=$log")
 $p=Start-Process -FilePath $taskExe -ArgumentList $taskArgs -WindowStyle Hidden -PassThru
 if(!$p.WaitForExit(120000)){Stop-Process -Id $p.Id;throw "Timed out $($case.Name)"}
 if($p.ExitCode -ne 0){throw "Nonzero exit $($p.ExitCode) $($case.Name)"}
 if($Mode -eq 'tests') {
  $lines=(Select-String -LiteralPath $log -Pattern 'NR_.*COMPLETE|NR_.* FAIL ').Line
  $lines | Write-Output
  if(!$lines -or ($lines -match ' FAIL |failures=[1-9]')){throw "Failed $($case.Name)"}
 } else {
  $shot=Get-ChildItem (Join-Path $taskRoot 'Builds/Windows/NightRulesPrototype/Saved/Screenshots/Windows') -Filter '*.png' | Where-Object {$_.LastWriteTime -gt $started} | Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if(!$shot){throw "Missing capture $($case.Name)"}
  Copy-Item -LiteralPath $shot.FullName -Destination (Join-Path $taskOut ($case.Name+'.png'))
  Write-Output "CAPTURED $($case.Name)"
 }
}
