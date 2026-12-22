$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force release\docs | Out-Null
$style=@"
<meta charset="utf-8"><meta name="viewport" content="width=device-width">
<style>
body{max-width:980px;margin:40px auto;padding:0 24px;color:#182641;font:17px/1.6 "Segoe UI",sans-serif}
nav{display:flex;flex-wrap:wrap;gap:24px;padding:14px;background:#102744;border-radius:8px}nav a{color:#96f4d0}
h1,h2,h3{line-height:1.2;color:#123963}h2{border-top:2px solid #42b49d;padding-top:18px;margin-top:38px}
table{width:100%;border-collapse:collapse;font-size:16px}th,td{text-align:left;vertical-align:top;padding:9px;border-bottom:1px solid #c3d6e0}
th{background:#e8f4f3}pre{background:#102744;color:#c4fce9;padding:16px;white-space:pre-wrap;overflow-wrap:anywhere}
code{font:15px Consolas,monospace}a{color:#05635c}
</style><nav><a href="README.html">Игра</a><a href="PROTOCOL.html">Протокол</a><a href="DEFENSE.html">Защита</a><a href="COMMITS.html">Коммиты</a></nav>
"@
foreach($page in 'README','PROTOCOL','DEFENSE','COMMITS'){
    if($page -eq 'COMMITS'){
        $log=(git log --date=iso --pretty=format:"%h  %ad  %an%n%s%n" | Out-String)
        $html='<h1>Локальная история Git</h1><pre>'+[Net.WebUtility]::HtmlEncode($log)+'</pre>'
    }else{
        $html=(ConvertFrom-Markdown -Path "$page.md").Html.Replace('.md"', '.html"')
    }
    "<!doctype html><html lang='ru'><head><meta charset='utf-8'><title>Stack Shift / $page</title></head><body>$style$html</body></html>" | Set-Content "release\docs\$page.html" -Encoding utf8
}
