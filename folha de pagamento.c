#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FUNC 100
#define TAM_NOME 60
#define TAM_CARGO 40
#define ARQUIVO "funcionarios.dat"

/* ---------- Estruturas ---------- */

typedef struct {
    int    matricula;
    char   nome[TAM_NOME];
    char   cargo[TAM_CARGO];
    double salarioBase;
    double horasExtras;      /* quantidade de horas extras no mes */
    int    dependentes;
    int    ativo;            /* 1 = ativo, 0 = removido */
} Funcionario;

typedef struct {
    double salarioBase;
    double valorHorasExtras;
    double salarioBruto;
    double inss;
    double irrf;
    double valeTransporte;
    double totalDescontos;
    double salarioLiquido;
    double fgts;             /* deposito do empregador (nao desconta do funcionario) */
} Holerite;

/* ---------- Variaveis globais ---------- */

Funcionario funcionarios[MAX_FUNC];
int totalFuncionarios = 0;

/* ---------- Utilitarios ---------- */

void limparBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void lerTexto(const char *msg, char *destino, int tamanho) {
    printf("%s", msg);
    fgets(destino, tamanho, stdin);
    destino[strcspn(destino, "\n")] = '\0';
}

int lerInt(const char *msg) {
    int valor;
    printf("%s", msg);
    while (scanf("%d", &valor) != 1) {
        limparBuffer();
        printf("Valor invalido. %s", msg);
    }
    limparBuffer();
    return valor;
}

double lerDouble(const char *msg) {
    double valor;
    printf("%s", msg);
    while (scanf("%lf", &valor) != 1 || valor < 0) {
        limparBuffer();
        printf("Valor invalido. %s", msg);
    }
    limparBuffer();
    return valor;
}

int buscarIndice(int matricula) {
    for (int i = 0; i < totalFuncionarios; i++) {
        if (funcionarios[i].ativo && funcionarios[i].matricula == matricula)
            return i;
    }
    return -1;
}

/* ---------- Calculos da folha ---------- */

/* INSS progressivo (faixas de exemplo) */
double calcularINSS(double bruto) {
    const double teto = 8157.41;
    double base = bruto > teto ? teto : bruto;
    double inss = 0.0;

    double faixas[]   = {1518.00, 2793.88, 4190.83, 8157.41};
    double aliquotas[] = {0.075,   0.09,    0.12,    0.14};
    double anterior = 0.0;

    for (int i = 0; i < 4; i++) {
        if (base > faixas[i]) {
            inss += (faixas[i] - anterior) * aliquotas[i];
            anterior = faixas[i];
        } else {
            inss += (base - anterior) * aliquotas[i];
            break;
        }
    }
    return inss;
}

/* IRRF (faixas de exemplo) */
double calcularIRRF(double bruto, double inss, int dependentes) {
    const double deducaoDependente = 189.59;
    double base = bruto - inss - dependentes * deducaoDependente;
    if (base < 0) base = 0;

    if (base <= 2428.80) return 0.0;
    if (base <= 2826.65) return base * 0.075  - 182.16;
    if (base <= 3751.05) return base * 0.15   - 394.16;
    if (base <= 4664.68) return base * 0.225  - 675.49;
    return base * 0.275 - 908.73;
}

Holerite calcularHolerite(const Funcionario *f) {
    Holerite h;
    double valorHora = f->salarioBase / 220.0;   /* 220 h/mes */

    h.salarioBase       = f->salarioBase;
    h.valorHorasExtras  = f->horasExtras * valorHora * 1.5; /* adicional de 50% */
    h.salarioBruto      = h.salarioBase + h.valorHorasExtras;
    h.inss              = calcularINSS(h.salarioBruto);
    h.irrf              = calcularIRRF(h.salarioBruto, h.inss, f->dependentes);
    h.valeTransporte    = f->salarioBase * 0.06;     /* desconto de 6% */
    h.totalDescontos    = h.inss + h.irrf + h.valeTransporte;
    h.salarioLiquido    = h.salarioBruto - h.totalDescontos;
    h.fgts              = h.salarioBruto * 0.08;     /* 8% pago pela empresa */
    return h;
}

void imprimirHolerite(const Funcionario *f) {
    Holerite h = calcularHolerite(f);

    printf("\n========================================\n");
    printf("            HOLERITE\n");
    printf("========================================\n");
    printf("Matricula : %d\n", f->matricula);
    printf("Nome      : %s\n", f->nome);
    printf("Cargo     : %s\n", f->cargo);
    printf("----------------------------------------\n");
    printf("Salario base ........ R$ %10.2f\n", h.salarioBase);
    printf("Horas extras (%.1fh) .. R$ %10.2f\n", f->horasExtras, h.valorHorasExtras);
    printf("SALARIO BRUTO ....... R$ %10.2f\n", h.salarioBruto);
    printf("----------------------------------------\n");
    printf("(-) INSS ............ R$ %10.2f\n", h.inss);
    printf("(-) IRRF ............ R$ %10.2f\n", h.irrf);
    printf("(-) Vale-transporte . R$ %10.2f\n", h.valeTransporte);
    printf("TOTAL DESCONTOS ..... R$ %10.2f\n", h.totalDescontos);
    printf("----------------------------------------\n");
    printf("SALARIO LIQUIDO ..... R$ %10.2f\n", h.salarioLiquido);
    printf("FGTS (empresa) ...... R$ %10.2f\n", h.fgts);
    printf("========================================\n");
}

/* ---------- Operacoes do cadastro ---------- */

void cadastrar(void) {
    if (totalFuncionarios >= MAX_FUNC) {
        printf("\nLimite de funcionarios atingido!\n");
        return;
    }

    Funcionario f;
    f.matricula = lerInt("\nMatricula: ");
    if (buscarIndice(f.matricula) != -1) {
        printf("Ja existe um funcionario com essa matricula.\n");
        return;
    }

    lerTexto("Nome: ", f.nome, TAM_NOME);
    lerTexto("Cargo: ", f.cargo, TAM_CARGO);
    f.salarioBase = lerDouble("Salario base (R$): ");
    f.horasExtras = lerDouble("Horas extras no mes: ");
    f.dependentes = lerInt("Numero de dependentes: ");
    f.ativo = 1;

    funcionarios[totalFuncionarios++] = f;
    printf("\nFuncionario cadastrado com sucesso!\n");
}

void listar(void) {
    int encontrou = 0;
    printf("\n%-10s %-30s %-20s %12s\n", "Matricula", "Nome", "Cargo", "Salario");
    printf("--------------------------------------------------------------------------------\n");
    for (int i = 0; i < totalFuncionarios; i++) {
        if (funcionarios[i].ativo) {
            printf("%-10d %-30s %-20s %12.2f\n",
                   funcionarios[i].matricula, funcionarios[i].nome,
                   funcionarios[i].cargo, funcionarios[i].salarioBase);
            encontrou = 1;
        }
    }
    if (!encontrou) printf("Nenhum funcionario cadastrado.\n");
}

void buscar(void) {
    int mat = lerInt("\nMatricula a buscar: ");
    int i = buscarIndice(mat);
    if (i == -1) {
        printf("Funcionario nao encontrado.\n");
        return;
    }
    Funcionario *f = &funcionarios[i];
    printf("\nMatricula   : %d\nNome        : %s\nCargo       : %s\n"
           "Salario base: R$ %.2f\nHoras extras: %.1f\nDependentes : %d\n",
           f->matricula, f->nome, f->cargo, f->salarioBase,
           f->horasExtras, f->dependentes);
}

void editar(void) {
    int mat = lerInt("\nMatricula a editar: ");
    int i = buscarIndice(mat);
    if (i == -1) {
        printf("Funcionario nao encontrado.\n");
        return;
    }
    Funcionario *f = &funcionarios[i];
    lerTexto("Novo nome: ", f->nome, TAM_NOME);
    lerTexto("Novo cargo: ", f->cargo, TAM_CARGO);
    f->salarioBase = lerDouble("Novo salario base (R$): ");
    f->horasExtras = lerDouble("Horas extras no mes: ");
    f->dependentes = lerInt("Numero de dependentes: ");
    printf("Dados atualizados!\n");
}

void remover(void) {
    int mat = lerInt("\nMatricula a remover: ");
    int i = buscarIndice(mat);
    if (i == -1) {
        printf("Funcionario nao encontrado.\n");
        return;
    }
    funcionarios[i].ativo = 0;
    printf("Funcionario removido.\n");
}

void gerarFolha(void) {
    printf("\n1 - Funcionario especifico\n2 - Todos os funcionarios\n");
    int op = lerInt("Opcao: ");

    if (op == 1) {
        int mat = lerInt("Matricula: ");
        int i = buscarIndice(mat);
        if (i == -1) printf("Funcionario nao encontrado.\n");
        else imprimirHolerite(&funcionarios[i]);
    } else if (op == 2) {
        double totalBruto = 0, totalLiquido = 0, totalFgts = 0;
        for (int i = 0; i < totalFuncionarios; i++) {
            if (funcionarios[i].ativo) {
                imprimirHolerite(&funcionarios[i]);
                Holerite h = calcularHolerite(&funcionarios[i]);
                totalBruto   += h.salarioBruto;
                totalLiquido += h.salarioLiquido;
                totalFgts    += h.fgts;
            }
        }
        printf("\n===== RESUMO DA FOLHA =====\n");
        printf("Total bruto  : R$ %.2f\n", totalBruto);
        printf("Total liquido: R$ %.2f\n", totalLiquido);
        printf("Total FGTS   : R$ %.2f\n", totalFgts);
    } else {
        printf("Opcao invalida.\n");
    }
}

/* ---------- Persistencia ---------- */

void salvarDados(void) {
    FILE *arq = fopen(ARQUIVO, "wb");
    if (!arq) {
        perror("Erro ao salvar o arquivo");
        return;
    }
    fwrite(&totalFuncionarios, sizeof(int), 1, arq);
    fwrite(funcionarios, sizeof(Funcionario), totalFuncionarios, arq);
    fclose(arq);
    printf("Dados salvos em '%s'.\n", ARQUIVO);
}

void carregarDados(void) {
    FILE *arq = fopen(ARQUIVO, "rb");
    if (!arq) return;  /* primeira execucao: sem arquivo */
    if (fread(&totalFuncionarios, sizeof(int), 1, arq) == 1) {
        if (totalFuncionarios > MAX_FUNC) totalFuncionarios = 0;
        fread(funcionarios, sizeof(Funcionario), totalFuncionarios, arq);
    }
    fclose(arq);
}

/* ---------- Programa principal ---------- */

int main(void) {
    int opcao;
    carregarDados();

    do {
        printf("\n===== CADASTRO DE FUNCIONARIOS E FOLHA DE PAGAMENTO =====\n");
        printf("1 - Cadastrar funcionario\n");
        printf("2 - Listar funcionarios\n");
        printf("3 - Buscar funcionario\n");
        printf("4 - Editar funcionario\n");
        printf("5 - Remover funcionario\n");
        printf("6 - Gerar folha de pagamento\n");
        printf("7 - Salvar dados\n");
        printf("0 - Sair\n");
        opcao = lerInt("Escolha: ");

        switch (opcao) {
            case 1: cadastrar();   break;
            case 2: listar();      break;
            case 3: buscar();      break;
            case 4: editar();      break;
            case 5: remover();     break;
            case 6: gerarFolha();  break;
            case 7: salvarDados(); break;
            case 0:
                salvarDados();
                printf("Encerrando...\n");
                break;
            default: printf("Opcao invalida!\n");
        }
    } while (opcao != 0);

    return 0;
}
