#!/bin/bash
# Script de Teste Progressivo de Batch Size
# Testa batch scaling de 10k até 30k com monitoramento de recursos

set -e

# Configurações
BENCHMARK_BIN="./src/benchmark_hybrid_full"
DATASET="../datasets/chembl/chembl_smiles_only.txt"
TEST_SIZE=100000  # Testar com 100k moléculas (seguro)
BATCH_SIZES=(10000 15000 20000 25000 30000)
RESULTS_DIR="./batch_scaling_results"

# Cores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Criar diretório de resultados
mkdir -p "$RESULTS_DIR"
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
LOG_FILE="$RESULTS_DIR/batch_scaling_${TIMESTAMP}.log"

echo "=== LIBSML Batch Scaling Test ===" | tee "$LOG_FILE"
echo "Timestamp: $(date)" | tee -a "$LOG_FILE"
echo "Test Size: $TEST_SIZE molecules" | tee -a "$LOG_FILE"
echo "Batch Sizes: ${BATCH_SIZES[@]}" | tee -a "$LOG_FILE"
echo "" | tee -a "$LOG_FILE"

# Verificar se dataset existe
if [ ! -f "$DATASET" ]; then
    echo -e "${RED}ERROR: Dataset not found at $DATASET${NC}" | tee -a "$LOG_FILE"
    exit 1
fi

# Verificar se benchmark foi compilado
if [ ! -f "$BENCHMARK_BIN" ]; then
    echo -e "${YELLOW}Benchmark not found. Compiling...${NC}" | tee -a "$LOG_FILE"
    make benchmark_hybrid_full || {
        echo -e "${RED}ERROR: Failed to compile benchmark${NC}" | tee -a "$LOG_FILE"
        exit 1
    }
fi

# Função para obter uso de memória
get_memory_stats() {
    local label="$1"
    echo "--- Memory Stats ($label) ---" >> "$LOG_FILE"
    free -h | tee -a "$LOG_FILE"

    # Salvar detalhes numéricos para análise
    local mem_info=$(free -m | grep "Mem:")
    local total=$(echo "$mem_info" | awk '{print $2}')
    local used=$(echo "$mem_info" | awk '{print $3}')
    local free=$(echo "$mem_info" | awk '{print $4}')
    local percent=$((used * 100 / total))

    echo "Memory Usage: $used MB / $total MB ($percent%)" | tee -a "$LOG_FILE"
}

# Função para obter temperatura APU
get_apu_temp() {
    local temp_file=$(find /sys/class/hwmon -name "temp*_input" 2>/dev/null | head -1)
    if [ -n "$temp_file" ]; then
        local temp_raw=$(cat "$temp_file")
        local temp_c=$((temp_raw / 1000))
        echo "APU Temperature: ${temp_c}°C" | tee -a "$LOG_FILE"

        if [ "$temp_c" -gt 85 ]; then
            echo -e "${YELLOW}WARNING: High temperature detected. Throttling likely.${NC}" | tee -a "$LOG_FILE"
        fi

        return "$temp_c"
    else
        echo "APU Temperature: N/A (hwmon not available)" >> "$LOG_FILE"
        return 0
    fi
}

# Função para verificar OOM killer
check_oom() {
    if dmesg | tail -20 | grep -q "Out of memory\|oom-killer"; then
        echo -e "${RED}OOM KILLER DETECTED!${NC}" | tee -a "$LOG_FILE"
        dmesg | tail -20 | grep -A 5 "oom-killer" >> "$LOG_FILE"
        return 1
    fi
    return 0
}

# Loop de testes
echo "Starting batch scaling tests..." | tee -a "$LOG_FILE"
echo "" | tee -a "$LOG_FILE"

for BATCH in "${BATCH_SIZES[@]}"; do
    echo -e "${GREEN}========================================${NC}" | tee -a "$LOG_FILE"
    echo -e "${GREEN}Testing batch size: $BATCH${NC}" | tee -a "$LOG_FILE"
    echo -e "${GREEN}========================================${NC}" | tee -a "$LOG_FILE"

    # Memória antes do teste
    get_memory_stats "BEFORE batch=$BATCH"
    get_apu_temp

    # Executar benchmark
    echo "Running benchmark..." | tee -a "$LOG_FILE"
    RESULT_FILE="$RESULTS_DIR/batch_${BATCH}_${TIMESTAMP}.txt"

    if head -n "$TEST_SIZE" "$DATASET" | "$BENCHMARK_BIN" --batch-size "$BATCH" > "$RESULT_FILE" 2>&1; then
        echo -e "${GREEN}SUCCESS${NC}" | tee -a "$LOG_FILE"

        # Extrair métricas do resultado
        THROUGHPUT=$(grep "Throughput:" "$RESULT_FILE" | awk '{print $2, $3}')
        TOTAL_TIME=$(grep "Total Time:" "$RESULT_FILE" | awk '{print $3, $4}')

        echo "  Throughput: $THROUGHPUT" | tee -a "$LOG_FILE"
        echo "  Total Time: $TOTAL_TIME" | tee -a "$LOG_FILE"

        # Mostrar breakdown do profiling
        echo "" >> "$LOG_FILE"
        grep -A 7 "PROFILING BREAKDOWN" "$RESULT_FILE" >> "$LOG_FILE"
        echo "" >> "$LOG_FILE"
    else
        echo -e "${RED}FAILED${NC}" | tee -a "$LOG_FILE"
        echo "Error output:" | tee -a "$LOG_FILE"
        tail -20 "$RESULT_FILE" | tee -a "$LOG_FILE"
    fi

    # Memória depois do teste
    get_memory_stats "AFTER batch=$BATCH"
    get_apu_temp

    # Verificar OOM killer
    if ! check_oom; then
        echo -e "${RED}OOM detected at batch=$BATCH. Stopping tests.${NC}" | tee -a "$LOG_FILE"
        break
    fi

    echo "" | tee -a "$LOG_FILE"

    # Cooldown entre testes (permitir GPU cooldown e garbage collection)
    echo "Cooldown (5s)..." | tee -a "$LOG_FILE"
    sleep 5
done

echo "" | tee -a "$LOG_FILE"
echo "=== Test Summary ===" | tee -a "$LOG_FILE"
echo "Results saved to: $RESULTS_DIR" | tee -a "$LOG_FILE"
echo "Log file: $LOG_FILE" | tee -a "$LOG_FILE"

# Gerar resumo comparativo
echo "" | tee -a "$LOG_FILE"
echo "=== Performance Comparison ===" | tee -a "$LOG_FILE"
printf "%-12s %-20s %-15s\n" "Batch Size" "Throughput" "Total Time" | tee -a "$LOG_FILE"
printf "%-12s %-20s %-15s\n" "----------" "----------" "----------" | tee -a "$LOG_FILE"

for BATCH in "${BATCH_SIZES[@]}"; do
    RESULT_FILE="$RESULTS_DIR/batch_${BATCH}_${TIMESTAMP}.txt"
    if [ -f "$RESULT_FILE" ]; then
        THROUGHPUT=$(grep "Throughput:" "$RESULT_FILE" | awk '{print $2, $3}')
        TOTAL_TIME=$(grep "Total Time:" "$RESULT_FILE" | awk '{print $3, $4}')
        printf "%-12s %-20s %-15s\n" "$BATCH" "$THROUGHPUT" "$TOTAL_TIME" | tee -a "$LOG_FILE"
    fi
done

echo "" | tee -a "$LOG_FILE"
echo -e "${GREEN}Test completed successfully!${NC}" | tee -a "$LOG_FILE"
