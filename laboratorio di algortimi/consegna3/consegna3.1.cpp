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
  int *v;  // array di valori dei vertici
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
  node_t* node = new node();
  node->val = v;
  node->next = nullptr;
  return node;
};

void node_delete(){
  // todo
  // sto pensando come dover eliminare un nodo
  // probabile che questa funzioni venga passata come funzione
  // ausiliaria per una funzione della gestione delle liste
};

// FUNZIONI DI GESTIONE DELLE LISTE

list_t* list_new(){
  list_t* list = new list_t;
  list->head = nullptr;
  return list;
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
}


// Funzione per la stampa della lista
void list_print(list_t *l) {

    // Avvio della ricorsione dalla testa della lista
    list_print_recursive(l->head);
}

void list_delete(list_t *l){
  // possibile implementazione ricorsiva
  // se la lista non è vuota
  // allora richiamo ricorsivamente node_delete()
  // fino a che l->head == nullptr
}:
