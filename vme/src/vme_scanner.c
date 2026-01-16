#include <immintrin.h>
#include <stdint.h>
#include <stdlib.h>
#include <omp.h>

/**
 * @brief Scanner SIMD Paralelo
 * Mapeia todos os inícios de linha (\n) do arquivo em paralelo usando AVX2.
 */
size_t vme_parallel_scan_offsets(
    const char* restrict data,
    size_t size,
    const char*** out_offsets
) {
    // Estimativa inicial de capacidade (SMILES médio ~30 chars)
    size_t capacity = size / 20;
    const char** global_offsets = malloc(capacity * sizeof(char*));
    
    // O primeiro offset é sempre o início do arquivo
    global_offsets[0] = data;
    size_t total_found = 1;

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        int n_threads = omp_get_num_threads();
        
        // Dividir o arquivo em fatias para cada thread
        size_t slice_size = size / n_threads;
        const uint8_t* start = (const uint8_t*)data + (tid * slice_size);
        const uint8_t* end = (tid == n_threads - 1) ? (const uint8_t*)data + size : start + slice_size;
        
        // Buffer local para evitar contenção no ponteiro global
        size_t local_capacity = slice_size / 10;
        const char** local_offsets = malloc(local_capacity * sizeof(char*));
        size_t local_found = 0;

        const uint8_t* ptr = start;
        const uint8_t* limit = end - 32;
        __m256i v_newline = _mm256_set1_epi8('\n');

        while (ptr < limit) {
            __m256i chunk = _mm256_loadu_si256((__m256i*)ptr);
            uint32_t mask = (uint32_t)_mm256_movemask_epi8(_mm256_cmpeq_epi8(chunk, v_newline));

            while (mask) {
                uint32_t pos = __builtin_ctz(mask);
                if (local_found < local_capacity) {
                    local_offsets[local_found++] = (const char*)(ptr + pos + 1);
                }
                mask &= (mask - 1);
            }
            ptr += 32;
        }

        // Cleanup escalar para o final da fatia
        while (ptr < end) {
            if (*ptr == '\n') {
                if (local_found < local_capacity) {
                    local_offsets[local_found++] = (const char*)(ptr + 1);
                }
            }
            ptr++;
        }

        // Sincronizar resultados locais para a tabela global
        #pragma omp critical
        {
            if (total_found + local_found <= capacity) {
                for (size_t i = 0; i < local_found; i++) {
                    // Evitar incluir o final do arquivo se terminar em \n
                    if (local_offsets[i] < data + size) {
                        global_offsets[total_found++] = local_offsets[i];
                    }
                }
            }
        }
        free(local_offsets);
    }

    *out_offsets = global_offsets;
    return total_found;
}
