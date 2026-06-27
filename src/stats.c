/*
 * stats.c - Coleta e exibicao de metricas do RF03.
 */
#include "stats.h"

#include <stdio.h>

/* Inicializa a estrutura de estatisticas zerando os contadores. */
void stats_init(Stats* stats) {
    if (stats == NULL) {
        return;
    }
    stats_reset(stats);
}

/* Zera todos os contadores e o tempo acumulado. */
void stats_reset(Stats* stats) {
    if (stats == NULL) {
        return;
    }

    stats->total_consultas = 0;
    stats->consultas_evitadas_bloom = 0;
    stats->falsos_positivos = 0;
    stats->tempo_total_consultas_ms = 0.0;
}

/* Contabiliza uma consulta e soma seu tempo ao total. */
void stats_registrar_consulta(Stats* stats, double tempo_ms) {
    if (stats == NULL) {
        return;
    }

    stats->total_consultas++;
    stats->tempo_total_consultas_ms += tempo_ms;
}

/* Incrementa o contador de consultas evitadas pelo Bloom. */
void stats_registrar_evitada_bloom(Stats* stats) {
    if (stats == NULL) {
        return;
    }
    stats->consultas_evitadas_bloom++;
}

/* Incrementa o contador de falsos positivos do Bloom. */
void stats_registrar_falso_positivo(Stats* stats) {
    if (stats == NULL) {
        return;
    }
    stats->falsos_positivos++;
}

/* Calcula o tempo medio por consulta em milissegundos. */
double stats_tempo_medio_ms(const Stats* stats) {
    if (stats == NULL || stats->total_consultas == 0) {
        return 0.0;
    }
    return stats->tempo_total_consultas_ms / (double)stats->total_consultas;
}

/* Calcula a taxa de falsos positivos (%) sobre o total de consultas. */
double stats_taxa_falsos_positivos(const Stats* stats) {
    if (stats == NULL || stats->total_consultas == 0) {
        return 0.0;
    }
    return (100.0 * (double)stats->falsos_positivos) / (double)stats->total_consultas;
}

/* Imprime o relatorio de estatisticas (RF03) e a configuracao atual. */
void stats_imprimir(const Stats* stats, size_t elementos_armazenados,
                    size_t hash_capacity, const char* hash_name,
                    size_t bloom_bits, size_t bloom_k, double bloom_fp_rate) {
    if (stats == NULL) {
        return;
    }

    printf("\n=== ESTATISTICAS (RF03) ===\n");
    printf("Elementos armazenados:        %zu\n", elementos_armazenados);
    printf("Consultas realizadas:         %zu\n", stats->total_consultas);
    printf("Consultas evitadas (Bloom):   %zu\n", stats->consultas_evitadas_bloom);
    printf("Falsos positivos:             %zu\n", stats->falsos_positivos);
    printf("Taxa de falsos positivos:     %.4f%%\n", stats_taxa_falsos_positivos(stats));
    printf("Tempo medio de consulta:     %.6f ms\n", stats_tempo_medio_ms(stats));
    printf("\n--- Configuracao ---\n");
    printf("Tabela Hash - buckets:        %zu\n", hash_capacity);
    printf("Tabela Hash - funcao:         %s\n", hash_name != NULL ? hash_name : "N/A");
    printf("Bloom - bits (m):             %zu\n", bloom_bits);
    printf("Bloom - funcoes hash (k):     %zu\n", bloom_k);
    printf("Bloom - taxa FP alvo:         %.4f%%\n", bloom_fp_rate * 100.0);
    printf("=============================\n\n");
}
