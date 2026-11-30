#include <iostream>
#include <fstream>
#include <cstdio>

using namespace std;

// Gruppo di lavoro: Luca Chierchia e Fulvio Angelo Perrone
// Consegna 3

// variabili globali
int ct_swap = 0;
int ct_cmp = 0;
int ct_op = 0; /// operazioni per la ricerca

int max_dim = 0;
int ntests = 1;
int ndiv = 1;
int details = 0;
int graph = 0;

/// file di output per grafo
ofstream output_graph;
int n_operazione = 0; /// contatore di operazioni per visualizzare i vari step

int ct_visit = 0; // contatore durante visita

// DEFINIZIONI DELLE STRUTTURE DATI


// struct per il nodo della lista
typedef struct node{
  int val;
  struct node *next;
} node_t;

// struct per la lista di adj
typedef struct list{
  node_t *head;
} list_t;


// struct del grafo
typedef struct graph{
  int *V;  // array di valori dei vertici
  int *V_visitato; // array di vertici visitati
  list_t **adj_list; // array di puntatori a liste di adj
  int n_nodes; // numero dei nodi
} graph_t;

// esempio di come appare la struttura dati nel complesso
/*
 struttura dati  graph_t
┌──────────────────┐
│ V ───────────────┼──→ [0][2][4][6][8][10][12] 
│                  │
│ V_visitato ──────┼──→ [0][0][0][0][0][0][0]
│                  │
│ adj_list ────────┼──→ [ptr][ptr][ptr][ptr][ptr][ptr][ptr]
│                  │
│ n_nodes = 7      │
└──────────────────┘
esempio di grafo con 3 vertici

          0 (val: 10)
          /         \
         ↓           ↓
   1 (val: 20)    2 (val: 30)

 rappresentazione in memoria
 
 Indice:        0        1        2
               ↓        ↓        ↓
V           [ 10 ]   [ 20 ]   [ 30 ]

V_visitato  [  0 ]   [  0 ]   [  0 ]

adj_list    [ ptr]   [ ptr]   [ ptr]
               │        │        │
               ▼        ▼        ▼
              List     List     List
               │        │        │
              head     head     head
               │        │        │
               ▼        ▼        ▼
              [1]      NULL     NULL
               │
              [2]
               │
              NULL
 */

// FINE DEFINIZIONE DELLE STRUTTURE DATI

// FUNZIONI DI GESTIONE DEI NODI

// creazione di un nodo
node_t* node_new(int v){
  node_t* node = new node_t;
  node->val = v;
  node->next = nullptr;
  return node;
};

void node_delete(node_t *n){
  // todo
  // sto pensando come dover eliminare un nodo
  // probabile che questa funzioni venga passata come funzione
  // ausiliaria per una funzione della gestione delle liste
  // l'unica responsabilità di questa funzione è deallocare il nodo
  delete n;
  
};

// FUNZIONI DI GESTIONE DELLE LISTE

list_t* list_new(){
  list_t* list = new list_t;
  list->head = nullptr;
  return list;
};

void list_insert_front(list_t *l, int v){

    // Creazione del nuovo nodo
    node_t *n = node_new(v);

    // Collego il nuovo nodo alla precedente testa
    n->next = l->head;

    // Aggiorno la testa della lista
    l->head = n;
};

// Funzione ausiliaria ricorsiva per la stampa dei nodi
void list_print_recursive(node_t *current) {

    // Caso base: fine della lista
    if (current == nullptr) {
        cout << "NULL" << endl;
        return;
    }

    // Stampa del valore del nodo corrente
    cout << current->val << " -> ";

    // Passo ricorsivo: visita del nodo successivo
    list_print_recursive(current->next);
};


// Funzione per la stampa della lista
void list_print(list_t *l) {

    // Avvio della ricorsione dalla testa della lista
    list_print_recursive(l->head);
};

void list_delete_rec(node_t *c){
  // possibile implementazione ricorsiva
  // se la lista non è vuota
  // allora richiamo ricorsivamente node_delete()
  // fino a che l->head == nullptr
  if(c == nullptr){ return;}
  list_delete_rec(c->next);
  node_delete(c);
}

void list_delete(list_t *l){
  list_delete_rec(l->head);
  delete l;
}

// FUNZIONI DI GESTIONE DEL GRAFO

graph_t* graph_new(int n){
  // puntatore alla struttura dati del grafo
  graph_t *g = new graph_t;
  

  // allocare la memoria per V,V.visited e adj_list
  g->n_nodes = n;
  g->V = new int[n];
  g->V_visitato = new int[n];
  g->adj_list = new list_t*[n];

  // inizializzo con valori random i vertici
  for(int i = 0; i < n ;i++){
    // inizializzo lo stato di visita a 0
    g->V_visitato[i] = 0;
    g->V[i] = 10 * i;
    g->adj_list[i] = list_new(); 
  }
  return g;
}

// funzione di inserimento di un arco tra vertice sorgente e vertice destinazioen
// Precondizioni:
// 0 <= source < g->n_nodes
// 0 <= dest   < g->n_nodes
void graph_insert_edge(graph_t *g, int source, int dest){
  // nessun controllo sugli indici
  // si presume che si conosca l'indicizzazione del grafo
  list_insert_front(g->adj_list[source],dest);
}

// funzione di eliminazione di un grafo
void graph_delete(graph_t *g){
  int n = g->n_nodes;
  for(int i = 0; i < n; i++){
    list_delete(g->adj_list[i]);
    };
  // deallocazione degli array dinamici
  delete[] g->adj_list;
  delete[] g->V;
  delete[] g->V_visitato;

  // deallocazione del grafo
  delete g;
}

// FUNZIONI DI STAMPA
// modifiche alla funzione per adattare la struttura incapsulata del grafo
void node_print(graph_t *g,int n) {
  

    output_graph << "node_" << n << "_" << n_operazione << endl;
    output_graph << "[ shape = oval; ";
    if (g->V_visitato[n] == 1)
        output_graph << "fillcolor = \"#ff0000\"; style=filled; ";
    if (g->V_visitato[n] == 2)
        output_graph << "fillcolor = \"#555555\"; style=filled; ";
    output_graph << "label = "
                 << "\"Idx: " << n << ", val: " << g->V[n] << "\" ];\n";

    node_t *elem = g->adj_list[n]->head;
    while (elem != NULL) { /// disegno arco
        output_graph << "node_" << n << "_" << n_operazione << " -> ";
        output_graph << "node_" << elem->val << "_" << n_operazione << " [  color=gray ]\n";
        elem = elem->next;
    }
}

void graph_print(graph_t *g) {
    for (int i = 0; i <g-> n_nodes; i++)
      node_print(g,i);
    n_operazione++;
}

// funzione parse
int parse_cmd(int argc, char **argv){

    int ok_parse = 0;

    for(int i = 1; i < argc; i++){
        if(argv[i][1] == 'v'){
            details = 1;
            ok_parse = 1;
        }

        if(argv[i][1] == 'g'){
            graph = 1;
            ok_parse = 1;
        }
    }

    if(argc > 1 && !ok_parse){
        printf("Usage: %s [Options]\n", argv[0]);
        printf("Options:\n");
        printf("  -verbose: Abilita stampe durante l'esecuzione\n");
        printf("  -graph: creazione file dot del grafo\n");
        return 1;
    }

    return 0;
}

// FUNZIONE DFS

int DFS(graph_t *g, int n){

    if(g->V_visitato[n] == 1)
        return 1;

    if(g->V_visitato[n] == 2)
        return 0;

    g->V_visitato[n] = 1;

    // contatore degli archi d'albero all'indietro
    int back_edges = 0;

    node_t *elem = g->adj_list[n]->head;

    while(elem != nullptr){

        back_edges += DFS(g, elem->val);

        elem = elem->next;
    }

    g->V_visitato[n] = 2;
    
    // ritorniamo il valore 
    return back_edges;
}

// Funzione DFS per cammini che contengono la sequenza

bool DFS_sequence(graph_t *g,int n, int *seq, int l, int pos){
  // caso base, in cui val vertice != val sequenza
  if(g->V[n] != seq[pos])
    return false;
      
  // caso base, tutti i valori corrispondono
  if(pos == l-1)
    return true;

  // elem è il nodo di accesso alla lista di adiacenze
  node_t *elem = g->adj_list[n]->head;

  // iteriamo fino su tutta la lista di adiancenze
  while(elem != nullptr){
    //
    if(DFS_sequence(g,elem->val,seq,l,pos +1))
      return true;
    // esploriamo il prossimo vertice adiacente
    elem = elem->next;
  }
  return false;
}

// funzione per la ricerca dei vertici 
bool DFS_search_sequence(graph_t *g, int *seq, int l){

  //controllo sulla lunghezza
  if(l <= 0)
    return false;

  // ciclo per trovare i vertici adatti al primo elemento della sequenza
  for(int i = 0; i < g->n_nodes; i++){
    if(g->V[i] == seq[0])
      if( DFS_sequence(g,i,seq,l,0))
	return true;
  }
  return false;
}

// NOTA IMPORTANTE: i valori del grafo vengono moltiplicati x10
// es {0,10,20,30,40,...}
int main(int argc, char **argv){

    if(parse_cmd(argc, argv))
        return 1;

    graph_t *g = graph_new(3);

    graph_insert_edge(g, 0, 1);
    graph_insert_edge(g, 1, 2);
    graph_insert_edge(g, 2, 0);
    graph_insert_edge(g, 2, 1);

    if(graph){
        output_graph.open("graph.dot");
        output_graph << "digraph G {\n";
        graph_print(g);
        output_graph << "}\n";
        output_graph.close();
    }

    int seq1[] = {0, 10, 20};
    int seq2[] = {1, 2, 4};
    int seq3[] = {10, 20, 0};
    int seq4[] = {0, 20};
    int seq5[] = {20};
    int seq6[] = {0, 10, 20, 0, 10};

    cout << boolalpha;

    cout << "Test 1: " << DFS_search_sequence(g, seq1, 3) << endl;
    cout << "Test 2: " << DFS_search_sequence(g, seq2, 3) << endl;
    cout << "Test 3: " << DFS_search_sequence(g, seq3, 3) << endl;
    cout << "Test 4: " << DFS_search_sequence(g, seq4, 2) << endl;
    cout << "Test 5: " << DFS_search_sequence(g, seq5, 1) << endl;
    cout << "Test 6: " << DFS_search_sequence(g, seq6, 5) << endl;
    cout << "Test 7: " << DFS_search_sequence(g, nullptr, 0) << endl;

    graph_delete(g);

    return 0;


}

