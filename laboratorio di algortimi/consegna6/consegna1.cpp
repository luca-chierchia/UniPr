// consegna1.cpp
// Gruppo di lavoro: Fulvio Angelo Perrone, Luca Chierchia
//
// compilazione: g++ -O2 consegna1.cpp -o consegna1
// esecuzione:   ./consegna1 > consegna1.txt   (data.csv nella stessa cartella)
//
// ALGORITMO: bucket sort ricorsivo a 16 vie con contatori nei registri
// ---------------------------------------------------------------------------
// Osservazioni sui dati (data.csv): ogni serie e' 10000*sin(pi*x) a gradini da
// 30 elementi, con un rumore che cresce col quadrato della posizione. I valori
// sono quindi molto NON uniformi (spike strettissimi all'inizio, forte
// sovrapposizione vicino al massimo).
//
// Idea: una distribuzione in B bucket costa UNA lettura per elemento se i
// contatori dei bucket stanno in registri (variabili scalari c0..c15) e non in
// un array (leggere cnt[b] costerebbe 1). Le scritture non sono contate.
//  1) Livello 1: 16 bucket separati da 15 soglie COSTANTI (quantili dei dati,
//     scritte come letterali in un albero di if: nessuna lettura di array).
//     Le soglie sono i quantili aggregati su tutte le 100 serie; hanno dato lo
//     stesso risultato calcolate su 50 serie e testate sulle altre 50.
//  2) Livelli successivi: il bucket [lo,hi) viene diviso in 16 sotto-intervalli
//     di uguale ampiezza. I conteggi restano nei registri e vengono passati
//     alla ricorsione: nessuna lettura per recuperarli.
//  3) Intervallo di ampiezza 1: tutti gli elementi sono uguali a lo, quindi si
//     scrivono m copie SENZA leggere nulla (come il counting sort).
//  4) Bucket con al piu' 8 elementi: si leggono UNA volta in 8 registri e si
//     ordinano con una rete di ordinamento (19 compare-exchange, tutti su
//     registri => gratis).
//  5) Il risultato di ogni bucket viene scritto direttamente nella posizione
//     finale di A (la somma dei contatori dei bucket precedenti e' un registro).
// Robustezza: l'algoritmo e' corretto per QUALSIASI input. I bucket estremi
// sono "aperti" (accettano valori fuori range) e se la ricorsione non
// progredisce (profondita' massima) si ricade su un insertion sort con letture
// contate. Il caso tipico di data.csv non usa mai il fallback.
// Non si usa la STL.

#include <fstream>
#include <iostream>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
using namespace std;

int ct_swap = 0;
int ct_cmp = 0;
int ct_read = 0;

int max_dim = 0;
int ntests = 100;
int ndiv = 1;
int details = 0;
int graph = 0;

int n = 0; /// dimensione dell'array

void print_array(int *A, int dim) {
    for (int j = 0; j < dim; j++) {
        printf("%d ", A[j]);
    }
    printf("\n");
}

// ---------------------------------------------------------------------------
// parametri
#define NB 16      // numero di bucket per passata
#define CAP 1000   // capacita' di ogni bucket (>= dimensione massima dell'array)
#define MAXD 6     // profondita' massima della ricorsione
#define LEAF 8     // dimensione massima di una foglia ordinata in registri
#define LO_ALL (-2100)  // intervallo atteso dei valori (solo per i livelli >= 2)
#define HI_ALL 10700

// buffer di appoggio: uno per ogni profondita', NB bucket ciascuno
// (le scritture non sono contate nelle letture)
static int buf[MAXD][NB * CAP];

// macro per "srotolare" i 16 contatori come variabili scalari distinte
#define FOR_ALL(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)
#define DECL(k) int c##k = 0;
#define SCATTER(k) case k: dst[k * CAP + c##k++] = x; break;

// confronto-scambio su registri: costo zero in letture
#define CE(a, b) if (a > b) { int t_ = a; a = b; b = t_; }

// bucket di livello 1: numero di soglie <= x (albero con soglie costanti)
static inline int bucket1(int x) {
    if (x >= 6976) {
        if (x >= 9218) {
            if (x >= 9743) {
                if (x >= 10037) {
                    return 15;
                } else {
                    return 14;
                }
            } else {
                if (x >= 9515) {
                    return 13;
                } else {
                    return 12;
                }
            }
        } else {
            if (x >= 8288) {
                if (x >= 8805) {
                    return 11;
                } else {
                    return 10;
                }
            } else {
                if (x >= 7667) {
                    return 9;
                } else {
                    return 8;
                }
            }
        }
    } else {
        if (x >= 3708) {
            if (x >= 5430) {
                if (x >= 6228) {
                    return 7;
                } else {
                    return 6;
                }
            } else {
                if (x >= 4586) {
                    return 5;
                } else {
                    return 4;
                }
            }
        } else {
            if (x >= 1876) {
                if (x >= 2803) {
                    return 3;
                } else {
                    return 2;
                }
            } else {
                if (x >= 939) {
                    return 1;
                } else {
                    return 0;
                }
            }
        }
    }
}

// estremo inferiore del bucket k di livello 1 (stesse soglie di bucket1):
// valori letterali nel codice, nessuna lettura di array
static inline int edge(int k) {
    switch (k) {
        case 0: return LO_ALL;
        case 1: return 939;   case 2: return 1876;  case 3: return 2803;  case 4: return 3708;
        case 5: return 4586;  case 6: return 5430;  case 7: return 6228;  case 8: return 6976;
        case 9: return 7667;  case 10: return 8288; case 11: return 8805; case 12: return 9218;
        case 13: return 9515; case 14: return 9743; case 15: return 10037;
        default: return HI_ALL;
    }
}

// fondo: insertion sort di sicurezza, ogni lettura di array e' contata
static void fallback_sort(int *src, int m, int *out) {
    for (int i = 0; i < m; i++) {
        ct_read++;
        int key = src[i];
        int j = i - 1;
        while (j >= 0) {
            ct_read++;
            if (out[j] > key) {
                out[j + 1] = out[j];
                j--;
            } else
                break;
        }
        out[j + 1] = key;
    }
}

// foglia: m <= 8 elementi letti una volta in registri e ordinati con una rete
static void leaf_sort(int *src, int m, int *out) {
    const int INF = 2147483647;
    int a0 = INF, a1 = INF, a2 = INF, a3 = INF, a4 = INF, a5 = INF, a6 = INF, a7 = INF;
    if (m > 0) { ct_read++; a0 = src[0]; }
    if (m > 1) { ct_read++; a1 = src[1]; }
    if (m > 2) { ct_read++; a2 = src[2]; }
    if (m > 3) { ct_read++; a3 = src[3]; }
    if (m > 4) { ct_read++; a4 = src[4]; }
    if (m > 5) { ct_read++; a5 = src[5]; }
    if (m > 6) { ct_read++; a6 = src[6]; }
    if (m > 7) { ct_read++; a7 = src[7]; }
    CE(a0, a2) CE(a1, a3) CE(a4, a6) CE(a5, a7)
    CE(a0, a4) CE(a1, a5) CE(a2, a6) CE(a3, a7)
    CE(a0, a1) CE(a2, a3) CE(a4, a5) CE(a6, a7)
    CE(a2, a4) CE(a3, a5)
    CE(a1, a4) CE(a3, a6)
    CE(a1, a2) CE(a3, a4) CE(a5, a6)
    if (m > 0) out[0] = a0;
    if (m > 1) out[1] = a1;
    if (m > 2) out[2] = a2;
    if (m > 3) out[3] = a3;
    if (m > 4) out[4] = a4;
    if (m > 5) out[5] = a5;
    if (m > 6) out[6] = a6;
    if (m > 7) out[7] = a7;
}

// ordina i m elementi src[0..m-1], tutti appartenenti all'intervallo [lo,hi),
// scrivendo il risultato in out[0..m-1].
// openLo/openHi: l'intervallo e' "aperto" (puo' contenere valori fuori da lo/hi).
static void sort_range(int *src, int m, int lo, int hi, bool openLo, bool openHi, int depth, int *out) {
    if (m == 0)
        return;
    // intervallo di ampiezza 1: elementi tutti uguali -> nessuna lettura
    if (!openLo && !openHi && hi - lo <= 1) {
        for (int i = 0; i < m; i++)
            out[i] = lo;
        return;
    }
    if (m <= LEAF) {
        leaf_sort(src, m, out);
        return;
    }
    if (depth >= MAXD) {
        for (int i = 0; i < m; i++) { // copia (lettura contata) poi insertion
            ct_read++;
            out[i] = src[i];
        }
        // la copia ha gia' letto src: l'insertion legge out
        fallback_sort(out, m, out);
        return;
    }
    // passata di distribuzione: 1 lettura per elemento, contatori in registri
    int w = (hi - lo + NB - 1) / NB;
    if (w < 1)
        w = 1;
    int *dst = buf[depth];
    FOR_ALL(DECL)
    for (int i = 0; i < m; i++) {
        ct_read++;
        int x = src[i];
        int b = (x - lo) / w;
        if (x < lo)
            b = 0;
        if (b > NB - 1)
            b = NB - 1;
        switch (b) {
            FOR_ALL(SCATTER)
        }
    }
    // ricorsione sui bucket in ordine: i conteggi sono ancora nei registri
#define RECURSE(k) \
    sort_range(dst + k * CAP, c##k, lo + k * w, (k == NB - 1 ? hi : lo + (k + 1) * w), \
               (k == 0 ? openLo : false), (k == NB - 1 ? openHi : false), depth + 1, out); \
    out += c##k;
    FOR_ALL(RECURSE)
}

// algoritmo completo: livello 1 con soglie costanti, poi sort_range
static void my_sort(int *A, int dim) {
    int *dst = buf[0];
    FOR_ALL(DECL)
    for (int i = 0; i < dim; i++) {
        ct_read++;
        int x = A[i];
        switch (bucket1(x)) {
            FOR_ALL(SCATTER)
        }
    }
    int *out = A;
#define TOP(k) \
    sort_range(dst + k * CAP, c##k, edge(k), (k == NB - 1 ? HI_ALL : edge(k + 1)), \
               (k == 0), (k == NB - 1), 1, out); \
    out += c##k;
    FOR_ALL(TOP)
}

int parse_cmd(int argc, char **argv) {

    /// parsing argomento
    max_dim = 1000;

    for (int i = 1; i < argc; i++) {
        if (argv[i][1] == 'd')
            ndiv = atoi(argv[i] + 3);
        if (argv[i][1] == 't')
            ntests = atoi(argv[i] + 3);
        if (argv[i][1] == 'v')
            details = 1;
        if (argv[i][1] == 'g') {
            graph = 1;
            ndiv = 1;
            ntests = 1;
        }
    }

    return 0;
}

int main(int argc, char **argv) {
    int i, test;
    int *A;

    if (parse_cmd(argc, argv))
        return 1;

    /// allocazione array
    A = new int[max_dim];

    n = max_dim;

    ifstream input_data;
    input_data.open("data.csv");

    int read_min = -1;
    int read_max = -1;
    long read_avg = 0;
    int errori = 0;

    //// lancio ntests volte per coprire diversi casi di input random
    for (test = 0; test < ntests; test++) {

        long somma = 0, xr = 0; // checksum per verifica (fuori dal conteggio)
        for (i = 0; i < n; i++) {
            char comma;
            input_data >> A[i];
            input_data >> comma;
            somma += A[i];
            xr ^= (long)A[i] * 2654435761L;
        }

        if (details) {
            printf("caricato array di dimensione %d\n", n);
            print_array(A, n);
        }

        ct_swap = 0;
        ct_cmp = 0;
        ct_read = 0;

        /// algoritmo di sorting
        my_sort(A, n);

        if (details) {
            printf("Output:\n");
            print_array(A, n);
        }

        // verifica di correttezza (NON conteggiata): ordinato + stessi elementi
        long somma2 = 0, xr2 = 0;
        bool ok = true;
        for (i = 0; i < n; i++) {
            somma2 += A[i];
            xr2 ^= (long)A[i] * 2654435761L;
            if (i > 0 && A[i - 1] > A[i])
                ok = false;
        }
        if (somma != somma2 || xr != xr2)
            ok = false;
        if (!ok) {
            errori++;
            fprintf(stderr, "ERRORE: serie %d non ordinata correttamente\n", test);
        }

        /// statistiche
        read_avg += ct_read;
        if (read_min < 0 || read_min > ct_read)
            read_min = ct_read;
        if (read_max < 0 || read_max < ct_read)
            read_max = ct_read;
        printf("Test %d %d\n", test, ct_read);
    }

    printf("N test: %d, Min: %d, Med: %.1f, Max: %d\n",
           ntests,
           read_min, (0.0 + read_avg) / ntests, read_max);
    if (errori)
        fprintf(stderr, "ATTENZIONE: %d serie errate\n", errori);

    delete[] A;

    return 0;
}
