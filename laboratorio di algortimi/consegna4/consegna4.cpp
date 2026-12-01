#include <fstream>
#include <iostream>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

using namespace std;

// Consegna 4
// Gruppo di lavoro: Fulvio Angelo Perrone, Luca Chierchia
//
// compilazione: g++ -xc++ consegna4.cpp -o consegna4
//
// Punto di partenza: lezione17-grafi-dijkstra-grafi-sintetici.cpp (shortest path con
// estrazione del minimo a ciclo O(n)) e lezione11-heap.cpp (heap).
//
// Obiettivi:
// 1) sostituire il ciclo O(n) di estrazione del minimo con un MIN-HEAP, garantendo
//    O(log n) anche per decrease_key. Il problema e' che l'algoritmo conosce i CODICI
//    DEI NODI DEL GRAFO, non le POSIZIONI nell'heap: serve l'array heap_pos[]
//    (nodo del grafo --> indice nell'array dell'heap) aggiornato a ogni scambio.
// 2) implementare Bellman-Ford (archi di peso negativo, rilevazione di cicli negativi)
//    riusando le stesse strutture dati (liste di adiacenza, V_dist, V_prev).
//
// Uso:  ./consegna4          esegue: griglia (scan vs heap), arco negativo, ciclo negativo
//       ./consegna4 -n=20    lato della griglia (default 11)
//       ./consegna4 -b       tabella di confronto dei costi al crescere di n
//       ./consegna4 -v       stampe di dettaglio
//       ./consegna4 -g       scrive i file dot (graph.dot, graph_negedge.dot, graph_negcycle.dot)

#define INFTY 1000000

int ct_swap = 0;
int ct_cmp = 0;
int ct_scan = 0; /// nodi guardati nel ciclo O(n) di estrazione del minimo
int ct_op = 0;   /// rilassamenti di archi

int ndiv = 1;
int details = 0;
int graph = 0;
int benchmark = 0;
int N = 11; /// lato della griglia

/// file di output per grafo
ofstream output_graph;
int n_operazione = 0; /// contatore di operazioni per visualizzare i vari step

//////////////////////////////////////////////////
/// Definizione della struttura dati lista
//////////////////////////////////////////////////

/// struct per il nodo della lista
typedef struct node {
    int val; /// prossimo nodo
    float w; /// peso dell'arco
    struct node *next;
} node_t;

/// struct per la lista
typedef struct list {
    node *head;
} list_t;

//////////////////////////////////////////////////
/// Definizione della struttura dati grafo
//////////////////////////////////////////////////

float *V;        // elenco dei nodi del grafo
int *V_visitato; // nodo visitato?
int *V_prev;     // nodo precedente dalla visita
float *V_dist;   // distanza da sorgente

list_t **E; /// array di puntatori a le liste di adiacenza per ogni nodo
int n_nodi = 0;

/// se 1 il costo dell'arco dipende dalle "velocita'" V dei nodi (come a lezione),
/// se 0 il costo dell'arco e' semplicemente il suo peso w (grafi di test)
int use_speed_cost = 1;

list_t *global_ptr_ref = NULL; /// usato per memorizzare il puntatore alla prima lista allocata

int get_address(void *node) {
    return (int)((long)node - (long)global_ptr_ref);
}

/// costo per percorrere l'arco u --> elem->val
float edge_cost(int u, node_t *elem) {
    if (use_speed_cost)
        return elem->w / ((V[u] + V[elem->val]) / 2);
    return elem->w;
}

list_t *list_new(void) {
    list_t *l = new list;
    l->head = NULL;
    return l;
}

void list_insert_front(list_t *l, int elem, float w) {
    /// inserisce un elemento all'inizio della lista
    node_t *new_node = new node_t;
    new_node->next = NULL;

    new_node->val = elem;
    new_node->w = w;

    new_node->next = l->head;

    l->head = new_node;
}

void list_print(list_t *l) {
    printf("Stampa lista\n");

    if (l->head == NULL) {
        printf("Lista vuota\n");
    } else {
        node_t *current = l->head;

        while (current != NULL) {
            printf("%d w:%f, ", current->val, current->w);
            current = current->next;
        }
        printf("\n");
    }
}

/// alloca un grafo di dim nodi senza archi
void graph_alloc(int dim) {
    n_nodi = dim;
    V = new float[n_nodi];
    V_visitato = new int[n_nodi];
    V_prev = new int[n_nodi];
    V_dist = new float[n_nodi];
    E = new list_t *[n_nodi];

    for (int i = 0; i < n_nodi; i++) {
        V[i] = 1;
        V_visitato[i] = 0; // flag = non visitato
        V_prev[i] = -1;    // non c'e' precedente
        V_dist[i] = INFTY; // infinito
        E[i] = list_new();
    }
    global_ptr_ref = E[0];
}

/// dealloca il grafo (liste, array)
void graph_free() {
    for (int i = 0; i < n_nodi; i++) {
        node_t *e = E[i]->head;
        while (e != NULL) {
            node_t *t = e;
            e = e->next;
            delete t;
        }
        delete E[i];
    }
    delete[] E;
    delete[] V;
    delete[] V_visitato;
    delete[] V_prev;
    delete[] V_dist;
}

/// riporta i dati dell'algoritmo allo stato iniziale (il grafo non cambia)
void reset_algo() {
    for (int i = 0; i < n_nodi; i++) {
        V_visitato[i] = 0;
        V_prev[i] = -1;
        V_dist[i] = INFTY;
    }
    ct_swap = 0;
    ct_cmp = 0;
    ct_scan = 0;
    ct_op = 0;
}

/// griglia N x N come a lezione: vicini a distanza 1, diagonali e "salti del cavallo"
void build_grid(int side) {
    graph_alloc(side * side);

    for (int i = 0; i < n_nodi; i++) {
        int x = i % side;
        int y = i / side;

        V[i] = x + 1;

        for (int dx = -2; dx <= 2; dx += 1)
            for (int dy = -2; dy <= 2; dy += 1)
                if ((abs(dx) + abs(dy) >= 1 &&
                     abs(dx) + abs(dy) <= 2 &&
                     abs(dx) < 2 &&
                     abs(dy) < 2) ||
                    ((abs(dx) == 2 && abs(dy) == 1) ||
                     (abs(dx) == 1 && abs(dy) == 2))) {

                    int nx = x + dx;
                    int ny = y + dy;

                    if (nx >= 0 && nx < side &&
                        ny >= 0 && ny < side) { /// coordinate del nuovo nodo sono nel grafo
                        int j = nx + side * ny; /// indice del nuovo nodo
                        list_insert_front(E[i], j, 15 * sqrt(dx * dx + dy * dy));
                    }
                }
    }
}

//////////////////////////////////////////////////
/// MIN-HEAP dei nodi del grafo (da lezione11-heap.cpp)
///
/// Differenze rispetto al file della lezione:
///  - e' un heap di MINIMO (il nodo con distanza minore sta in radice)
///  - nell'array heap[] ci sono i CODICI DEI NODI del grafo; la chiave
///    di ordinamento e' V_dist[codice nodo]
///  - heap_pos[nodo] = posizione del nodo nell'array heap[] (-1 se non e' nell'heap)
///    --> permette di trovare il nodo nell'heap in O(1) partendo dal suo codice
///    ed e' aggiornato in OGNI scambio (heap_swap)
//////////////////////////////////////////////////

int *heap;     /// heap[i] = codice del nodo del grafo nella posizione i
int *heap_pos; /// heap_pos[v] = posizione di v in heap[], oppure -1
int heap_size = 0;

void heap_init() {
    heap = new int[n_nodi];
    heap_pos = new int[n_nodi];
    heap_size = 0;
    for (int i = 0; i < n_nodi; i++)
        heap_pos[i] = -1;
}

void heap_free() {
    delete[] heap;
    delete[] heap_pos;
}

/// uso -1 per indicare un indice non esistente
int parent_idx(int n) {
    if (n == 0)
        return -1;
    return (n - 1) / 2;
}

int child_L_idx(int n) {
    if (2 * n + 1 >= heap_size)
        return -1;
    return 2 * n + 1;
}

int child_R_idx(int n) {
    if (2 * n + 2 >= heap_size)
        return -1;
    return 2 * n + 2;
}

/// restituisce 1 se il nodo in posizione n non ha figli
int is_leaf(int n) {
    return (child_L_idx(n) == -1);
}

/// scambia le posizioni i e j dell'heap AGGIORNANDO heap_pos (punto critico della consegna)
void heap_swap(int i, int j) {
    int t = heap[i];
    heap[i] = heap[j];
    heap[j] = t;

    heap_pos[heap[i]] = i;
    heap_pos[heap[j]] = j;

    ct_swap++;
}

/// 1 se la chiave (distanza) del nodo in posizione i e' strettamente minore di quella in j
int heap_less(int i, int j) {
    ct_cmp++;
    return V_dist[heap[i]] < V_dist[heap[j]];
}

/// risale dalla posizione i finche' il genitore ha chiave maggiore
void heap_sift_up(int i) {
    while (i != 0 && heap_less(i, parent_idx(i))) {
        heap_swap(i, parent_idx(i));
        i = parent_idx(i);
    }
}

/// inserisce il nodo v (V_dist[v] deve essere gia' impostata)
void heap_insert(int v) {
    int i = heap_size;
    heap_size++;
    heap[i] = v;
    heap_pos[v] = i;
    heap_sift_up(i);
}

/// diminuisce la chiave del nodo v (identificato dal CODICE DEL NODO, non dalla posizione)
/// a new_key e riporta la proprieta' dell'heap: O(log n)
void decrease_key(int v, float new_key) {
    int i = heap_pos[v]; /// recupero la posizione nell'heap in O(1)
    if (i < 0) {
        printf("Nodo %d non presente nell'heap\n", v);
        return;
    }
    if (new_key > V_dist[v]) {
        printf("la chiave non e' piu' piccola!\n");
        return;
    }
    V_dist[v] = new_key;
    heap_sift_up(i);
}

/// estrae il nodo con distanza minima: restituisce il suo codice, -1 se l'heap e' vuoto
int heap_remove_min() {
    if (heap_size <= 0)
        return -1;

    int minimo = heap[0];

    /// scambio la radice con l'ultima foglia, poi riduco la dimensione dell'heap
    heap_swap(0, heap_size - 1);
    heap_size--;
    heap_pos[minimo] = -1; /// il nodo non e' piu' nell'heap

    /// nella radice c'e' un valore grande: lo faccio scendere
    int i = 0;
    while (!is_leaf(i)) {
        int con_chi_mi_scambio = child_L_idx(i);
        if (child_R_idx(i) != -1 && heap_less(child_R_idx(i), child_L_idx(i)))
            con_chi_mi_scambio = child_R_idx(i); /// scelgo il figlio con chiave minore

        if (heap_less(con_chi_mi_scambio, i)) {
            heap_swap(i, con_chi_mi_scambio);
            i = con_chi_mi_scambio;
        } else
            break;
    }

    return minimo;
}

//////////////////////////////////////////////////
/// SHORTEST PATH
//////////////////////////////////////////////////

/// versione di partenza (lezione 17): estrazione del minimo con ciclo O(n)
void shortest_path_scan(int s) {
    V_dist[s] = 0;

    int q_size = n_nodi; /// contatore degli elementi in coda (V_visitato)

    while (q_size != 0) {

        /// trova il minimo in coda
        float best_dist = INFTY;
        int best_idx = -1;
        for (int i = 0; i < n_nodi; i++) {
            ct_scan++;
            if (V_visitato[i] == 0 && V_dist[i] < best_dist) { /// nodo e' in coda e e' migliore del nodo corrente
                best_dist = V_dist[i];
                best_idx = i;
            }
        }
        if (best_idx >= 0) {
            /// estrai dalla coda
            int u = best_idx;
            V_visitato[u] = 1;
            q_size--;

            /// esploro la lista di adiacenza
            node_t *elem = E[u]->head;
            while (elem != NULL) {
                int v = elem->val; /// arco u --> v
                ct_op++;

                float alt = V_dist[u] + edge_cost(u, elem); /// costo per arrivare al nuovo nodo passando per u

                if (alt < V_dist[v]) { // il percorso sorgente ---> u --> v migliora il percorso attuale sorgente --> v
                    V_dist[v] = alt;
                    V_prev[v] = u;
                }
                elem = elem->next;
            }

        } else { /// coda non vuota E nodi non raggiungibili ---> FINITO
            q_size = 0;
        }
    }
}

/// versione con heap: estrazione del minimo O(log n), decrease_key O(log n)
void shortest_path_heap(int s) {
    heap_init();

    V_dist[s] = 0;
    heap_insert(s);

    while (heap_size > 0) {
        int u = heap_remove_min(); /// nodo di distanza minima nella frontiera
        V_visitato[u] = 1;

        if (details)
            printf("Estratto nodo %d con distanza %f\n", u, V_dist[u]);

        /// esploro la lista di adiacenza
        node_t *elem = E[u]->head;
        while (elem != NULL) {
            int v = elem->val; /// arco u --> v
            ct_op++;

            if (V_visitato[v] == 0) {
                float alt = V_dist[u] + edge_cost(u, elem);

                if (alt < V_dist[v]) {
                    V_prev[v] = u;
                    if (heap_pos[v] == -1) { /// v non e' ancora in frontiera: lo inserisco
                        V_dist[v] = alt;
                        heap_insert(v);
                    } else /// v e' gia' nell'heap: miglioro la chiave
                        decrease_key(v, alt);
                }
            }
            elem = elem->next;
        }
    }

    heap_free();
}

/// BELLMAN-FORD: rilassa tutti gli archi per al piu' n passate.
/// Se nella n-esima passata c'e' ancora un miglioramento, esiste un ciclo negativo
/// raggiungibile dalla sorgente. Restituisce 1 in quel caso (e riempie cycle/cycle_len),
/// 0 altrimenti. Usa le stesse strutture di shortest_path: V_dist, V_prev, liste E.
int bellman_ford(int s, int *cycle, int *cycle_len) {
    V_dist[s] = 0;

    int last = -1; /// ultimo nodo migliorato nella passata corrente
    for (int pass = 0; pass < n_nodi; pass++) {
        last = -1;
        for (int u = 0; u < n_nodi; u++) {
            if (V_dist[u] >= INFTY) /// u non ancora raggiunto
                continue;
            node_t *elem = E[u]->head;
            while (elem != NULL) {
                int v = elem->val;
                ct_op++;
                float alt = V_dist[u] + edge_cost(u, elem);
                if (alt < V_dist[v]) {
                    V_dist[v] = alt;
                    V_prev[v] = u;
                    last = v;
                }
                elem = elem->next;
            }
        }
        if (details)
            printf("Passata %d: %s\n", pass + 1, last == -1 ? "nessun miglioramento" : "ci sono miglioramenti");
        if (last == -1) /// nessun miglioramento: ho finito
            break;
    }

    *cycle_len = 0;
    if (last == -1)
        return 0; /// nessun ciclo negativo

    /// la n-esima passata ha ancora migliorato: ciclo negativo.
    /// Risalgo n volte con i predecessori per essere sicuro di essere DENTRO il ciclo
    int y = last;
    for (int i = 0; i < n_nodi; i++)
        y = V_prev[y];

    /// percorro il ciclo all'indietro finche' non ritorno in y
    int len = 0;
    int c = y;
    do {
        cycle[len++] = c;
        c = V_prev[c];
    } while (c != y);

    /// inverto per avere l'ordine degli archi
    for (int i = 0; i < len / 2; i++) {
        int t = cycle[i];
        cycle[i] = cycle[len - 1 - i];
        cycle[len - 1 - i] = t;
    }
    *cycle_len = len;
    return 1;
}

//////////////////////////////////////////////////
/// Verifiche e stampe
//////////////////////////////////////////////////

void print_path(int v) {
    if (V_prev[v] != -1)
        print_path(V_prev[v]);
    printf("%d ", v);
}

void print_dist(int s) {
    for (int i = 0; i < n_nodi; i++) {
        if (V_dist[i] >= INFTY)
            printf("  nodo %d: non raggiungibile\n", i);
        else {
            printf("  nodo %d: distanza %g, cammino: ", i, V_dist[i]);
            print_path(i);
            printf("\n");
        }
    }
}

/// verifica: nessun arco puo' ancora migliorare una distanza
int verify_no_relax() {
    for (int u = 0; u < n_nodi; u++) {
        if (V_dist[u] >= INFTY)
            continue;
        for (node_t *e = E[u]->head; e != NULL; e = e->next)
            if (V_dist[u] + edge_cost(u, e) < V_dist[e->val] - 0.001)
                return 0;
    }
    return 1;
}

/// scrittura del grafo con dist/pred (per i grafi di test): archi dell'albero dei cammini in blu,
/// archi del ciclo negativo in rosso
void print_graph_test(const char *fname, int *cycle, int cycle_len) {
    ofstream f;
    f.open(fname);
    f << "digraph g" << endl
      << "{ " << endl
      << "rankdir=\"LR\";" << endl
      << "node [shape=circle];" << endl;
    for (int i = 0; i < n_nodi; i++) {
        f << "n" << i << " [label=\"" << i << "\\n";
        if (V_dist[i] >= INFTY)
            f << "inf";
        else
            f << V_dist[i];
        f << "\"];" << endl;
    }
    for (int u = 0; u < n_nodi; u++) {
        for (node_t *e = E[u]->head; e != NULL; e = e->next) {
            int v = e->val;
            int in_cycle = 0;
            for (int k = 0; k < cycle_len; k++)
                if (cycle[k] == u && cycle[(k + 1) % cycle_len] == v)
                    in_cycle = 1;

            f << "n" << u << " -> n" << v << " [label=\"" << e->w << "\"";
            if (in_cycle)
                f << ", color=red, penwidth=3";
            else if (cycle_len == 0 && V_prev[v] == u && V_dist[u] + e->w == V_dist[v])
                f << ", color=blue, penwidth=3";
            f << "];" << endl;
        }
    }
    f << "}" << endl;
    f.close();
    cout << " File " << fname << " scritto (dot " << fname << " -Tpdf -o " << fname << ".pdf)" << endl;
}

/// visualizzazione dot della griglia (come a lezione)
void node_print(int n) {

    /// calcolo massima distanza (eccetto infinito)
    float max_d = 0;
    for (int i = 0; i < n_nodi; i++)
        if (max_d < V_dist[i] && V_dist[i] < INFTY)
            max_d = V_dist[i];

    output_graph << "node_" << n << "_" << n_operazione << endl;
    output_graph << "[ shape = oval; ";

    if (V_visitato[n] == 1)
        output_graph << "penwidth = 4; ";

    float col1 = V_dist[n] / max_d; /// distanza in scala 0..1
    if (V_dist[n] == INFTY)
        col1 = 0;

    output_graph << "fillcolor = \"" << 0.1 + 0.7 * col1 << " " << 1.0 << " " << 0.7 + 0.3 * col1 << "\"; style=filled; ";
    if (V_dist[n] < INFTY)
        output_graph << "label = "
                     << "\"" << n << "\" ];\n";
    else
        output_graph << "label = "
                     << "\"dist: INF\" ];\n";

    node_t *elem = E[n]->head;
    while (elem != NULL) { /// disegno arco
        output_graph << "node_" << n << "_" << n_operazione << " -> ";
        output_graph << "node_" << elem->val << "_" << n_operazione << " [ len=" << elem->w / 100 * 10 << " ]\n";
        elem = elem->next;
    }

    if (V_prev[n] != -1) { // se c'e' un nodo precedente visitato -> disegno arco
        float len = 1;
        output_graph << "node_" << n << "_" << n_operazione << " -> ";
        output_graph << "node_" << V_prev[n] << "_" << n_operazione << " [ color=blue, penwidth=5, len=" << len / 100 * 10 << " ]\n";
    }
}

void graph_print() {
    for (int i = 0; i < n_nodi; i++)
        node_print(i);
    n_operazione++;
}

//////////////////////////////////////////////////
/// Esperimenti
//////////////////////////////////////////////////

/// 1) griglia: confronto tra ciclo O(n) e heap sulla stessa sorgente
void esperimento_griglia(int side) {
    printf("=== ESPERIMENTO 1: griglia %d x %d (%d nodi), shortest path con costo/velocita' ===\n", side, side, side * side);
    build_grid(side);
    int sorgente = side * (side - 1) + side - 1;

    reset_algo();
    shortest_path_scan(sorgente);
    printf("Ciclo O(n):  nodi guardati nell'estrazione del minimo = %d, rilassamenti = %d\n", ct_scan, ct_op);
    float *dist_scan = new float[n_nodi];
    for (int i = 0; i < n_nodi; i++)
        dist_scan[i] = V_dist[i];

    reset_algo();
    shortest_path_heap(sorgente);
    printf("Heap:        confronti = %d, scambi = %d (totale %d), rilassamenti = %d\n", ct_cmp, ct_swap, ct_cmp + ct_swap, ct_op);

    int uguali = 1;
    for (int i = 0; i < n_nodi; i++)
        if (fabs(dist_scan[i] - V_dist[i]) > 0.001)
            uguali = 0;
    printf("Distanze identiche tra le due versioni: %s\n", uguali ? "SI" : "NO (ERRORE)");
    printf("Verifica ottimalita' (nessun arco migliorabile): %s\n", verify_no_relax() ? "OK" : "ERRORE");

    /// Bellman-Ford sullo stesso grafo (pesi positivi): deve dare le stesse distanze
    int *cycle = new int[n_nodi + 1];
    int cycle_len = 0;
    reset_algo();
    int neg = bellman_ford(sorgente, cycle, &cycle_len);
    int uguali_bf = 1;
    for (int i = 0; i < n_nodi; i++)
        if (fabs(dist_scan[i] - V_dist[i]) > 0.001)
            uguali_bf = 0;
    printf("Bellman-Ford: rilassamenti = %d, ciclo negativo = %s, distanze identiche a Dijkstra: %s\n",
           ct_op, neg ? "SI" : "NO", uguali_bf ? "SI" : "NO (ERRORE)");
    delete[] cycle;
    delete[] dist_scan;

    if (graph) {
        reset_algo();
        shortest_path_heap(sorgente);
        output_graph.open("graph.dot");
        output_graph << "digraph g" << endl
                     << "{ " << endl
                     << "node [shape=none]" << endl
                     << "rankdir=\"LR\"" << endl;
        graph_print();
        output_graph << "}" << endl;
        output_graph.close();
        cout << " File graph.dot scritto" << endl
             << "****** Creare il grafo con: sfdp graph.dot -Tpdf -o graph.pdf" << endl;
    }

    graph_free();
}

/// 2) grafo con archi negativi ma SENZA cicli negativi
void esperimento_arco_negativo() {
    printf("\n=== ESPERIMENTO 2: grafo con archi di peso negativo (senza cicli negativi) ===\n");
    graph_alloc(5);
    use_speed_cost = 0;
    /// nodi: 0=s, 1=t, 2=x, 3=y, 4=z
    list_insert_front(E[0], 1, 6);
    list_insert_front(E[0], 2, 7);
    list_insert_front(E[1], 2, 8);
    list_insert_front(E[1], 3, 5);
    list_insert_front(E[1], 4, -4); /// arco negativo
    list_insert_front(E[2], 3, -3); /// arco negativo
    list_insert_front(E[2], 4, 9);
    list_insert_front(E[3], 1, -2); /// arco negativo
    list_insert_front(E[4], 0, 2);
    list_insert_front(E[4], 3, 7);

    reset_algo();
    shortest_path_heap(0);
    printf("Dijkstra (heap) con archi negativi - NON garantito corretto:\n");
    print_dist(0);

    int *cycle = new int[n_nodi + 1];
    int cycle_len = 0;
    reset_algo();
    int neg = bellman_ford(0, cycle, &cycle_len);
    printf("Bellman-Ford (%d rilassamenti): ciclo negativo = %s\n", ct_op, neg ? "SI" : "NO");
    print_dist(0);
    printf("Verifica (nessun arco migliorabile): %s\n", verify_no_relax() ? "OK" : "ERRORE");

    if (graph)
        print_graph_test("graph_negedge.dot", cycle, cycle_len);

    delete[] cycle;
    graph_free();
    use_speed_cost = 1;
}

/// 3) grafo con un ciclo di archi tutti negativi
void esperimento_ciclo_negativo() {
    printf("\n=== ESPERIMENTO 3: grafo con un ciclo di archi di peso negativo ===\n");
    graph_alloc(5);
    use_speed_cost = 0;
    list_insert_front(E[0], 1, 2);
    list_insert_front(E[0], 4, 10);
    list_insert_front(E[1], 2, -1); /// ciclo 1 -> 2 -> 3 -> 1
    list_insert_front(E[2], 3, -1);
    list_insert_front(E[3], 1, -1);
    list_insert_front(E[3], 4, 3);

    int *cycle = new int[n_nodi + 1];
    int cycle_len = 0;
    reset_algo();
    int neg = bellman_ford(0, cycle, &cycle_len);
    printf("Bellman-Ford (%d rilassamenti): ciclo negativo = %s\n", ct_op, neg ? "SI" : "NO");
    if (neg) {
        float peso = 0;
        printf("Ciclo: ");
        for (int k = 0; k < cycle_len; k++) {
            int u = cycle[k];
            int v = cycle[(k + 1) % cycle_len];
            printf("%d -> ", u);
            for (node_t *e = E[u]->head; e != NULL; e = e->next)
                if (e->val == v)
                    peso += e->w;
        }
        printf("%d (peso totale %g)\n", cycle[0], peso);
        printf("Le distanze dei nodi del ciclo non sono definite (-infinito)\n");
    }

    if (graph)
        print_graph_test("graph_negcycle.dot", cycle, cycle_len);

    delete[] cycle;
    graph_free();
    use_speed_cost = 1;
}

/// tabella: costo dell'estrazione del minimo al crescere di n
void esperimento_benchmark() {
    printf("=== Confronto costi: ciclo O(n) vs heap (griglie N x N) ===\n");
    printf("%8s %14s %14s %10s\n", "nodi", "ciclo O(n)", "heap (cmp+swap)", "rapporto");
    int lati[5] = {10, 20, 40, 80, 120};
    for (int k = 0; k < 5; k++) {
        build_grid(lati[k]);
        int sorgente = n_nodi - 1;
        reset_algo();
        shortest_path_scan(sorgente);
        int c_scan = ct_scan;
        reset_algo();
        shortest_path_heap(sorgente);
        int c_heap = ct_cmp + ct_swap;
        printf("%8d %14d %14d %10.1f\n", n_nodi, c_scan, c_heap, (0.0 + c_scan) / c_heap);
        graph_free();
    }
}

int parse_cmd(int argc, char **argv) {
    /// controllo argomenti
    int ok_parse = 0;
    for (int i = 1; i < argc; i++) {
        if (argv[i][1] == 'v') {
            details = 1;
            ok_parse = 1;
        }
        if (argv[i][1] == 'g') {
            graph = 1;
            ok_parse = 1;
        }
        if (argv[i][1] == 'b') {
            benchmark = 1;
            ok_parse = 1;
        }
        if (argv[i][1] == 'n') {
            N = atoi(argv[i] + 3);
            ok_parse = 1;
        }
    }

    if (argc > 1 && !ok_parse) {
        printf("Usage: %s [Options]\n", argv[0]);
        printf("Options:\n");
        printf("  -verbose: Abilita stampe durante l'esecuzione dell'algoritmo\n");
        printf("  -graph: creazione file di dot con i grafi\n");
        printf("  -b: tabella di confronto costi ciclo O(n) / heap\n");
        printf("  -n=<lato>: lato della griglia (default 11)\n");
        return 1;
    }

    return 0;
}

int main(int argc, char **argv) {
    if (parse_cmd(argc, argv))
        return 1;

    if (N < 2) {
        printf("Lato della griglia non valido\n");
        return 1;
    }

    if (benchmark) {
        esperimento_benchmark();
        return 0;
    }

    esperimento_griglia(N);
    esperimento_arco_negativo();
    esperimento_ciclo_negativo();

    return 0;
}
