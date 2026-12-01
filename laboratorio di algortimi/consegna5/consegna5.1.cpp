#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

// Gruppo di lavoro: Luca Chierchia e Fulvio Angelo Perrone
// Consegna 5
// Strutture e funzioni di gestione adattate da consegna3.1.cpp.
// Caricamento delle distanze ripreso dal codice fornito dal professore.

// DEFINIZIONI DELLE STRUTTURE DATI

// struct per il nodo della lista
typedef struct node{
  int val;
  float w; // peso dell'arco
  struct node *next;
} node_t;

// struct per la lista di adj
typedef struct list{
  node_t *head;
} list_t;


// struct del grafo
typedef struct graph{
  list_t **adj_list; // array di puntatori a liste di adj
  int n_nodes; // numero dei nodi
} graph_t;

// struct del disjoint set
typedef struct disjoint_set{
  int *parent;
  int *rank;
  int n_elements;
  int n_sets;
} disjoint_set_t;

// struct dei weight-edge
typedef struct weight_edge{
  int src;
  int dest;
  float w;
} weight_edge_t;

// FINE DEFINIZIONE DELLE STRUTTURE DATI

// FUNZIONI DI GESTIONE DEI NODI

// creazione di un nodo
node_t* node_new(int v, float w){
  node_t* node = new node_t;
  node->val = v;
  node->w = w;
  node->next = nullptr;
  return node;
};

void node_delete(node_t *n){
  delete n;

};

// FUNZIONI DI GESTIONE DELLE LISTE

list_t* list_new(){
  list_t* list = new list_t;
  list->head = nullptr;
  return list;
};

void list_insert_front(list_t *l, int v, float w){

    // Creazione del nuovo nodo
    node_t *n = node_new(v, w);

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
    cout << current->val << " (" << current->w << " km) -> ";

    // Passo ricorsivo: visita del nodo successivo
    list_print_recursive(current->next);
};


// Funzione per la stampa della lista
void list_print(list_t *l) {

    // Avvio della ricorsione dalla testa della lista
    list_print_recursive(l->head);
};

void list_delete_rec(node_t *c){
  // Dealloca ricorsivamente i nodi fino alla fine della lista.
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


  // Gli identificativi delle città vanno da 1 a n; la posizione 0 non si usa.
  g->n_nodes = n;
  g->adj_list = new list_t*[n + 1];

  g->adj_list[0] = nullptr;
  for(int i = 1; i <= n; i++){
    g->adj_list[i] = list_new();
  }
  return g;
}

// Inserimento di un arco pesato non orientato.
// Precondizioni: 1 <= source, dest <= g->n_nodes.
void graph_insert_edge(graph_t *g, int source, int dest, float w){
  list_insert_front(g->adj_list[source], dest, w);
  list_insert_front(g->adj_list[dest], source, w);
}

// funzione di eliminazione di un grafo
void graph_delete(graph_t *g){
  int n = g->n_nodes;
  for(int i = 1; i <= n; i++){
    list_delete(g->adj_list[i]);
    };
  // deallocazione degli array dinamici
  delete[] g->adj_list;

  // deallocazione del grafo
  delete g;
}

// FUNZIONE DI GESTIONE DEGLI INSIEMI DISGIUNTI

// creazione di un disjoint set
disjoint_set_t *disjoint_set_new(int n){
  disjoint_set_t *ds = new disjoint_set_t;

  // allochiamo la memoria necessaria per gli array dinamici
  ds->parent = new int[n+1];
  ds->rank = new int[n+1];

  ds->n_elements = n;
  ds->n_sets = 0;

  return ds;
}

// eliminazione di un disjoint set
void disjoint_set_delete(disjoint_set_t *ds){
  // deallochiamo gli array dinamici
  delete[] ds->parent;
  delete[] ds->rank;
  
  // eliminiano la struttura stessa
  delete ds;
}

// inizializzazione di un vertice come insieme singoletto
// precondizioni: v deve essere valido e non deve essere già stato inizializzato
void make_set(disjoint_set_t *ds, int v){
  ds->parent[v] = v;
    ds->rank[v] = 0;
    ds->n_sets++;
}

// dato un insieme restituiamo il suo rappresentante
int find_set(disjoint_set_t *ds, int v){
  // caso base
  if(ds->parent[v] == v)
    return v;

  // ricorsione
  ds->parent[v] = find_set(ds,ds->parent[v]);

  return ds->parent[v];
}

// funzione di unione di insiemi disgiunti
void union_set(disjoint_set_t *ds, int u, int v){
  // verifichiamo se u e v appartengono già allo stesso insieme
  int root_u = find_set(ds,u);
  int root_v = find_set(ds,v);
  if(root_u == root_v)
     return;

  // caso 1
  if(ds->rank[root_u] > ds->rank[root_v])
    ds->parent[root_v] = root_u;

  // caso 2
  if(ds->rank[root_u] < ds->rank[root_v])
    ds->parent[root_u] = root_v;

  // caso 3
  if(ds->rank[root_u] == ds->rank[root_v]){
    ds->parent[root_v] = root_u;
    ds->rank[root_u]++;
  }
 
  ds->n_sets--;
  
}


// CARICAMENTO DEL CSV (codice del professore separato dal main)

float** load_distances(const char* filename, int N){
    std::ifstream file(filename);
    if (!file) {
        std::cerr << "Errore apertura file\n";
        return nullptr;
    }

    // allocazione matrice 2D dinamica
    float** dist = new float*[N + 1];
    for (int i = 0; i <= N; ++i) {
        dist[i] = new float[N + 1];
        for (int j = 0; j <= N; ++j)
            dist[i][j] = 0.0f;
    }

    std::string line;
    std::getline(file, line); // salta intestazione

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string field;

        int origine_id = 0;
        int destinazione_id = 0;
        float km = 0.0f;

        std::getline(ss, field, ',');
        origine_id = std::stoi(field);

        std::getline(ss, field, ',');
        destinazione_id = std::stoi(field);

        // salta origine_capoluogo
        std::getline(ss, field, ',');

        // salta destinazione_capoluogo
        std::getline(ss, field, ',');

        // distanza km
        std::getline(ss, field, ',');
        km = std::stof(field);

        dist[origine_id][destinazione_id] = km;
        dist[destinazione_id][origine_id] = km;
    }

    return dist;
}

void distances_delete(float** dist, int N){
    // deallocazione
    for (int i = 0; i <= N; ++i)
        delete[] dist[i];
    delete[] dist;

}

// MAIN

int main(){
    const int N = 107;
    const char* filename = "distanze_linea_aria_capoluoghi_con_id.csv";

    float** dist = load_distances(filename, N);
    if(dist == nullptr)
        return 1;

    distances_delete(dist, N);

    // test union find
    disjoint_set_t *ds = disjoint_set_new(5);

    // Inizializzazione dei singoletti
    for(int i = 1; i <= 5; i++)
        make_set(ds, i);

    cout << "Insiemi iniziali: " << ds->n_sets << endl;

    // Unione degli insiemi
    union_set(ds, 1, 2);
    union_set(ds, 3, 4);

    cout << "Insiemi dopo le prime unioni: " << ds->n_sets << endl;

    // Stampa dei rappresentanti
    for(int i = 1; i <= 5; i++)
        cout << "Vertice " << i << " - Rappresentante: "
             << find_set(ds, i) << endl;

    // Unione di due insiemi distinti
    union_set(ds, 2, 4);

    cout << "Insiemi dopo UNION(2,4): " << ds->n_sets << endl;

    // Tentativo di unione nello stesso insieme
    union_set(ds, 1, 4);

    cout << "Insiemi dopo UNION(1,4): " << ds->n_sets << endl;

    // Ultima unione
    union_set(ds, 1, 5);

    cout << "Insiemi finali: " << ds->n_sets << endl;

    // Stampa dei rappresentanti finali
    for(int i = 1; i <= 5; i++)
        cout << "Vertice " << i << " - Rappresentante: "
             << find_set(ds, i) << endl;

    disjoint_set_delete(ds);


    return 0;
}
