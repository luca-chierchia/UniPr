#include <fstream>
#include <limits.h>
#include <iostream>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
using namespace std;

// compilazione: g++ consegna1-loader.c
// Luca Chierchia && Fulvio Angelo Perrone

// Il programma carica il file data.csv contenente 100 righe con dati da ordinare in modo crescente
// ./a.out
// In output viene mostrato il numero di accessi in read alla memoria per eseguire il sorting di ciascuna riga

// Obiettivo:
// Creare un algoritmo di sorting che minimizzi la somma del numero di accessi per ogni sorting di ciascuna riga del file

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

// Chiave unsigned: inverte il bit di segno per rispettare l'ordine signed.
unsigned int radix_key(int value) {
    return static_cast<unsigned int>(value) ^ (1u << (sizeof(unsigned int) * CHAR_BIT - 1));
}

// Intervallo semiaperto [first, last). Il risultato finale deve stare in original.
void radix_msd(int *source, int *destination, int *original,
               int first, int last, unsigned int mask) {
    if (first >= last) return;
    if (last - first == 1 || mask == 0) {
        if (source != original) {
            for (int i = first; i < last; ++i) {
                ++ct_read;
                original[i] = source[i];
            }
        }
        return;
    }

    int left = first;
    int right = last - 1;
    for (int i = first; i < last; ++i) {
        ++ct_read;
        int value = source[i];
        if ((radix_key(value) & mask) == 0)
            destination[left++] = value;
        else
            destination[right--] = value;
    }

    radix_msd(destination, source, original, first, left, mask >> 1);
    radix_msd(destination, source, original, left, last, mask >> 1);
}

void radix_sort(int *A, int *B, int size) {
    if (size <= 1) return;
    // I bit comuni a tutti gli elementi non servono a distinguere le chiavi.
    ++ct_read;
    unsigned int first_key = radix_key(A[0]);
    unsigned int differences = 0;
    for (int i = 1; i < size; ++i) {
        ++ct_read;
        differences |= first_key ^ radix_key(A[i]);
    }
    if (differences == 0) return;
    unsigned int mask = 1;
    while ((differences >>= 1) != 0) mask <<= 1;
    radix_msd(A, B, A, 0, size, mask);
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
    int *B; /// buffer ausiliario per Radix Sort

    if (parse_cmd(argc, argv))
        return 1;

    /// allocazione array
    A = new int[max_dim];
    B = new int[max_dim];

    n = max_dim;

    // //creazione file input: NON USARE PIU' --> il file data.csv ufficiale è stato allegato, per permettere confronti equivalenti
    // srand((unsigned)time(NULL));
    //  FILE *f = fopen("data.csv", "w+");
    //  int size=100;
    //  for (int j = 0; j < size; j++) {
    //      for (int i = 0; i < n; i++) {
    //          int v = 0;             
    //         //  v=(int)(100000*exp(-(0.0+i-n/2)*(0.0+i-n/2)/n/n*64));
    //         //  v=(int)(5000*(1+sin(3.1415*(i/(n/2.0)))));
    //          v=(int)(10000*sin(3.1415*(((int)(i/30))*30/(n+0.0))));
    //          v+=(rand()%2*2-1)*rand()%(3+(int)(2*n*pow(((i+0.0)/n),2)));
    //          fprintf(f, "%d,", v);
    //      }
    //      fprintf(f, "\n");
    //  }
    //  fclose(f);

    ifstream input_data;
    input_data.open("data.csv");

    int read_min = -1;
    int read_max = -1;
    long read_avg = 0;

    //// lancio ntests volte per coprire diversi casi di input random
    for (test = 0; test < ntests; test++) {

        /// inizializzazione array: numeri random con range dimensione array
        for (i = 0; i < n; i++) {
            char comma;
            input_data >> A[i];
            input_data >> comma;
        }

        if (details) {
            printf("caricato array di dimensione %d\n", n);
            print_array(A, n);
        }

        ct_swap = 0;
        ct_cmp = 0;
        ct_read = 0;

        /// algoritmo di sorting
        radix_sort(A, B, n);

        if (details) {
            printf("Output:\n");
            print_array(A, n);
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

    delete[] B;
    delete[] A;

    return 0;
}
