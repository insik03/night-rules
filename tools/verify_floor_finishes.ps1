param([switch]$Editor,[switch]$Test,[string]$Only='')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
$taskOut=Join-Path $taskRoot 'Art/EnvironmentConcepts/floor-material-runtime-20261209'
New-Item -ItemType Directory -Force -Path $taskOut | Out-Null
$taskExe=Join-Path $taskRoot 'Builds/Windows/NightRulesPrototype/Binaries/Win64/NightRulesPrototype.exe'
$taskStart=@();$taskShots=Join-Path $taskRoot 'Builds/Windows/NightRulesPrototype/Saved/Screenshots/Windows'
if($Editor){$taskExe='C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe';$taskStart=@((Join-Path $taskRoot 'NightRulesPrototype/NightRulesPrototype.uproject'),'-game');$taskShots=Join-Path $taskRoot 'NightRulesPrototype/Saved/Screenshots/WindowsEditor'}
$cases=@(@{Name='floor-1';Arg='-NRView=800,-135,90,-32,0'},@{Name='floor-2';Arg='-NRView=800,-135,410,-32,0'},@{Name='floor-3';Arg='-NRView=800,-135,730,-32,0'},@{Name='storage-floor';Arg='-NRRepairedReview -NRRepairMap -NRRepairOpen'})
if($Test){$cases=@(@{Name='floor-test';Arg='-NRArchitectureTest'})}
if($Only){$cases=$cases | Where-Object {$_.Name -eq $Only}}
foreach($c in $cases){
 $log=Join-Path $taskOut ($c.Name+'.log');$start=Get-Date
 $arguments=$taskStart+@($c.Arg,'-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-unattended','-nosplash','-NoSound','-stdout',"-abslog=$log")
 $p=Start-Process -FilePath $taskExe -ArgumentList $arguments -WindowStyle Hidden -PassThru
 if(!$p.WaitForExit(120000)){Stop-Process -Id $p.Id;throw 'Floor check timed out'}
 if($p.ExitCode -ne 0){throw "Failed $($c.Name) exit $($p.ExitCode)"}
 if(Select-String -LiteralPath $log -Pattern 'FLOOR_FINISH_MISSING|Failed to compile Material|error X[0-9]|NR_ARCHITECTURE FAIL' -Quiet){throw 'Floor verification log has errors'}
 if($Test){
  $result=(Select-String -LiteralPath $log -Pattern 'NR_ARCHITECTURE_COMPLETE failures=0').Line
  if(!$result){throw 'Missing test completion'}
  $result|Write-Output
 }else{
  $shot=Get-ChildItem $taskShots -Filter '*.png' | Where-Object {$_.LastWriteTime -gt $start} | Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if(!$shot){throw "Missing screenshot $($c.Name)"}
  Copy-Item -LiteralPath $shot.FullName -Destination (Join-Path $taskOut ($c.Name+'.png'))
  Write-Output "CAPTURED $($c.Name)"
 }
}
