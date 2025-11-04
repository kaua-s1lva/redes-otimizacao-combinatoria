#pragma once

#define MAX_NOS 100
#define NOS_FONTE 1

typedef struct tSolucao {
	int vet_sol[MAX_NOS];
	int fo;
} Solucao;

int num_nos;
int num_arestas;
int mat_rel[MAX_NOS][MAX_NOS];
int mat_bin_rel[MAX_NOS][MAX_NOS];
int vet_aux[MAX_NOS];

void ler_arquivo(const char* path);
void escrever_dados(const char* arq);
void calcular_fo(Solucao& sol);
void escrever_modelo_cplex(const char* arq);
void optimize_cplex(const char* modelo);