#!/bin/bash

# menu.sh - Menu interativo para a suíte de benchmarks da libsml

# Cores
BLUE='\033[0;34m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Função para exibir o cabeçalho
show_header() {
    clear
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}    libsml Benchmark Suite v1.0         ${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo
}

# Função para o benchmark rápido
run_quick_benchmark() {
    echo -e "${GREEN}Executando o Benchmark Abrangente...${NC}"
    make bench-suite
    echo
    echo "Pressione qualquer tecla para voltar ao menu..."
    read -n 1
}

# Função para placeholders
show_todo() {
    echo -e "${YELLOW}Funcionalidade ainda não implementada.${NC}"
    echo
    echo "Pressione qualquer tecla para voltar ao menu..."
    read -n 1
}


# Loop principal do menu
while true; do
    show_header
    echo "Escolha uma opção:"
    echo "  1. Benchmark Abrangente (4 níveis)"
    echo "  2. Comparação Completa vs RDKit"
    echo "  3. Perfil de Memória (Valgrind)"
    echo "  4. Gerar Relatório LaTeX"
    echo "  5. Sair"
    echo

    read -p "Opção [1-5]: " choice

    case $choice in
        1)
            run_quick_benchmark
            ;;
        2)
            show_todo
            ;;
        3)
            show_todo
            ;;
        4)
            show_todo
            ;;
        5)
            echo "Saindo..."
            exit 0
            ;;
        *)
            echo -e "${YELLOW}Opção inválida. Tente novamente.${NC}"
            sleep 1
            ;;
    esac
done
