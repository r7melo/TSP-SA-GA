#!/usr/bin/env bash
set -euo pipefail

DATA_DIR="${DATA_DIR:-data/in}"
OUT_DIR="${OUT_DIR:-data/out}"
RESULTS_DIR="${RESULTS_DIR:-data}"
INFO_CSV="${INFO_CSV:-data/vlsi_info.csv}"
RUNS="${RUNS:-10}"
JOBS="${JOBS:-$(nproc)}"

mkdir -p "$OUT_DIR" "$RESULTS_DIR"

if [[ ! -f "$INFO_CSV" ]]; then
    echo "ERRO: $INFO_CSV não encontrado."
    exit 1
fi

# Limpa arquivos temporários de execuções interrompidas
find "$OUT_DIR" -type f -name "*.tmp" -delete 2>/dev/null || true

# Encerramento limpo ao receber SIGTERM/SIGINT (docker compose stop)
cleanup() {
    echo ""
    echo "[PARANDO] Encerrando processos ativos com segurança... Progresso salvo em $RESULTS_DIR/"
    pkill -TERM -P $$ 2>/dev/null || true
    wait 2>/dev/null || true
    exit 130
}
trap cleanup SIGINT SIGTERM

ALGORITHMS=("sa" "ga-ox" "ga-cx" "ga-gnx" "ga-pmx")

# Mapa numero -> melhor conhecido (remove pontos de milhar)
declare -A MELHOR_MAP
while IFS=',' read -r num _nome _gap _bound tour _fonte; do
    num="${num//\"/}"
    tour="${tour//\"/}"
    num="${num//[[:space:]]/}"
    tour="${tour//./}"
    tour="${tour//[[:space:]]/}"
    [[ -n "$num" && "$num" != "numero" ]] && MELHOR_MAP["$num"]="$tour"
done < "$INFO_CSV"

# Prepara pastas e cabeçalhos CSV (nunca sobrescreve progresso existente)
for algo in "${ALGORITHMS[@]}"; do
    mkdir -p "$OUT_DIR/$algo"
    csv="$RESULTS_DIR/results_${algo}.csv"
    if [[ ! -f "$csv" ]]; then
        echo "Instancia,Execucao,MelhorConhecido,MeuResultado,GapPercent,TempoMs" > "$csv"
    fi
done

run_task() {
    local algo="$1"
    local arq="$2"
    local run="$3"
    local melhor="${4:-}"

    local nome_base numero saida tmp_saida csv lockfile
    nome_base="$(basename "$arq")"
    numero="${nome_base%.tsp}"
    saida="$OUT_DIR/$algo/${numero}_run${run}.tsp.tour"
    tmp_saida="${saida}.tmp"
    csv="$RESULTS_DIR/results_${algo}.csv"
    lockfile="$RESULTS_DIR/.lock_${algo}"

    # Retomada: pula se já estiver registrado no CSV e com .tour válido
    if [[ -s "$saida" ]] && grep -q "^${numero},${run}," "$csv" 2>/dev/null; then
        return 0
    fi

    local t0 t1 tempo_ms custo gap
    t0=$(date +%s%3N)

    if ! "./bin/${algo}" < "$arq" > "$tmp_saida"; then
        rm -f "$tmp_saida"
        echo "[ERRO] $algo | $nome_base | Run ${run}/${RUNS} falhou e será tentada na próxima retomada." >&2
        return 0
    fi

    t1=$(date +%s%3N)
    tempo_ms=$((t1 - t0))

    # Só confirma o arquivo final após o término com sucesso
    mv "$tmp_saida" "$saida"

    custo=$(grep -m1 "TOTAL_WEIGHT" "$saida" | grep -oE '[0-9]+(\.[0-9]+)?' || true)
    [[ -z "$custo" ]] && custo="N/A"
    [[ -z "$melhor" ]] && melhor="N/A"

    if [[ "$melhor" =~ ^[0-9]+(\.[0-9]+)?$ && "$custo" =~ ^[0-9]+(\.[0-9]+)?$ ]]; then
        gap=$(awk -v c="$custo" -v m="$melhor" 'BEGIN { if (m > 0) printf "%.4f", ((c - m) / m) * 100; else print "N/A" }')
    else
        gap="N/A"
    fi

    (
        flock 200
        if ! grep -q "^${numero},${run}," "$csv" 2>/dev/null; then
            echo "${numero},${run},${melhor},${custo},${gap},${tempo_ms}" >> "$csv"
        fi
    ) 200>"$lockfile"

    echo "[OK] $algo | $nome_base | Run ${run}/${RUNS} | ${tempo_ms}ms | Meu: $custo | Gap: ${gap}%"
}

export -f run_task
export OUT_DIR RESULTS_DIR RUNS

mapfile -t ARQUIVOS < <(find "$DATA_DIR" -maxdepth 1 -name "*.tsp" -printf "%f\n" | sort -V | sed "s|^|$DATA_DIR/|")

TOTAL=$(( ${#ALGORITHMS[@]} * ${#ARQUIVOS[@]} * RUNS ))
JA_FEITAS=0
for algo in "${ALGORITHMS[@]}"; do
    csv="$RESULTS_DIR/results_${algo}.csv"
    linhas=$(tail -n +2 "$csv" 2>/dev/null | wc -l || echo 0)
    JA_FEITAS=$((JA_FEITAS + linhas))
done
RESTANTES=$((TOTAL - JA_FEITAS))

echo "=========================================="
echo "Benchmark TSP (com retomada automática)"
echo "Núcleos usados (JOBS): $JOBS"
echo "Instâncias: ${#ARQUIVOS[@]} | Runs/instância: $RUNS"
echo "Total: $TOTAL | Já registradas: $JA_FEITAS | Restantes aprox.: $RESTANTES"
echo "=========================================="

{
    for algo in "${ALGORITHMS[@]}"; do
        for arq in "${ARQUIVOS[@]}"; do
            numero="$(basename "$arq" .tsp)"
            melhor="${MELHOR_MAP[$numero]:-}"
            for ((run=1; run<=RUNS; run++)); do
                printf '%s\0%s\0%s\0%s\0' "$algo" "$arq" "$run" "$melhor"
            done
        done
    done
} | xargs -0 -n 4 -P "$JOBS" bash -c 'run_task "$@"' _

echo "=========================================="
echo "Benchmark completo! CSVs em $RESULTS_DIR/"
echo "=========================================="
