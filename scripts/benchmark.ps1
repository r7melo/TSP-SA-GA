param(
    [string]$ResultsDir = "data",
    [int]$MaxCities = 500,
    [int]$Runs = 10,
    [int]$MaxParallel = [Environment]::ProcessorCount
)

$ErrorActionPreference = "Stop"

$DataDir = "data\in"
$OutDir = "data\out"
$InfoCsv = "data\vlsi_info.csv"

# Garante que o gcc da WinLibs esteja disponível mesmo fora do PATH
$GccBin = "C:\Users\romar\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
if (-not (Get-Command gcc -ErrorAction SilentlyContinue) -and (Test-Path "$GccBin\gcc.exe")) {
    $env:PATH = "$GccBin;$env:PATH"
}

if (-not (Test-Path $InfoCsv)) {
    Write-Error "Arquivo $InfoCsv não encontrado. Script cancelado."
    exit 1
}

New-Item -ItemType Directory -Force -Path $OutDir, $ResultsDir | Out-Null

$Common = @("sources\logger.c", "sources\path.c", "sources\tour.c", "sources\tsp.c")
$GaSrcs = @("sources\genetic_algorithm.c")
$Algorithms = @("sa", "ga-ox", "ga-cx", "ga-gnx", "ga-pmx")

Write-Host "Processadores logicos detectados: $([Environment]::ProcessorCount) | Paralelismo ativo: $MaxParallel"
Write-Host "Compilando os algoritmos..."
& gcc -O3 -Iheads sa.c sources\simulated_annealing.c @Common -lm -o sa.exe
& gcc -O3 -Iheads ga_ox.c sources\genetic_algorithm_ox.c @GaSrcs @Common -lm -o ga-ox.exe
& gcc -O3 -Iheads ga_cx.c sources\genetic_algorithm_cx.c @GaSrcs @Common -lm -o ga-cx.exe
& gcc -O3 -Iheads ga_gnx.c sources\genetic_algorithm_gnx.c @GaSrcs @Common -lm -o ga-gnx.exe
& gcc -O3 -Iheads ga_pmx.c sources\genetic_algorithm_pmx.c @GaSrcs @Common -lm -o ga-pmx.exe
Write-Host "Todos os algoritmos compilados!"

# Carrega os melhores conhecidos
$MelhorMap = @{}
Import-Csv -Path $InfoCsv | ForEach-Object {
    $num = $_.numero.Trim()
    $tour = ($_.tour -replace '\.', '').Trim()
    if ($num) { $MelhorMap[$num] = $tour }
}

# Prepara as pastas e cabeçalhos CSV de cada algoritmo
$CsvMap = @{}
foreach ($algo in $Algorithms) {
    $algoOutDir = Join-Path $OutDir $algo
    New-Item -ItemType Directory -Force -Path $algoOutDir | Out-Null

    $csvPath = Join-Path $ResultsDir "results_${algo}.csv"
    "Instancia,Execucao,MelhorConhecido,MeuResultado,GapPercent,TempoMs" | Set-Content -Path $csvPath -Encoding UTF8
    $CsvMap[$algo] = $csvPath
}

# Monta a fila de todas as tarefas (algoritmo x instância x execução)
$Arquivos = Get-ChildItem -Path $DataDir -Filter "*.tsp" -File |
    Where-Object { [int]($_.BaseName) -le $MaxCities } |
    Sort-Object { [int]($_.BaseName) }

$Queue = New-Object System.Collections.Generic.Queue[object]
foreach ($algo in $Algorithms) {
    $exePath = (Resolve-Path ".\${algo}.exe").Path
    $algoOutDir = (Resolve-Path (Join-Path $OutDir $algo)).Path
    foreach ($arq in $Arquivos) {
        $numero = $arq.BaseName
        $melhor = $MelhorMap[$numero]
        for ($run = 1; $run -le $Runs; $run++) {
            $Queue.Enqueue([PSCustomObject]@{
                Algo       = $algo
                ExePath    = $exePath
                Numero     = $numero
                NomeBase   = $arq.Name
                Entrada    = $arq.FullName
                Saida      = Join-Path $algoOutDir "${numero}_run${run}.tsp.tour"
                Run        = $run
                Melhor     = $melhor
            })
        }
    }
}

$Total = $Queue.Count
$Completed = 0
Write-Host "Total de tarefas na fila: $Total (ate $MaxCities cidades, $Runs execucoes por instancia)"

# Pool de slots fixos (1 slot = 1 núcleo lógico)
$Slots = New-Object object[] $MaxParallel
$GlobalTimer = [System.Diagnostics.Stopwatch]::StartNew()

function Start-BenchmarkTask($task, [int]$slotIndex) {
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = "cmd.exe"
    $psi.Arguments = "/c `"`"$($task.ExePath)`" < `"$($task.Entrada)`" > `"$($task.Saida)`"`""
    $psi.UseShellExecute = $false
    $psi.CreateNoWindow = $true

    $proc = New-Object System.Diagnostics.Process
    $proc.StartInfo = $psi
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    [void]$proc.Start()

    # Fixa o processo no núcleo correspondente ao slot (para até 64 núcleos)
    if ($slotIndex -lt 64) {
        try {
            $proc.ProcessorAffinity = [IntPtr]([int64]1 -shl $slotIndex)
        } catch {
            # Ignora caso o SO não permita alterar afinidade
        }
    }

    return [PSCustomObject]@{
        Task    = $task
        Process = $proc
        Timer   = $sw
        Slot    = $slotIndex
    }
}

function Complete-BenchmarkTask($entry) {
    $entry.Timer.Stop()
    $task = $entry.Task
    $tempoMs = $entry.Timer.Elapsed.TotalMilliseconds.ToString("F2", [System.Globalization.CultureInfo]::InvariantCulture)

    $custo = $null
    if (Test-Path $task.Saida) {
        $linha = Select-String -Path $task.Saida -Pattern "TOTAL_WEIGHT" | Select-Object -First 1
        if ($linha -and $linha.Line -match '[0-9]+(\.[0-9]+)?') {
            $custo = $matches[0]
        }
    }

    $custoStr = if ($custo) { $custo } else { "N/A" }
    $melhorStr = if ($task.Melhor) { $task.Melhor } else { "N/A" }
    $gapPercent = "N/A"

    if ($task.Melhor -and $custo) {
        $cVal = [double]::Parse($custo, [System.Globalization.CultureInfo]::InvariantCulture)
        $mVal = [double]::Parse($task.Melhor, [System.Globalization.CultureInfo]::InvariantCulture)
        if ($mVal -ne 0) {
            $gapPercent = ((($cVal - $mVal) / $mVal) * 100).ToString("F4", [System.Globalization.CultureInfo]::InvariantCulture)
        }
    }

    $line = "$($task.Numero),$($task.Run),$melhorStr,$custoStr,$gapPercent,$tempoMs"
    Add-Content -Path $CsvMap[$task.Algo] -Value $line -Encoding UTF8
    $entry.Process.Dispose()

    $script:Completed++
    Write-Host "[$script:Completed/$Total | Core $($entry.Slot)] $($task.Algo) | $($task.NomeBase) | Run $($task.Run)/$Runs | ${tempoMs}ms | Meu: $custoStr | Gap: $gapPercent%"
}

try {
    while ($Queue.Count -gt 0 -or ($Slots | Where-Object { $_ -ne $null }).Count -gt 0) {
        for ($i = 0; $i -lt $MaxParallel; $i++) {
            # Finaliza slot se o processo terminou
            if ($null -ne $Slots[$i] -and $Slots[$i].Process.HasExited) {
                Complete-BenchmarkTask $Slots[$i]
                $Slots[$i] = $null
            }

            # Inicia próxima tarefa no slot livre
            if ($null -eq $Slots[$i] -and $Queue.Count -gt 0) {
                $nextTask = $Queue.Dequeue()
                $Slots[$i] = Start-BenchmarkTask -task $nextTask -slotIndex $i
            }
        }
        Start-Sleep -Milliseconds 50
    }
}
finally {
    # Se você cancelar com Ctrl+C, encerra processos ainda abertos
    foreach ($entry in $Slots) {
        if ($null -ne $entry -and -not $entry.Process.HasExited) {
            try { $entry.Process.Kill() } catch {}
            $entry.Process.Dispose()
        }
    }
}

$GlobalTimer.Stop()
$totalSec = $GlobalTimer.Elapsed.TotalSeconds.ToString("F2", [System.Globalization.CultureInfo]::InvariantCulture)
Write-Host ""
Write-Host "Todos os benchmarks concluídos em ${totalSec}s! CSVs salvos em $ResultsDir\"