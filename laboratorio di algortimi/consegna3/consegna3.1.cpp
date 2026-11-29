#include <iostream>

using namespace std;

// Gruppo di lavoro: Luca Chierchia e Fulvio Angelo Perrone
// Consegna 3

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

int main(){
  // Creazione del grafo con 7 vertici
  graph_t *g = graph_new(7);

  // Inserimento degli archi come nel codice del professore
  for(int i = 0; i < g->n_nodes; i++){
    for(int j = 0; j < g->n_nodes; j++){
      if(j == (i + 1) % g->n_nodes){
	graph_insert_edge(g, i, j);
      }
    }
  }
  graph_insert_edge(g,2,0); // inserimento manuale di un arco

  // Stampa dei vertici e delle rispettive liste di adiacenza
  for(int i = 0; i < g->n_nodes; i++){
    cout << "Vertice " << i
	 << " (valore: " << g->V[i] << "): ";

    list_print(g->adj_list[i]);
  }

  // Deallocazione del grafo
  graph_delete(g);
  g = nullptr;

  return 0;
}

