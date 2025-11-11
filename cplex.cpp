#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>
#include <cstdlib>

#define MAX_NOS 100
#define NOS_FONTE 1

int num_nos;
int num_arestas;
int mat_bin_rel[MAX_NOS][MAX_NOS];
int vet_aux[MAX_NOS];

void escrever_modelo_cplex(const char* arq) {
	FILE* f;
	int tMax = num_nos - NOS_FONTE;

	if (!strcmp(arq, " ")) f = stdout;
	else f = fopen(arq, "w");

	/*FO e SA*/
	fprintf(f, "MINIMIZE T\nSUBJECT TO\n");

	/*2ª Restrição*/
	for (int i = 1; i < num_nos; i++) {
		fprintf(f, "s%d + ", i);
	}
	fprintf(f, "s%d = %d\n", num_nos, NOS_FONTE);

	/*3ª Restrição*/
	for (int i = 1; i <= num_nos; i++) {
		fprintf(f, "s%d", i);
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, " + x%d_%d_%d", j, i, t);
				}
			}
		}
		fprintf(f, " = 1\n");
	}

	/*4ª Restrição*/
	int aux;
	for (int i = 1; i <= num_nos; i++) {
		for (int t = 1; t <= tMax; t++) {
			aux = 0;
			for (int j = 1; j <= num_nos; j++) {
				if (mat_bin_rel[i][j]) {
					aux++;
					fprintf(f, "x%d_%d_%d", i, j, t);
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

	/*5ª Restrição*/
	for (int i = 1; i <= num_nos; i++) {
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, "x%d_%d_%d - s%d", i, j, t, i);
					for (int l = 1; l <= num_nos; l++) {
						if (mat_bin_rel[i][l] && l != j) {
							for (int t_ant = 1; t_ant < t; t_ant++) {
								fprintf(f, " - x%d_%d_%d", l, i, t_ant);
							}
						}
					}
					fprintf(f, " <= 0\n");
				}
			}
		}
	}

	/*6ª Restrição*/
	for (int i = 1; i <= num_nos; i++) {
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, "%d x%d_%d_%d", t, i, j, t);
					if (t < tMax) {
						fprintf(f, " + ");
					}
				}
				fprintf(f, " - T <= 0\n");
			}
		}
	}

	/*Declarações de Variáveis*/
	fprintf(f, "GENERAL T\n");

	fprintf(f, "BINARY\n");
	for (int i = 1; i <= num_nos; i++) {
		for (int j = 1; j <= num_nos; j++) {
			if (mat_bin_rel[i][j]) {
				for (int t = 1; t <= tMax; t++) {
					fprintf(f, "x%d_%d_%d\n", i, j, t);
				}
			}
		}
	}

	for (int i = 1; i <= num_nos; i++) {
		fprintf(f, "s%d\n", i);
	}

	fprintf(f, "END\n");

	fclose(f);
}

void optimize_cplex(const char* modelo) {
	char comando_cplex[200] = "cplex -c \"read ";
	strcat(comando_cplex, modelo);
	strcat(comando_cplex, "\" \"optimize\" \"write solucao.sol\" \"quit\"");
	//strcat(comando_cplex, "\" \"optimize\" \"display solution objective\" \"display solution variables -\" \"quit\"");
	system(comando_cplex);
}

void escrever_solucao(const char* arq) {
	int fo;

	//ler a solução
	FILE* sol = fopen("solucao.sol", "r");

	char linha[500];

	while (fgets(linha, sizeof(linha), sol)) {
		if (strstr(linha, "variable name=\"T\"")) {
			// Se encontrar, "parseia" a string para pegar o valor
			// Ex: usar strstr(linha, "value=\"") e sscanf
			sscanf(strstr(linha, "value=\"") + 7, "%d", &fo);
			// (Isso é um exemplo simplificado, parsing de XML é frágil)
		}
	}

	fclose(sol);
	//escrever a solução
	FILE* f;

	if (!strcmp(arq, " ")) f = stdout;
	else f = fopen(arq, "w");

	fclose(f);
}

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

int main() {
	ler_arquivo("inst_toy2.txt");
	//escrever_dados(" ");

	const char modelo[] = "modelo.lp";
	const char solucao[] = "solucao.txt";

	escrever_modelo_cplex(modelo);

	optimize_cplex(modelo);

	escrever_solucao(solucao);

	

	return 0;
}