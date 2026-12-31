$ErrorActionPreference = "Stop"
$root = "C:\Users\chevy\Documents\ChatGPT\NASCAR-26-v23.11.2026-20-Options\NASCAR26-Original-Trainer-source"
$gh = "C:\Program Files\GitHub CLI\gh.exe"
$cred = ("protocol=https`nhost=github.com`n`n" | git credential fill) -join "`n"
$env:GH_TOKEN = ($cred -split "`n" | Where-Object { $_ -like "password=*" }) -replace "password=", ""
$env:GH_HOST = "github.com"
Set-Location $root
git init -b main
git config user.name "mcst3rx"
git config user.email "mcst3rx@users.noreply.github.com"
git add -A
$staged = (git status --short | Measure-Object).Count
Write-Host "files staged: $staged"
git commit -m "Initial source: MCST3RX Race Control (NASCAR 26 / 25) original trainer, mock-only C++17 build"
$desc = "Original source for MCST3RX Race Control - NASCAR 26 / NASCAR 25 trainer (C++17, mock-only build). 20 options for N26, 18 for N25."
& $gh repo create mcst3rx/NASCAR26-Original-Trainer-source --public --source . --remote origin --push --description $desc
git log --oneline -1
& $gh repo view mcst3rx/NASCAR26-Original-Trainer-source --json name,visibility,url --jq '"\(.name) \(.visibility) \(.url)"'