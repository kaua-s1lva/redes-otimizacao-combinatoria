#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>
#include <cstdlib>
#include "C:\Program Files\IBM\ILOG\CPLEX_Studio2211\opl\include\ilcplex\cplex.h"
#include "C:\gurobi1203\win64\include\gurobi_c++.h"

#define MAX_NOS 1000
#define NOS_FONTE 1

int num_nos;
int num_arestas;
int mat_bin_rel[MAX_NOS][MAX_NOS];
int vet_aux[MAX_NOS];

struct ArestaUsada {
	int tempo;
	int origem;
	int destino;
};

void criar_arquivo_resultados(const char* arq_resultados) {
	FILE* f = fopen(arq_resultados, "w");

	fprintf(f, "Instância;CPLEX;;;;GUROBI;;;\n");
	fprintf(f, ";LB;UB;GAP(%%);TEMPO(seg.);LB;UB;GAP(%%);TEMPO(seg.)\n");

	fclose(f);
}

void check_status_cplex(CPXENVptr env, int sts, const char* function_name) {
	if (sts) {
		char error_string[CPXMESSAGEBUFSIZE];

		CPXgeterrorstring(env, sts, error_string);
		fprintf(stderr, "ERRO DO CPLEX na funcao %s: %s (status code %d)\n", function_name, error_string, sts);

		if (env) {
			CPXcloseCPLEX(&env);
		}

		exit(1);
	}
}

void check_status_gurobi(GRBenv* env, int error, const char* function_name) {
	if (error) {
		// Se houver um erro, pega a mensagem de erro do Gurobi
		fprintf(stderr, "ERRO DO GUROBI na funcao %s: %s (code %d)\n", function_name, GRBgeterrormsg(env), error);

		// Limpa o ambiente se ele foi criado
		if (env) {
			GRBfreeenv(env);
		}
		// Encerra o programa em caso de erro
		exit(1);
	}
}

void escrever_modelo(const char* arq) {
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

int compararArestas(const void* a, const void* b) {
	ArestaUsada* arestaA = (ArestaUsada*)a;
	ArestaUsada* arestaB = (ArestaUsada*)b;

	if (arestaA->tempo != arestaB->tempo) {
		return (arestaA->tempo - arestaB->tempo);
	}

	if (arestaA->origem != arestaB->origem) {
		return (arestaA->origem - arestaB->origem);
	}

	return (arestaA->destino - arestaB->destino);
}

void escrever_relatorio_solucao(const char* arq_solucao, double fo, int num_vars, double* var_values, char** var_names) {
	FILE* f = fopen(arq_solucao, "w");
	if (f == NULL) {
		fprintf(stderr, "Nao foi possivel abrir o arquivo de relatorio %s para escrita.\n", arq_solucao);
		return;
	}

	fprintf(f, "--- Relatorio da Solucao Otimizada ---\n\n");

	fprintf(f, "Tempo de transmissao: %.0f\n\n", fo);

	fprintf(f, "Nos Escolhidos:\n");

	int count_s = 0;
	int no_numero;
	for (int i = 0; i < num_vars; i++) {
		if (var_values[i] > 0.99 && var_names[i][0] == 's') {
			if (sscanf(var_names[i], "s%d", &no_numero) == 1) {
				fprintf(f, "  - %d\n", no_numero);
			}
			else {
				fprintf(f, "  - %s (erro ao parsear)\n", var_names[i]);
			}
			count_s++;
		}
	}
	if (count_s == 0) {
		fprintf(f, "  (Nenhum no 's' com valor 1 encontrado)\n");
	}

	fprintf(f, "\nArestas Usadas no Caminho:\n");
	fprintf(f, "tempo, origem, destino\n");

	ArestaUsada* arestas = new ArestaUsada[num_vars];
	int count_x = 0;
	int origem, destino, tempo;

	for (int i = 0; i < num_vars; i++) {
		if (var_values[i] > 0.99 && var_names[i][0] == 'x') {

			if (sscanf(var_names[i], "x%d_%d_%d", &origem, &destino, &tempo) == 3) {
				arestas[count_x].tempo = tempo;
				arestas[count_x].origem = origem;
				arestas[count_x].destino = destino;
				count_x++;
			}
			else {
				fprintf(f, "-, -, - (erro ao parsear %s)\n", var_names[i]);
			}
		}
	}

	qsort(arestas, count_x, sizeof(ArestaUsada), compararArestas);

	for (int i = 0; i < count_x; i++) {
		fprintf(f, "%d, %d, %d\n", arestas[i].tempo, arestas[i].origem, arestas[i].destino);
	}

	if (count_x == 0) {
		if (ftell(f) < 200) {
			fprintf(f, "  (Nenhuma aresta 'x' com valor 1 encontrada)\n");
		}
	}

	delete[] arestas;

	fclose(f);
}

void optimize_cplex(const char* modelo, const char* instancia, const char* arq_solucao, const char* arq_res_obtidos) {
	int sts = 0;
	double sol = 0.0;
	double lb, gap, tempo_ini, tempo_fim, tempo;

	CPXENVptr env = NULL;
	CPXLPptr lp = NULL;

	env = CPXopenCPLEX(&sts);
	if (env == NULL) {
		fprintf(stderr, "Nao foi possivel abrir o ambiente CPLEX. (status code %d)\n", sts);
		exit(1);
	}

	sts = CPXsetintparam(env, CPX_PARAM_SCRIND, CPX_ON);
	check_status_cplex(env, sts, "CPXsetintparam(SCRIND)");

	sts = CPXsetdblparam(env, CPX_PARAM_TILIM, 3600.0);
	check_status_cplex(env, sts, "CPXsetdblparam(TILIM)");

	lp = CPXcreateprob(env, &sts, "meu_problema_lp");
	check_status_cplex(env, sts, "CPXcreateprob");

	sts = CPXreadcopyprob(env, lp, modelo, NULL);
	check_status_cplex(env, sts, "CPXreadcopyprob");

	sts = CPXgettime(env, &tempo_ini);
	check_status_cplex(env, sts, "CPXgettime(start)");

	sts = CPXmipopt(env, lp);
	check_status_cplex(env, sts, "CPXmipopt");

	sts = CPXgettime(env, &tempo_fim);
	check_status_cplex(env, sts, "CPXgettime(end)");

	tempo = tempo_fim - tempo_ini;

	sts = CPXgetobjval(env, lp, &sol);
	check_status_cplex(env, sts, "CPXgetobjval");

	sts = CPXgetbestobjval(env, lp, &lb);
	check_status_cplex(env, sts, "CPXgetbestobjval");

	sts = CPXgetmiprelgap(env, lp, &gap);
	check_status_cplex(env, sts, "CPXgetmiprelgap");

	int num_vars = CPXgetnumcols(env, lp);

	if (num_vars > 0) {
		double* var_values = new double[num_vars];
		char** var_names = new char* [num_vars];
		int names_buf_size;
		int surplus;
		char* names_buf = NULL;

		sts = CPXgetmipx(env, lp, var_values, 0, num_vars - 1);
		check_status_cplex(env, sts, "CPXgetmipx");

		sts = CPXgetcolname(env, lp, NULL, NULL, 0, &surplus, 0, num_vars - 1);
		if (sts != CPXERR_NEGATIVE_SURPLUS && sts != 0) {
			check_status_cplex(env, sts, "CPXgetcolname (chamada 1)");
		}

		names_buf_size = -surplus;

		if (names_buf_size > 0) {
			names_buf = new char[names_buf_size];

			sts = CPXgetcolname(env, lp, var_names, names_buf, names_buf_size, &surplus, 0, num_vars - 1);
			check_status_cplex(env, sts, "CPXgetcolname (chamada 2)");

			escrever_relatorio_solucao(arq_solucao, sol, num_vars, var_values, var_names);

			FILE* f = fopen(arq_res_obtidos, "a");

			fprintf(f, "%s;%.0f;%.0f;%.4f;%.4f;", instancia, lb, sol, gap, tempo);

			fclose(f);
		}

		delete[] var_values;
		if (names_buf != NULL) {
			delete[] names_buf;
		}
		delete[] var_names;
	}
}

void optimize_gurobi(const char* modelo, const char* arq_solucao, const char* arq_res_obtidos) {
	GRBenv* env = NULL;
	GRBmodel* model = NULL;

	int error = 0;
	double sol = 0.0;
	double lb, gap, tempo;

	error = GRBloadenv(&env, "gurobi.log");
	check_status_gurobi(env, error, "GRBloadenv");

	error = GRBsetintparam(env, "OutputFlag", 1);
	check_status_gurobi(env, error, "GRBsetintparam(OutputFlag)");

	error = GRBsetdblparam(env, "TimeLimit", 3600.0);
	check_status_gurobi(env, error, "GRBsetdblparam(TimeLimit)");

	error = GRBreadmodel(env, modelo, &model);
	check_status_gurobi(env, error, "GRBreadmodel");

	error = GRBoptimize(model);
	check_status_gurobi(env, error, "GRBoptimize");

	error = GRBgetdblattr(model, "ObjVal", &sol);
	check_status_gurobi(env, error, "GRBgetdblattr(ObjVal)");

	error = GRBgetdblattr(model, GRB_DBL_ATTR_OBJBOUND, &lb);
	check_status_gurobi(env, error, "GRBgetdblattr(ObjBound)");

	error = GRBgetdblattr(model, GRB_DBL_ATTR_MIPGAP, &gap);
	check_status_gurobi(env, error, "GRBgetdblattr(MIPGap)");

	error = GRBgetdblattr(model, GRB_DBL_ATTR_RUNTIME, &tempo);
	check_status_gurobi(env, error, "GRBgetdblattr(Runtime)");

	int num_vars = 0;
	double* var_values = NULL;
	char** var_names = NULL;

	error = GRBgetintattr(model, "NumVars", &num_vars);
	check_status_gurobi(env, error, "GRBgetintattr(NumVars)");

	if (num_vars > 0) {
		var_values = new double[num_vars];
		var_names = new char* [num_vars];
		char* var_name_ptr = NULL;

		error = GRBgetdblattrarray(model, "X", 0, num_vars, var_values);
		check_status_gurobi(env, error, "GRBgetdblattrarray(X)");

		for (int i = 0; i < num_vars; i++) {
			error = GRBgetstrattrelement(model, "VarName", i, &var_name_ptr);
			check_status_gurobi(env, error, "GRBgetstrattrelement(VarName)");

			var_names[i] = new char[strlen(var_name_ptr) + 1];
			strcpy(var_names[i], var_name_ptr);
		}

		escrever_relatorio_solucao(arq_solucao, sol, num_vars, var_values, var_names);

		FILE* f = fopen(arq_res_obtidos, "a");

		fprintf(f, "%.0f;%.0f;%.4f;%.4f\n", lb, sol, gap, tempo);

		fclose(f);

		for (int i = 0; i < num_vars; i++) {
			delete[] var_names[i];
		}
		delete[] var_names;
		delete[] var_values;
	}
	else {
		printf("Advertencia: Nenhuma variavel encontrada no modelo Gurobi.\n");
	}

	if (model != NULL) {
		GRBfreemodel(model);
	}

	if (env != NULL) {
		GRBfreeenv(env);
	}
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
	char instancias[][50] = { "H10_30", "H9_30", "SW-100-4-0d1-trial1", "SW-100-5-0d1-trial1", "SW-100-6-0d1-trial3", "SW-100-6-0d2-trial1" };
	const char resultado[] = "resultado.csv";
	criar_arquivo_resultados(resultado);

	for (int i = 0; i < ( sizeof(instancias) / sizeof(instancias[0]) ); i++) {
		char instancia[100] = "instancias/";
		strcat(instancia, instancias[i]);
		strcat(instancia, ".txt");
		ler_arquivo(instancia);

		char modelo[100] = "modelos/";
		strcat(modelo, instancias[i]);
		strcat(modelo, ".lp");
		escrever_modelo(modelo);

		char solucao_cplex[100] = "solucoes/cplex/";
		strcat(solucao_cplex, instancias[i]);
		strcat(solucao_cplex, ".txt");
		optimize_cplex(modelo, instancias[i], solucao_cplex, resultado);

		char solucao_gurobi[100] = "solucoes/gurobi/";
		strcat(solucao_gurobi, instancias[i]);
		strcat(solucao_gurobi, ".txt");
		optimize_gurobi(modelo, solucao_gurobi, resultado);
	}

	return 0;
}