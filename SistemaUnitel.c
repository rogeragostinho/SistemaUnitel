#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>
#include <semaphore.h> 
#include <signal.h>    

/* Cores ANSI para uma apresentação "linda" no terminal */
#define RESET   "\x1B[0m"
#define BOLD    "\x1B[1m"
#define RED     "\x1B[31m"
#define GRN     "\x1B[32m"
#define YEL     "\x1B[33m"
#define BLU     "\x1B[34m"
#define MAG     "\x1B[35m"
#define CYN     "\x1B[36m"

/* ================= CONFIGURAÇÕES ================= */
#define TOTAL_CARTOES 100
#define LIMITE_MANHA 35
#define LIMITE_TARDE 35
#define LIMITE_NOITE 30
#define TEMPO_DIA_US 5000000
#define AGENCIAS_SIMULTANEAS 5 

/* ================= ESTRUTURAS ================= */
typedef struct No {
    float salario;
    struct No* proximo;
} No;          
              
typedef struct {
    long numero;
    bool vendido;
} CartaoSIM;   
              
/* ================= VARIÁVEIS GLOBAIS ================= */
CartaoSIM estoque[TOTAL_CARTOES];
int indice_global = 0;
int empresas_pendentes = 0;

pthread_mutex_t mutex_estoque = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_rh = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_agencias; 

int total_contratacoes = 0;
int total_demissoes = 0;
No* lista_salarios = NULL;

/* ================= REGISTRO DE LOGS ================= */
void registrarLog(const char *mensagem) {             
    FILE *logFile = fopen("Registro_Unitel.log", "a");
    if (logFile == NULL) return;
    time_t agora = time(NULL);
    char *tempo = ctime(&agora);
    tempo[strlen(tempo) - 1] = '\0';
    fprintf(logFile, "[%s] %s\n", tempo, mensagem);
    fclose(logFile);
}

/* ================= INTERRUPÇÃO (SIGNAL) ================= */
void tratar_sinal_reiniciar(int sig) {
    printf("\n\n" RED BOLD " [!] INTERRUPÇÃO: Sinal %d (SIGINT) recebido. Reiniciando Sistema... [!]" RESET "\n", sig);
    registrarLog("Sinal de interrupção recebido: Reiniciando lote de cartões.");
    
    pthread_mutex_lock(&mutex_estoque);
    indice_global = 0;
    empresas_pendentes = 0;
    for (int i = 0; i < TOTAL_CARTOES; i++) {
        estoque[i].numero = 947000000L + (rand() % 1000000);
        estoque[i].vendido = false;
    }
    pthread_mutex_unlock(&mutex_estoque);
    printf(GRN " [OK] Estoque resetado e pronto para novas operações.\n\n" RESET);
}

/* ================= ATIVAÇÃO (THREAD INDEPENDENTE) ================= */
void* thread_ativacao(void* arg) {
    long num = *(long*)arg;
    free(arg);
    usleep(1200000); // Simula o tempo de rede
    printf(CYN "   >>> [REDE-UNITEL] SIM %ld: ATIVAÇÃO CONCLUÍDA\n" RESET, num);
    char logMsg[100];
    sprintf(logMsg, "Cartão %ld ativado via thread independente", num);
    registrarLog(logMsg);
    return NULL;
}

/* ================= VENDAS (INTERCALADAS E ALEATÓRIAS) ================= */
void realizar_venda(const char* tipo, bool prioridade) {
    sem_wait(&sem_agencias); // Controle de 5 agências simultâneas

    pthread_mutex_lock(&mutex_estoque);
    if (indice_global < TOTAL_CARTOES) {
        int pos = indice_global++;
        long num_vendido = estoque[pos].numero;
        
        printf("[" GRN "VENDA" RESET "] %-18s | " YEL "SIM: %ld" RESET " | Lote: %3d/100 %s\n",
               tipo, num_vendido, indice_global, prioridade ? RED "[PRIOR]" RESET : "");
        
        // Disparar Ativação Independente
        pthread_t t_ativa;
        long* n_ptr = malloc(sizeof(long));
        *n_ptr = num_vendido;
        pthread_create(&t_ativa, NULL, thread_ativacao, n_ptr);
        pthread_detach(t_ativa); 

        registrarLog("Venda realizada e ativação disparada");
    }          
    pthread_mutex_unlock(&mutex_estoque);

    usleep(TEMPO_DIA_US / TOTAL_CARTOES);
    sem_post(&sem_agencias);
}

// Lógica para decidir quem vender de forma intercalada
void processar_venda_loteria() {
    // 50% de chance base para cada tipo
    bool escolhe_empresa = (rand() % 100 < 50);

    // Se houver empresas pendentes, aumentamos a chance da empresa para 75% 
    // mas ainda deixamos 25% para o público (Intercalação Aleatória)
    if (empresas_pendentes > 0) {
        escolhe_empresa = (rand() % 100 < 75);
    }

    if (escolhe_empresa) {
        if (empresas_pendentes > 0) {
            realizar_venda("EMPRESA (CONTRATO)", true);
            empresas_pendentes--;
        } else {
            realizar_venda("EMPRESA (AVULSO)", false);
        }
    } else {
        realizar_venda("PUBLICO GERAL", false);
    }
}

void simular_turnos() {
    const char* moldura = MAG "====================================================" RESET;
    
    // TURNO MANHÃ
    printf("\n%s\n" BOLD "       TURNO DA MANHÃ (35 SIM)" RESET "\n%s\n", moldura, moldura);
    for (int i = 0; i < LIMITE_MANHA; i++) {
        if (i == 5) {
            printf(RED "\n [SO] Recebendo 30 solicitações prioritárias de empresas...\n\n" RESET);
            empresas_pendentes = 30;
            registrarLog("30 pedidos de empresa recebidos no sistema");
        }
        processar_venda_loteria();
    }

    // TURNO TARDE
    printf("\n%s\n" BOLD "       TURNO DA TARDE (35 SIM)" RESET "\n%s\n", moldura, moldura);
    for (int i = 0; i < LIMITE_TARDE; i++) {
        processar_venda_loteria();
    }

    // TURNO NOITE
    printf("\n%s\n" BOLD "       TURNO DA NOITE (30 SIM)" RESET "\n%s\n", moldura, moldura);
    for (int i = 0; i < LIMITE_NOITE; i++) {
        processar_venda_loteria();
    }
}

/* ================= GESTÃO DE RH ================= */
void alocar_salario(float s) {
    No* novo = (No*)malloc(sizeof(No));
    if (novo) {
        novo->salario = s;
        novo->proximo = lista_salarios;
        lista_salarios = novo;
    }
}

void* thread_rh(void* arg) {
    while (1) {
        usleep(3000000); // A cada 3 segundos tenta contratar
        pthread_mutex_lock(&mutex_rh);
        
        // Lógica de Salário Real: Base + Categoria Aleatória
        float base = 155000.0;
        float bonus = (rand() % 5) * 20000.0;
        float sal_final = base + bonus;
        
        alocar_salario(sal_final);
        total_contratacoes++;
        
        printf(BLU "\n [RH] + Nova Contratação Aprovada: %.2f Kz (Total: %d)\n" RESET, 
               sal_final, total_contratacoes);
        registrarLog("RH: Nova contratação registrada");

        if (total_contratacoes > total_demissoes) {
            printf(YEL " [!] Condição C > D detectada. Gerindo interrupção de RH...\n" RESET);
        }
        pthread_mutex_unlock(&mutex_rh);
    }
}

/* ================= MAIN ================= */
int main() {
    srand(time(NULL));
    signal(SIGINT, tratar_sinal_reiniciar);
    sem_init(&sem_agencias, 0, AGENCIAS_SIMULTANEAS);
    
    printf(CYN BOLD "====================================================\n");
    printf("     UNITEL S.A. - SIMULADOR DE SISTEMA OPERATIVO\n");
    printf("====================================================\n" RESET);
    printf(" * Sincronização: Semáforos e Mutex\n");
    printf(" * Interrupção: SIGINT (Ctrl+C)\n");
    printf(" * Logs: Registro_Unitel.log\n\n");

    registrarLog("Sistema iniciado oficialmente");

    pthread_t t_rh;
    pthread_create(&t_rh, NULL, thread_rh, NULL);

    int dia = 1;
    while (1) {
        printf(MAG BOLD "\n >>> INICIANDO DIA DE OPERAÇÕES: %d <<<\n" RESET, dia++);
        
        pthread_mutex_lock(&mutex_estoque);
        indice_global = 0;
        for (int i = 0; i < TOTAL_CARTOES; i++) {
            estoque[i].numero = 947000000L + (rand() % 1000000);
            estoque[i].vendido = false;
        }
        pthread_mutex_unlock(&mutex_estoque);

        simular_turnos();

        printf(GRN "\n [CONCLUÍDO] Fim do dia %d. Aguardando próximo lote...\n" RESET, dia-1);
        registrarLog("Ciclo diário concluído");
        sleep(5);
    }

    return 0;
}
