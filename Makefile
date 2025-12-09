# Makefile para libsml
# Facilita compilação de testes, documentação e papers

CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2
TESTFLAGS = -g -fsanitize=address -fsanitize=undefined

# Directories
SRC_DIR = src
TEST_DIR = tests
DOCS_DIR = docs
PAPERS_DIR = papers

# Targets
.PHONY: all test docs papers clean help

all: test

# Compile and run tests
test: test-main test-stereo test-i18n test-valence

test-main:
	@echo "=== Building Main Tests ==="
	$(CC) $(CFLAGS) $(TESTFLAGS) -o test_runner $(TEST_DIR)/test_main.c
	@echo "=== Running Main Tests ==="
	./test_runner

test-stereo:
	@echo "=== Building Stereochemistry Tests ==="
	$(CC) $(CFLAGS) $(TESTFLAGS) -o test_stereo_runner $(TEST_DIR)/test_stereo.c
	@echo "=== Running Stereochemistry Tests ==="
	./test_stereo_runner

test-i18n:
	@echo "=== Building I18n & A11y Tests ==="
	$(CC) $(CFLAGS) $(TESTFLAGS) -o test_i18n_runner $(TEST_DIR)/test_i18n.c
	@echo "=== Running I18n & A11y Tests ==="
	./test_i18n_runner

test-valence:
	@echo "=== Building Valence Validation Tests ==="
	$(CC) $(CFLAGS) $(TESTFLAGS) -o test_valence_runner $(TEST_DIR)/test_valence.c
	@echo "=== Running Valence Validation Tests ==="
	./test_valence_runner


# Generate documentation
docs: docs-api docs-site

docs-api:
	@echo "=== Generating API Documentation (Doxygen) ==="
	doxygen Doxyfile

docs-site:
	@echo "=== Building Documentation Site (VitePress) ==="
	cd $(DOCS_DIR) && npm install && npm run build

# Compile LaTeX papers
papers: papers-sbc papers-thesis

papers-sbc:
	@echo "=== Compiling SBC Article ==="
	cd $(PAPERS_DIR)/sbc_article && \
		pdflatex main.tex && \
		bibtex main && \
		pdflatex main.tex && \
		pdflatex main.tex

papers-thesis:
	@echo "=== Compiling Thesis ==="
	cd $(PAPERS_DIR)/thesis && \
		pdflatex main.tex && \
		bibtex main && \
		pdflatex main.tex && \
		pdflatex main.tex

# Clean build artifacts
clean:
	@echo "=== Cleaning Build Artifacts ==="
	rm -f test_runner test_i18n_runner test_stereo_runner *.o
	rm -rf $(DOCS_DIR)/doxygen
	rm -rf $(DOCS_DIR)/.vitepress/dist
	cd $(PAPERS_DIR)/sbc_article && rm -f *.aux *.log *.bbl *.blg *.pdf
	cd $(PAPERS_DIR)/thesis && rm -f *.aux *.log *.bbl *.blg *.pdf

# Memory leak check
memcheck: test_runner test_i18n_runner
	@echo "=== Checking Memory Leaks (Main Tests) ==="
	valgrind --leak-check=full --show-leak-kinds=all ./test_runner
	@echo ""
	@echo "=== Checking Memory Leaks (I18n Tests) ==="
	valgrind --leak-check=full --show-leak-kinds=all ./test_i18n_runner

# Code coverage
coverage:
	@echo "=== Generating Coverage Report ==="
	$(CC) $(CFLAGS) -fprofile-arcs -ftest-coverage -o test_runner $(TEST_DIR)/test_main.c
	./test_runner
	gcov test_main.c
	@echo "Coverage report generated: test_main.c.gcov"

# Help
help:
	@echo "libsml Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  make test       - Compile and run unit tests"
	@echo "  make docs       - Generate all documentation"
	@echo "  make docs-api   - Generate API docs (Doxygen)"
	@echo "  make docs-site  - Build VitePress site"
	@echo "  make papers     - Compile all LaTeX papers"
	@echo "  make papers-sbc - Compile SBC article"
	@echo "  make papers-thesis - Compile thesis"
	@echo "  make memcheck   - Run valgrind memory check"
	@echo "  make coverage   - Generate code coverage report"
	@echo "  make clean      - Remove all build artifacts"
	@echo "  make help       - Show this help"
