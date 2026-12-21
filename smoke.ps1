$ErrorActionPreference='Stop'
$server=Start-Process "$PSScriptRoot\build\stack_server.exe" -WorkingDirectory "$PSScriptRoot\build" -WindowStyle Hidden -PassThru
$peers=@()
function Send-Line($peer,$line){
    $bytes=[Text.Encoding]::ASCII.GetBytes("$line`n")
    if($peer.Socket.Send($bytes) -ne $bytes.Length){throw 'Short write'}
}
function Read-Match($peer,$pattern){
    for($i=0;$i -lt 25;$i++){
        $line=$peer.Reader.ReadLine()
        if(!$line){throw 'Disconnected'}
        if($line -match $pattern){return $line}
    }
    throw "Expected $pattern, received $line"
}
try {
    Start-Sleep -Milliseconds 400
    if($server.HasExited){throw 'Server unavailable'}
    foreach($i in 1..4){
        $socket=[Net.Sockets.Socket]::new([Net.Sockets.AddressFamily]::InterNetwork,[Net.Sockets.SocketType]::Stream,[Net.Sockets.ProtocolType]::Tcp)
        $socket.ReceiveTimeout=3000
        $socket.Connect('127.0.0.1',39183)
        $peers+=@{Socket=$socket; Reader=[IO.StreamReader]::new([Net.Sockets.NetworkStream]::new($socket))}
    }
    Send-Line $peers[0] 'JOIN 0 Ada'
    Read-Match $peers[0] '^GAME 0 0 1 '
    Send-Line $peers[1] 'JOIN 0 Max'
    Send-Line $peers[2] 'BOT 1 Eve 3'
    Send-Line $peers[3] 'WATCH 0 Rex'
    Read-Match $peers[1] '^GAME 0 1 2 '
    Send-Line $peers[0] "KEY 2`nKEY 0`nSAY hello"
    Read-Match $peers[3] '^GAME 0 -1 2 Ada Max \d+ 1 0 .*Ada> hello$'
    Read-Match $peers[2] '^GAME 1 0 2 Eve CPU-HARD \d+ 0 0 .* -$'
    Send-Line $peers[1] 'EXIT'
    Read-Match $peers[0] '^LOBBY 0 2 '
    Read-Match $peers[3] '^LOBBY 0 2 '
    'OK'
} finally {
    foreach($p in $peers){$p.Socket.Dispose()}
    if(!$server.HasExited){$server.Kill()}
}
