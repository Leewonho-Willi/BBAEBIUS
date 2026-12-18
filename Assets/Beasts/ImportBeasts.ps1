param(
    [Parameter(Mandatory=$true)][string] $Editor,
    [Parameter(Mandatory=$true)][string] $Project,
    [switch] $VerifyOnly
)
$ErrorActionPreference='Stop'
$Cmd=(Resolve-Path -LiteralPath $Editor).Path
$Game=(Resolve-Path -LiteralPath $Project).Path
$Script=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot 'ImportBeasts.py')).Path
$Folder=Split-Path -Parent $Game
if ((Split-Path -Leaf $Cmd) -ne 'UnrealEditor-Cmd.exe' -or [IO.Path]::GetExtension($Game) -ne '.uproject') {
    throw 'Pass the full paths to UE 5.9 UnrealEditor-Cmd.exe and the .uproject file.'
}
if (!$VerifyOnly -and !(Test-Path -LiteralPath "$Folder\ArtSource\Beasts")) {
    throw 'Place the source FBX and PNG files under ArtSource\Beasts first.'
}
$LogDir=Join-Path $Folder 'Saved\Logs'
[void][System.IO.Directory]::CreateDirectory($LogDir)
$Log=Join-Path $LogDir ('Beasts-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '.log')
$Options=@(
    ('"'+$Game+'"'), '-run=pythonscript', ('-script="'+$Script+'"'),
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False',
    '-NoSound','-nullrhi','-NoP4','-NoSplash','-Unattended','-NoLiveCoding',
    '-NoAnalytics','-NoCrashReports','-NoShaderCompile','-CoreLimit=5',
    '-utf8output','-nosaveconfig',('-abslog="'+$Log+'"')
)
$Original=$env:BEAST_VERIFY
try {
    $env:BEAST_VERIFY=if ($VerifyOnly) {'1'} else {'0'}
    $Proc=Start-Process -FilePath $Cmd -WorkingDirectory $Folder -ArgumentList $Options -WindowStyle Hidden -Wait -PassThru
    if ($Proc.ExitCode -ne 0 -or !(Select-String -LiteralPath $Log -Pattern 'LogPython: BEAST_CHECK_OK' -Quiet)) {
        Select-String -LiteralPath $Log -Pattern 'Error:|Fatal error:' | Select-Object -Last 12 | ForEach-Object Line
        throw "Unreal validation failed. Inspect $Log"
    }
    Select-String -LiteralPath $Log -Pattern 'LogPython: BEAST' | ForEach-Object Line
    Write-Output "Report: $Folder\Saved\BeastsImport.json"
}
finally {
    $env:BEAST_VERIFY=$Original
}
