#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>
#include <cstdlib>
#include "header.h"

int main() {
	ler_arquivo("inst_toy2.txt");
	//escrever_dados(" ");

	const char modelo[] = "modelo.lp";
	escrever_modelo_cplex(modelo);
	optimize_cplex(modelo);

	return 0;
}

void escrever_modelo_cplex(const char* arq) {
	FILE* f;
	int tMax = num_nos - NOS_FONTE;

	if (!strcmp(arq, " ")) f = stdout;
	else f = fopen(arq, "w");

	//fprintf(f, "\\ (1)\n");
	fprintf(f, "MINIMIZE T\nSUBJECT TO\n");

	/*1ª Restrição*/
	//fprintf(f, "\\ (2)\n");
	for (int i = 1; i < num_nos; i++) {
		fprintf(f, "s%d + ", i);
	}
	fprintf(f, "s%d = %d\n", num_nos, NOS_FONTE);

	/*2ª Restrição*/
	//fprintf(f, "\\ (3)\n");
	for (int i = 1; i <= num_nos; i++) {
		fprintf(f, "s%d", i);
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, " + x%d%d%d", j, i, t);
				}
			}
		}
		fprintf(f, " = 1\n");
	}

	/*3ª Restrição*/
	//fprintf(f, "\\ (4)\n");
	int aux;
	for (int i = 1; i <= num_nos; i++) {
		for (int t = 1; t <= tMax; t++) {
			aux = 0;
			for (int j = 1; j <= num_nos; j++) {
				if (mat_bin_rel[i][j]) {
					aux++;
					fprintf(f, "x%d%d%d", i, j, t);
					if (aux < vet_aux[i]) {
						fprintf(f, " + ");
					}
					else {
						fprintf(f, " <= 1\n");
						break;
					}
				}
			}
		}
	}

	/*4ª Restrição*/
	for (int i = 1; i <= num_nos; i++) {
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, "x%d%d%d - s%d", i, j, t, i);
					for (int l = 1; l <= num_nos; l++) {
						if (mat_bin_rel[i][l] && l != j) {
							for (int t_ant = 1; t_ant < t; t_ant++) {
								fprintf(f, " - x%d%d%d", l, i, t_ant);
							}
						}
					}
					fprintf(f, " <= 0\n");
				}
			}
		}
	}

	/*5ª Restrição*/
	//fprintf(f, "\\ (6)\n");
	for (int i = 1; i <= num_nos; i++) {
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, "%d x%d%d%d", t, i, j, t);
					if (t < tMax) {
						fprintf(f, " + ");
					}
				}
				fprintf(f, " - T <= 0\n");
			}
		}
	}

	/*Declarações de Variáveis*/
	//fprintf(f, "\\ (7)\n");
	fprintf(f, "GENERAL T\n");

	fprintf(f, "BINARY\n");
	//fprintf(f, "\\ (8)\n");
	for (int i = 1; i <= num_nos; i++) {
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, "x%d%d%d\n", i, j, t);
				}
			}
		}
	}

	//fprintf(f, "\\ (9)\n");
	for (int i = 1; i <= num_nos; i++) {
		fprintf(f, "s%d\n", i);
	}

	fprintf(f, "END\n");

	fclose(f);

}

void optimize_cplex(const char* modelo) {
	char comando_cplex[200] = "cplex -c \"read ";
	strcat(comando_cplex, modelo);
	strcat(comando_cplex, "\" \"optimize\" \"display solution objective\" \"display solution variables -\" \"quit\"");
	system(comando_cplex);
}

void calcular_fo(Solucao& sol) {
	sol.fo = 0;
	int aux = NOS_FONTE;
	
	while (true) {
		for (int i = 0; i < aux; i++) {
			//calcular maior distancia
			printf("teste");
			
		}
	}
	
}

/*
void ler_arquivo(const char* path) {
	int aux=0, rel=0;
	FILE* f = fopen(path, "r");

	memset(&vet_aux, 0, sizeof(vet_aux));

	fscanf(f, "%d %d %d", &num_nos, &num_arestas, &num_arestas);

	for (int i = 1; i <= num_nos; i++) {
		while (rel < num_arestas) {
			fscanf(f, "%d", &aux);
			if (aux != i) {
				fscanf(f, "%d", &mat_rel[i+1][vet_aux[i+1]]);
				vet_aux[i+1]++;
				rel++;
				break;
			}
			fscanf(f, "%d", &mat_rel[i][vet_aux[i]]);
			vet_aux[i]++;
			rel++;
		}
	}

	fclose(f);
}
*/

void ler_arquivo(const char* path) {
	int aux = 0, rel = 0, a, b;
	FILE* f = fopen(path, "r");

	memset(&vet_aux, 0, sizeof(vet_aux));
	memset(&mat_bin_rel, 0, sizeof(mat_bin_rel));

	fscanf(f, "%d %d %d", &num_nos, &num_arestas, &num_arestas);

	for (int i = 0; i < num_arestas; i++) {
		fscanf(f, "%d %d", &a, &b);
		mat_bin_rel[a][b] = 1;
		vet_aux[a]++;
		mat_bin_rel[b][a] = 1;
		vet_aux[b]++;
	}

	fclose(f);
}

void escrever_dados(const char* arq) {
	FILE* f;

	if (!strcmp(arq, " ")) f = stdout;
	else f = fopen(arq, "w");

	fprintf(f, "%d %d %d\n", num_nos, NOS_FONTE, num_arestas);

	for (int i = 1; i <= num_nos; i++) {
		for (int j = 1; j <= num_nos; j++) {
			fprintf(f, "%d ", mat_bin_rel[i][j]);
		}
		fprintf(f, "\n");
	}
}