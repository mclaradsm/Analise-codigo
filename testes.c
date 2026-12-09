/*
 Trabalho individual - Auditoria da funcao randn (LP 2026.2)
 Programa unico (sem varios arquivos): histograma + geradores + testes +
 programa da aula (original e corrigido).

 Compilar:  gcc -Wall -o auditoria auditoria.c -lm
 Executar:  ./auditoria <modo> <tamanhoVetor> <classes>

 Modos:
   0 : rand                         (teste: deve ser PLANO)
   1 : soma12                       (teste: deve ser SINO)
   2 : randn direto                 (teste: deve ser SINO)
   3 : programa da aula ORIGINAL    (preencherVetor com fg()%q)  -> sai plano (ERRADO)
   4 : programa da aula CORRIGIDO   (preencherVetor com escala)  -> sai em sino

 Exemplos:
   ./auditoria 0 100000 20
   ./auditoria 3 100000 10
   ./auditoria 4 100000 20
*/

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define LARGURA_MAX 60  
#define Q 100           

int *alocarMemoria(int *const, int);
void histograma(const int *const, int, int);
void estatisticas(const int *const, int);

int soma12(void);
int randn(void);

void preencherDireto(int *const, int, int (*)(void));
void preencherVetorOriginal(int *const, int, int, int, int, int (*)());
void preencherVetorCorrigido(int *const, int, int, int, int, int (*)());

typedef int (*Func)();


int main(int argc, char **argv){

    if (argc != 4){
        printf("Formato:\n\t %s <modo> <tamanhoVetor> <classes>\n\n", *argv);
        printf("Modos: 0:rand  1:soma12  2:randn direto  3:aula ORIGINAL  4:aula CORRIGIDO\n");
        exit(1);
    }

    const int modo    = atoi(*(argv+1));
    const int n       = atoi(*(argv+2));
    const int classes = atoi(*(argv+3));

    if (modo < 0 || modo > 4 || n <= 0 || classes <= 0){
        puts("Parametros invalidos.");
        exit(1);
    }

    int *const px = alocarMemoria(NULL, n);
    srand(time(NULL));

    switch (modo){
        case 0:
            printf("=== rand: esperado PLANO ===\n");
            preencherDireto(px, n, rand);
            break;
        case 1:
            printf("=== soma12: esperado SINO ===\n");
            preencherDireto(px, n, soma12);
            break;
        case 2:
            printf("=== randn direto: esperado SINO ===\n");
            preencherDireto(px, n, randn);
            break;
        case 3:
            printf("=== Programa da aula ORIGINAL (fg()%%q, q=%d) ===\n", Q);
            preencherVetorOriginal(px, 0, n, 0, Q, randn);
            break;
        case 4:
            printf("=== Programa da aula CORRIGIDO (escala, q=%d) ===\n", Q);
            preencherVetorCorrigido(px, 0, n, 0, Q, randn);
            break;
    }

    printf("n = %d valores, %d classes\n\n", n, classes);
    histograma(px, n, classes);

    if (modo <= 2) estatisticas(px, n);

    free(px);
    return 0;
}

/* ---------- memoria ---------- */
int *alocarMemoria(int *const p, int t){
    int *pr;
    if (!(pr = (int*) realloc(p, t * sizeof(int)))){
        puts("Nao ha memoria disponivel. ");
        exit(1);
    }
    return pr;
}

/* ---------- histograma ---------- */
void histograma(const int *const v, int n, int classes){
    if (n <= 0 || classes <= 0){
        puts("histograma: parametros invalidos");
        return;
    }

    /* 1) intervalo dos valores */
    int min = *v, max = *v;
    for (int k = 1; k < n; k++){
        if (*(v+k) < min) min = *(v+k);
        if (*(v+k) > max) max = *(v+k);
    }
    long long amplitude = (long long)max - min + 1;
    if (amplitude < classes) classes = (int)amplitude;

    /* 2) contagem por classe */
    int *cont = (int*) calloc(classes, sizeof(int));
    if (!cont){
        puts("Nao ha memoria disponivel.");
        exit(1);
    }
    for (int k = 0; k < n; k++){
        long long idx = ((long long)*(v+k) - min) * classes / amplitude;
        cont[idx]++;
    }

    int maior = 0;
    for (int c = 0; c < classes; c++)
        if (cont[c] > maior) maior = cont[c];

    /* 3) impressao: faixas [lo, hi) */
    for (int c = 0; c < classes; c++){
        long long lo = min + (c * amplitude + classes - 1) / classes;
        long long hi = min + ((c + 1) * amplitude + classes - 1) / classes;
        int tam = (int)((long long)cont[c] * LARGURA_MAX / maior);
        if (cont[c] > 0 && tam == 0) tam = 1;
        printf("[%11lld, %11lld) | ", lo, hi);
        for (int s = 0; s < tam; s++) putchar('*');
        printf(" %d\n", cont[c]);
    }
    free(cont);
}

/* media e desvio relativos a RAND_MAX (conferencia numerica do formato) */
void estatisticas(const int *const p, int t){
    double soma = 0, sq = 0;
    for (int k = 0; k < t; k++) soma += *(p+k);
    double media = soma / t;
    for (int k = 0; k < t; k++) sq += (*(p+k) - media) * (*(p+k) - media);
    printf("\nmedia = %.4f * RAND_MAX | desvio = %.4f * RAND_MAX\n",
           media / RAND_MAX, sqrt(sq / t) / RAND_MAX);
    puts("(esperado: rand 0.5/0.289 | soma12 0.5/0.083 | randn 0.5/0.167)");
}

/* ---------- geradores (mesma assinatura de rand) ---------- */
int soma12(void){
    double s = 0.0;
    for (int k = 0; k < 12; k++)
        s += rand() / (RAND_MAX + 1.0);
    return (int)(s / 12.0 * RAND_MAX);
}

/* normal por Box-Muller, media RAND_MAX/2, desvio RAND_MAX/6, em [0, RAND_MAX] */
int randn(void){
    static int tem_reserva = 0;
    static double reserva;
    double z;

    if (tem_reserva){
        tem_reserva = 0;
        z = reserva;
    } else {
        double u1, u2, r, ang;
        do {
            u1 = rand() / (RAND_MAX + 1.0);
        } while (u1 <= 0.0);
        u2 = rand() / (RAND_MAX + 1.0);

        r = sqrt(-2.0 * log(u1));
        ang = 2.0 * M_PI * u2;
        z = r * cos(ang);
        reserva = r * sin(ang);
        tem_reserva = 1;
    }

    double v = RAND_MAX / 2.0 + z * (RAND_MAX / 6.0);
    if (v < 0) v = 0;
    if (v > RAND_MAX) v = RAND_MAX;
    return (int) v;
}

/* ---------- preenchimento ---------- */

/* usado nos testes: guarda o valor bruto do gerador, sem transformar */
void preencherDireto(int *const p, int t, int (*fg)(void)){
    for (int k = 0; k < t; k++) *(p+k) = fg();
}

/* ORIGINAL da aula: o %q mantem so o "ultimo digito" -> destroi o sino */
void preencherVetorOriginal(int *const p, int pos_inicial, int t, int i, int q, int (*fg)()){
    for (int k = pos_inicial; k < t; k++){
        *(p+k) = i + fg() % q;
    }
}

/* CORRIGIDO: escala [0, RAND_MAX] para [0, q), preservando a forma */
void preencherVetorCorrigido(int *const p, int pos_inicial, int t, int i, int q, int (*fg)()){
    for (int k = pos_inicial; k < t; k++){
        *(p+k) = i + (int)((double)fg() / ((double)RAND_MAX + 1.0) * q);
    }
}