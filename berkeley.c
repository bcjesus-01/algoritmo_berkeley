/* Algoritmo de Berkeley (sincronização de relógios) com MPI
 * Compilar: mpicc berkeley.c -o berkeley
 * Executar: mpirun -np 4 ./berkeley 17:50:00 18:00:00 17:20:00 18:40:00
 *           (uma hora inicial por processo, na ordem dos ranks; rank 0 = mestre)
 * Opcional: LIMITE=1000 mpirun ...  descarta da média diferenças maiores que 1000 s */
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/* Converte segundos desde a meia-noite em texto HH:MM:SS */
void hora(double s, char *txt) {
    s += 86400; int x = (int)s;  /* +24h evita valores negativos */
    sprintf(txt, "%02d:%02d:%06.3f", x / 3600 % 24, x % 3600 / 60, s - x + x % 60);
}

int main(int argc, char **argv) {
    int rank, n, hh, mm, ss;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);  /* id deste processo (0 = mestre) */
    MPI_Comm_size(MPI_COMM_WORLD, &n);     /* total de processos */

    /* 1. Relógio inicial: cada nó lê a SUA hora em argv[rank + 1] (formato HH:MM:SS).
     *    Se faltar o argumento, usa a hora local + desvio aleatório de -30 a +30 s */
    double relogio;
    if (rank + 1 < argc && sscanf(argv[rank + 1], "%d:%d:%d", &hh, &mm, &ss) == 3)
        relogio = hh * 3600 + mm * 60 + ss;
    else {
        time_t t = time(NULL); struct tm *h = localtime(&t);
        srand(time(NULL) + rank);          /* semente diferente em cada processo */
        relogio = h->tm_hour * 3600 + h->tm_min * 60 + h->tm_sec + rand() % 61 - 30;
        fprintf(stderr, "Aviso: nó %d sem hora válida nos argumentos; usando hora local com desvio\n", rank);
    }
    double antes = relogio;

    /* 2. O mestre envia a sua hora para todos os nós */
    double hora_mestre = relogio;
    MPI_Bcast(&hora_mestre, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    /* 3. Cada nó calcula a diferença para o mestre; o mestre coleta todas */
    double dif = relogio - hora_mestre, difs[n], ajustes[n];
    MPI_Gather(&dif, 1, MPI_DOUBLE, difs, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    /* 4. O mestre tira a média das diferenças e calcula o ajuste de cada nó.
     *    Padrão: média simples de todos. Com LIMITE > 0, ignora diferenças acima dele */
    double limite = getenv("LIMITE") ? atof(getenv("LIMITE")) : 0, media = 0;
    if (rank == 0) {
        int cont = 0;
        for (int i = 0; i < n; i++)
            if (!limite || fabs(difs[i]) <= limite) { media += difs[i]; cont++; }
        media /= cont;                     /* cont >= 1, pois a diferença do mestre é 0 */
        for (int i = 0; i < n; i++) ajustes[i] = media - difs[i];
    }

    /* 5. O mestre envia a cada nó o seu ajuste, e cada nó corrige o próprio relógio */
    double ajuste;
    MPI_Scatter(ajustes, 1, MPI_DOUBLE, &ajuste, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    relogio += ajuste;

    /* 6. O mestre coleta "antes" e "depois" de todos e imprime uma tabela em ordem */
    double par[2] = {antes, relogio}, todos[2 * n];
    MPI_Gather(par, 2, MPI_DOUBLE, todos, 2, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        char a[16], d[16];
        printf("Berkeley com MPI | %d processo(s) | média das diferenças: %+.3f s\n", n, media);
        printf("Nó |    Antes     | Diferença (s) | Ajuste (s) |    Depois\n");
        for (int i = 0; i < n; i++) {
            hora(todos[2 * i], a); hora(todos[2 * i + 1], d);
            printf("%2d | %s | %+12.3f%c | %+10.3f | %s\n", i, a, difs[i],
                   limite && fabs(difs[i]) > limite ? '*' : ' ', ajustes[i], d);
        }
        if (limite) printf("(* = acima de LIMITE=%.0f s: ignorado na média)\n", limite);
    }
    MPI_Finalize();
    return 0;
}
