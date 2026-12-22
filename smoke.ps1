param([string]$Bin="$PSScriptRoot\release")
$ErrorActionPreference='Stop'
$Bin=(Resolve-Path $Bin).Path
$dir=New-Item -ItemType Directory -Path (Join-Path $Bin ([guid]::NewGuid().ToString()))
Push-Location $dir.FullName
try {
    foreach($phase in 1,2){
        $server=Start-Process "$Bin\stack_server.exe" -ArgumentList '127.0.0.1','--test' -WorkingDirectory $dir.FullName -WindowStyle Hidden -PassThru
        try{
            Start-Sleep -Milliseconds 600
            if($server.HasExited){throw 'Test server unavailable'}
            if($phase -eq 1){ & "$Bin\check_network.exe" }else{ & "$Bin\check_network.exe" restart }
            if($LASTEXITCODE){throw "Network test failed $LASTEXITCODE"}
        }finally{
            if(!$server.HasExited){$server.Kill();$server.WaitForExit()}
        }
    }
}finally{Pop-Location}
