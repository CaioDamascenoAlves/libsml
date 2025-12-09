#!/bin/bash
# Script de compilação da tese libsml
# Uso: ./compile.sh [clean|quick|full]

set -e

THESIS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MAIN_FILE="main"

# Cores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Função para imprimir com cores
print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Função para limpar arquivos auxiliares
clean() {
    print_info "Limpando arquivos auxiliares..."
    rm -f *.aux *.log *.out *.toc *.bbl *.blg *.fdb_latexmk *.fls *.synctex.gz
    rm -f chapters/*.aux
    print_success "Arquivos auxiliares removidos"
}

# Compilação rápida (sem bibliografia)
compile_quick() {
    print_info "Compilação rápida (sem bibliografia)..."
    pdflatex -interaction=nonstopmode -file-line-error "${MAIN_FILE}.tex" || {
        print_error "Erro na compilação"
        return 1
    }
    print_success "Compilação rápida concluída"
}

# Compilação completa (com bibliografia)
compile_full() {
    print_info "Compilação completa (pdflatex → bibtex → pdflatex × 2)..."
    
    print_info "Passo 1/4: pdflatex (primeira passagem)..."
    pdflatex -interaction=nonstopmode -file-line-error "${MAIN_FILE}.tex" > /dev/null || {
        print_error "Erro na primeira passagem do pdflatex"
        return 1
    }
    
    print_info "Passo 2/4: bibtex..."
    bibtex "${MAIN_FILE}" > /dev/null 2>&1 || {
        print_warning "Alguns avisos do BibTeX (pode ser normal)"
    }
    
    print_info "Passo 3/4: pdflatex (segunda passagem)..."
    pdflatex -interaction=nonstopmode -file-line-error "${MAIN_FILE}.tex" > /dev/null || {
        print_error "Erro na segunda passagem do pdflatex"
        return 1
    }
    
    print_info "Passo 4/4: pdflatex (terceira passagem)..."
    pdflatex -interaction=nonstopmode -file-line-error "${MAIN_FILE}.tex" > /dev/null || {
        print_error "Erro na terceira passagem do pdflatex"
        return 1
    }
    
    print_success "Compilação completa concluída"
}

# Verificar metadados do PDF
check_metadata() {
    if [ ! -f "${MAIN_FILE}.pdf" ]; then
        print_error "PDF não encontrado: ${MAIN_FILE}.pdf"
        return 1
    fi
    
    print_info "Metadados do PDF:"
    echo "----------------------------------------"
    pdfinfo "${MAIN_FILE}.pdf" | grep -E "^(Title|Author|Subject|Keywords|Pages|File size)" || true
    echo "----------------------------------------"
    
    # Estatísticas
    local pages=$(pdfinfo "${MAIN_FILE}.pdf" | grep "^Pages:" | awk '{print $2}')
    local size=$(pdfinfo "${MAIN_FILE}.pdf" | grep "^File size:" | awk '{print $3, $4}')
    
    print_success "PDF gerado: ${pages} páginas, ${size}"
}

# Main
main() {
    cd "$THESIS_DIR"
    
    case "${1:-full}" in
        clean)
            clean
            ;;
        quick)
            compile_quick
            check_metadata
            ;;
        full)
            clean
            compile_full
            check_metadata
            ;;
        *)
            print_error "Uso: $0 [clean|quick|full]"
            echo ""
            echo "Opções:"
            echo "  clean  - Remove arquivos auxiliares"
            echo "  quick  - Compilação rápida (sem bibliografia)"
            echo "  full   - Compilação completa (padrão)"
            exit 1
            ;;
    esac
}

main "$@"
