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
  int n_edges; // numero di archi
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
  g->n_edges = 0;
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
  g->n_edges++;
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

// FUNZIONI DI GESTIOEN DEGLI ARCHI PESATI NON ORIENTATI

// funzione di estrazione degli archi
weight_edge_t wedge(int src, node_t *n){
  weight_edge_t wedge;
  wedge.src = src; // indice del nodo src
  wedge.dest = n->val; // indice del nodo dest
  wedge.w = n->w; // peso dell'arco
  return wedge;
}

// Funzione per l'estrazione degli archi dal grafo
weight_edge_t *graph_extract_edges(graph_t *g){
    weight_edge_t *edges = new weight_edge_t[g->n_edges];

    // Indice dell'array degli archi
    int k = 0;

    // Iteriamo su tutti i vertici del grafo
    for(int i = 1; i <= g->n_nodes; i++){
        node_t *elem = g->adj_list[i]->head;
        while(elem != nullptr){

            // Evitiamo di estrarre due volte lo stesso arco
            if(i < elem->val){
                edges[k] = wedge(i, elem);
                k++;
            }
            elem = elem->next;
        }
    }
    return edges;
}

// RIUTILIZZO DEL QUICKSORT della consegna1
// riadattando il codice per ordinare archi pesati

void swap(weight_edge_t &a, weight_edge_t &b){
    weight_edge_t tmp = a;
    a = b;
    b = tmp;
}

// Funzione di partizionamento degli archi pesati
int partition(weight_edge_t *A, int p, int r){

    // Selezioniamo come pivot il peso dell'ultimo arco
    float x = A[r].w;
    int i = p - 1;

    for(int j = p; j < r; j++){

        // Confrontiamo il peso dell'arco con il pivot
        if(A[j].w <= x){
            i++;
            swap(A[i], A[j]);
        }
    }

    // Posizioniamo il pivot nella sua posizione definitiva
    swap(A[i + 1], A[r]);

    return i + 1;
}

// Funzione di ordinamento degli archi pesati
void quick_sort(weight_edge_t *A, int p, int r){

    if(p < r){
        int q = partition(A, p, r);

        quick_sort(A, p, q - 1);
        quick_sort(A, q + 1, r);
    }
}

// CARICAMENTO DEL CSV (codice del professore separato dal main)

float** load_distances(const char* filename, int N, string *names){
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

        // Memorizza il nome del capoluogo di origine
        std::getline(ss, field, ',');
        names[origine_id] = field;

        // Memorizza il nome del capoluogo di destinazione
        std::getline(ss, field, ',');
        names[destinazione_id] = field;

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

// Costruzione del grafo non orientato dalla matrice simmetrica.
// Nel dataset tutte le distanze fra citta distinte sono positive.
graph_t *graph_from_distances(float **dist, int n){
    graph_t *g = graph_new(n);
    for(int i = 1; i <= n; i++){
        for(int j = i + 1; j <= n; j++){
            if(dist[i][j] > 0)
                graph_insert_edge(g,i,j,dist[i][j]);
        }
    }
    return g;
}

// MST-KRUSKAL
// A e' allocato dal chiamante: almeno V-1 elementi (V >= 1).
graph_t *mst_kruskal(graph_t *g, weight_edge_t *A){
    graph_t *mst_graph = graph_new(g->n_nodes);
    disjoint_set_t *ds = disjoint_set_new(g->n_nodes);
    weight_edge_t *edges = graph_extract_edges(g);
    int k = 0;

    for(int i = 1; i <= g->n_nodes; i++)
        make_set(ds,i);

    quick_sort(edges,0,g->n_edges - 1);

    for(int i = 0; i < g->n_edges && ds->n_sets > 1; i++){
        int u = edges[i].src;
        int v = edges[i].dest;
        float w = edges[i].w;
        if(find_set(ds,u) != find_set(ds,v)){
            graph_insert_edge(mst_graph,u,v,w);
            union_set(ds,u,v);
            A[k] = edges[i];
            k++;
        }
    }

    delete[] edges;
    disjoint_set_delete(ds);
    return mst_graph;
}

// Stampa gli ultimi archi selezionati, dal piu recente al meno recente.
void print_last_edges(const weight_edge_t *A, int m, int count,
                      const string *names){
    if(count < 0 || count > m) return;
    for(int i = m - 1; i >= m - count; i--){
        cout << "Fusione " << i + 1 << ": "
             << names[A[i].src] << " -- " << names[A[i].dest]
             << " | " << A[i].w << " km" << endl;
    }
}

// Ricostruzione dei cluster ripetendo solo le prime V-C fusioni.
// Valido anche per una foresta, se C >= V-m.
disjoint_set_t *build_clusters(const weight_edge_t *A, int n, int m, int C){
    if(C < 1 || C > n || C < n - m) return nullptr;
    disjoint_set_t *ds = disjoint_set_new(n);
    for(int i = 1; i <= n; i++) make_set(ds,i);
    for(int i = 0; i < n - C; i++)
        union_set(ds,A[i].src,A[i].dest);
    return ds;
}

// Assegna un numero progressivo a ciascun cluster, usando il rappresentante.
// L'array cluster, indicizzato da 1, e' allocato dal chiamante.
int label_clusters(disjoint_set_t *ds, int *cluster){
    int n = ds->n_elements;
    int *root_label = new int[n + 1]();
    int count = 0;
    for(int i = 1; i <= n; i++){
        int root = find_set(ds,i);
        if(root_label[root] == 0) root_label[root] = ++count;
        cluster[i] = root_label[root];
    }
    delete[] root_label;
    return count;
}

void print_clusters(const int *cluster, const string *names, int n, int C){
    for(int c = 1; c <= C; c++){
        cout << "\nCluster " << c << ":" << endl;
        int count = 0;
        for(int i = 1; i <= n; i++){
            if(cluster[i] == c){
                cout << "  " << names[i] << endl;
                count++;
            }
        }
        cout << "Totale: " << count << endl;
    }
}

// BONUS: MST completo, con gli archi esclusi dal clustering in rosso.
bool export_dot(const char *filename, const weight_edge_t *A, int n, int m,
                const string *names, const int *cluster, int C){
    ofstream out(filename);
    if(!out) return false;
    const char *colors[] = {"lightblue", "palegreen", "khaki", "plum",
                            "lightsalmon", "lightcyan", "pink", "wheat"};
    out << "graph MST {\n  graph [overlap=false];\n"
        << "  node [style=filled];\n";
    for(int i = 1; i <= n; i++){
        out << "  " << i << " [label=\"" << names[i]
            << " (C" << cluster[i] << ")\", fillcolor=\""
            << colors[(cluster[i]-1)%8] << "\"];\n";
    }
    for(int i = 0; i < m; i++){
        out << "  " << A[i].src << " -- " << A[i].dest
            << " [label=\"" << A[i].w << " km\"";
        if(i >= n - C) out << ", color=red, penwidth=3, style=dashed";
        out << "];\n";
    }
    out << "}\n";
    return static_cast<bool>(out);
}

int main(){
    const int N = 107;
    const int C = 3; // Numero di cluster desiderati: modificabile.
    string *names = new string[N + 1];
    float **dist = load_distances("distanze_linea_aria_capoluoghi_con_id.csv", N, names);
    if(dist == nullptr){
        delete[] names;
        return 1;
    }

    graph_t *g = graph_from_distances(dist,N);
    distances_delete(dist,N);
    weight_edge_t *A = new weight_edge_t[N - 1];
    graph_t *mst = mst_kruskal(g,A);
    int m = mst->n_edges;
    cout << "Vertici: " << N << " | Archi originali: " << g->n_edges
         << " | Archi selezionati: " << m << endl;
    double total = 0;
    for(int i = 0; i < m; i++) total += A[i].w;
    cout << "Peso totale: " << total << " km" << endl;

    disjoint_set_t *ds = build_clusters(A,N,m,C);
    if(ds != nullptr){
        cout << "\nUltimi archi esclusi per ottenere " << C << " cluster:" << endl;
        print_last_edges(A,m,m - (N-C),names);
        int *cluster = new int[N+1];
        int count = label_clusters(ds,cluster);
        print_clusters(cluster,names,N,count);
        if(!export_dot("mst.dot",A,N,m,names,cluster,C))
            cerr << "Errore scrittura mst.dot" << endl;
        delete[] cluster;
        disjoint_set_delete(ds);
    }else{
        cerr << "Numero di cluster non realizzabile" << endl;
    }
    delete[] A;
    graph_delete(mst);
    graph_delete(g);
    delete[] names;
    return 0;
}
