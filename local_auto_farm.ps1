$RepoRoot = "C:\Users\Oppayao\Desktop\bot\78638172381"
$ExportDir = "C:\Users\Oppayao\Desktop\bot\best_hpp"

Set-Location $RepoRoot
New-Item -ItemType Directory -Force -Path $ExportDir | Out-Null

powercfg -change -standby-timeout-ac 0

Write-Host "[*] Local 30-min auto-farm started (Ryzen 5 7600X). Press Ctrl+C to stop." -ForegroundColor Cyan

$round = 0
while ($true) {
    $round++
    $now = Get-Date -Format "HH:mm:ss"
    Write-Host "`n=======================================================" -ForegroundColor DarkGray
    Write-Host "[$now] ROUND #$round | Running evolution for 30 minutes..." -ForegroundColor Green

    $beforeHashes = @{}
    Get-ChildItem "$RepoRoot\include\*_kernels.hpp" -ErrorAction SilentlyContinue | ForEach-Object {
        $beforeHashes[$_.Name] = (Get-FileHash $_.FullName -Algorithm SHA256).Hash
    }

    python scripts/farm.py --minutes 30

    $updatedCount = 0
    Get-ChildItem "$RepoRoot\include\*_kernels.hpp" -ErrorAction SilentlyContinue | ForEach-Object {
        $newHash = (Get-FileHash $_.FullName -Algorithm SHA256).Hash
        if ($beforeHashes[$_.Name] -ne $newHash) {
            Copy-Item $_.FullName -Destination "$ExportDir\$($_.Name)" -Force
            Write-Host "[+] NEW RECORD! Copied to $ExportDir\$($_.Name)" -ForegroundColor Yellow
            $updatedCount++
        }
    }

    if ($updatedCount -gt 0) {
        Write-Host "[*] Updated $updatedCount kernel(s) in this 30m round. Syncing with GitHub..." -ForegroundColor Cyan
        git pull --rebase --autostash
        git add include/ hall_of_fame.json best_meta_genome.json farm_state.json README.md BENCHMARKS.md assets/
        git commit -m "perf(zen4): local 30m farm found $updatedCount improved kernel(s)"
        git push
    } else {
        Write-Host "[-] No records beaten in this 30m round. Starting next cycle..." -ForegroundColor Gray
    }
}
