param([string]$Mode='tests',[string[]]$Only=@())
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
$taskExe=Join-Path $taskRoot 'Builds/Windows/NightRulesPrototype/Binaries/Win64/NightRulesPrototype.exe'
$taskOut=Join-Path $taskRoot 'Art/GeneratedProps/recent-assets-v1/runtime'
New-Item -ItemType Directory -Force -Path $taskOut | Out-Null
if($Mode -eq 'tests') {
 foreach($flag in @('NRRecentAssetsTest','NRArchitectureTest','NRInvestigationTest')) {
  $log=Join-Path $taskOut ($flag+'.log')
  $taskProcess=Start-Process -FilePath $taskExe -ArgumentList @(("-$flag"),'-RenderOffscreen','-windowed','-ResX=1280','-ResY=720','-unattended','-nosplash','-NoSound','-stdout',("-abslog=$log")) -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput ($log+'.stdout')
  if($taskProcess.ExitCode -ne 0) {throw "Failed $flag exit $taskProcess.ExitCode"}
  $matches=Select-String -LiteralPath $log -Pattern 'NR_.*COMPLETE|NR_.* FAIL '
  $matches.Line | Write-Output
  if(!$matches -or ($matches.Line -match ' FAIL |failures=[1-9]')) {throw "Failed $flag; inspect log"}
 }
} else {
 $views=@(
 @{Name='desk';Arg='-NRDeskPreview'},
 @{Name='drawer';Arg='-NRDrawerPreview'},
 @{Name='kitchen';Arg='-NRView=1200,-550,90,-17,-125'},
 @{Name='bathroom';Arg='-NRView=2350,-430,90,-17,-135'},
 @{Name='roof';Arg='-NRView=3100,-420,1050,-15,-90'},
 @{Name='exterior';Arg='-NRView=80,520,90,4,-100'},
 @{Name='resident';Arg='-NRView=865,-150,410,-4,90'}
 )
 $shotRoot=Join-Path $taskRoot 'Builds/Windows/NightRulesPrototype/Saved/Screenshots/Windows'
 if($Only.Count){$views=$views | Where-Object {$_.Name -in $Only}}
 foreach($view in $views) {
  $started=Get-Date
  $log=Join-Path $taskOut ($view.Name+'.log')
  $taskProcess=Start-Process -FilePath $taskExe -ArgumentList @($view.Arg,'-NROpenDoors','-RenderOffscreen','-windowed','-ResX=1600','-ResY=900','-unattended','-nosplash','-NoSound','-stdout',("-abslog=$log")) -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput ($log+'.stdout')
  if($taskProcess.ExitCode -ne 0){throw "Capture failed $($view.Name)"}
  $shot=Get-ChildItem $shotRoot -Filter '*.png' | Where-Object {$_.LastWriteTime -gt $started} | Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if(!$shot){throw "Missing screenshot $($view.Name)"}
  Copy-Item -LiteralPath $shot.FullName -Destination (Join-Path $taskOut ($view.Name+'.png'))
  Write-Output "CAPTURED $($view.Name)"
 }
}