// Consegna 2 - Alberi binari
// Compilazione: g++ consegna2.cpp -o consegna2
// Gruppo di lavoro: Luca Chierchia && Fulvio Angelo Perrone
#include <iostream>
#include <stdlib.h>

using namespace std;

typedef struct node {
    int val;
    struct node *L;
    struct node *R;
} node_t;

node_t *node_new(int elem) {
    node_t *t = new node_t;
    t->val = elem;
    t->L = NULL;
    t->R = NULL;
    return t;
}

void tree_delete(node_t *n) {
    if (n == NULL)
        return;
    tree_delete(n->L);
    tree_delete(n->R);
    delete n;
}

// 1) FLIP: copia dell'albero con L e R scambiati in ogni nodo.
// Il sinistro della copia e' il flip del destro originale e viceversa.
node_t *flip(node_t *n) {
    if (n == NULL)
        return NULL;
    node_t *n1 = node_new(n->val);
    n1->L = flip(n->R);
    n1->R = flip(n->L);
    return n1;
}

// 2) PROFONDITA' E ALTEZZA di ogni nodo (radice: profondita' 0, foglia: altezza 0).
// La profondita' scende dalla radice (parametro depth, si parte da 0);
// l'altezza risale dalle foglie (valore restituito, albero vuoto = -1).
int height_depth(node_t *n, int depth) {
    if (n == NULL)
        return -1;
    int hL = height_depth(n->L, depth + 1);
    int hR = height_depth(n->R, depth + 1);
    int h = 1 + (hL > hR ? hL : hR);
    cout << "nodo " << n->val << ": profondita' = " << depth
         << ", altezza = " << h << endl;
    return h;
}

// 3) IS BALANCED in O(n): una sola visita che restituisce l'altezza del
// sottoalbero, oppure -2 (NOT_BALANCED) se in qualche nodo le altezze dei
// figli differiscono di piu' di 1. Il -2 risale fino alla radice.
const int NOT_BALANCED = -2;

int balanced_rec(node_t *n) {
    if (n == NULL)
        return -1;
    int hL = balanced_rec(n->L);
    if (hL == NOT_BALANCED)
        return NOT_BALANCED;
    int hR = balanced_rec(n->R);
    if (hR == NOT_BALANCED)
        return NOT_BALANCED;
    if (abs(hL - hR) > 1)
        return NOT_BALANCED;
    return 1 + (hL > hR ? hL : hR);
}

bool isBalanced(node_t *n) {
    return balanced_rec(n) != NOT_BALANCED;
}

// 4) IS COMPLETE (livelli pieni tranne l'ultimo, riempito da sinistra).
// Numero i nodi come in uno heap (radice 1, figli di i: 2i e 2i+1).
// Con N nodi, l'albero e' completo se e solo se nessun indice supera N.
int count_nodes(node_t *n) {
    if (n == NULL)
        return 0;
    return 1 + count_nodes(n->L) + count_nodes(n->R);
}

bool complete_rec(node_t *n, long index, int tot) {
    if (n == NULL)
        return true;
    if (index > tot)
        return false;
    return complete_rec(n->L, 2 * index, tot) &&
           complete_rec(n->R, 2 * index + 1, tot);
}

bool isComplete(node_t *n) {
    return complete_rec(n, 1, count_nodes(n));
}

// 5) LOWEST COMMON ANCESTOR (valori distinti, un nodo e' antenato di se stesso).
// Se n contiene a o b, restituisco n. Altrimenti cerco nei due sottoalberi:
// se entrambi trovano qualcosa, a e b sono da parti opposte e il LCA e' n;
// se ne trova uno solo, restituisco quel risultato.
node_t *lca_rec(node_t *n, int a, int b) {
    if (n == NULL)
        return NULL;
    if (n->val == a || n->val == b)
        return n;
    node_t *l = lca_rec(n->L, a, b);
    node_t *r = lca_rec(n->R, a, b);
    if (l != NULL && r != NULL)
        return n;
    return (l != NULL) ? l : r;
}

// valore del LCA, oppure -1 se non trovato
int lca(node_t *root, int a, int b) {
    node_t *res = lca_rec(root, a, b);
    return (res != NULL) ? res->val : -1;
}

// stampa l'albero in preorder con rientro per livello
void print_indented(node_t *n, int level) {
    if (n == NULL)
        return;
    for (int i = 0; i < level; i++)
        cout << "    ";
    cout << n->val << endl;
    print_indented(n->L, level + 1);
    print_indented(n->R, level + 1);
}

int main() {
    /*        1
             / \
            2   4
           /   / \
          3   5   6      */
    node_t *root = node_new(1);
    root->L = node_new(2);
    root->L->L = node_new(3);
    root->R = node_new(4);
    root->R->L = node_new(5);
    root->R->R = node_new(6);

    cout << "Albero:" << endl;
    print_indented(root, 0);

    cout << "\nProfondita' e altezza:" << endl;
    height_depth(root, 0);

    cout << "\nisBalanced: " << (isBalanced(root) ? "si" : "no") << endl;
    cout << "isComplete: " << (isComplete(root) ? "si" : "no") << endl;

    node_t *root_flip = flip(root);
    cout << "\nFlip:" << endl;
    print_indented(root_flip, 0);

    cout << "\nLCA(3, 5) = " << lca(root, 3, 5) << endl;
    cout << "LCA(5, 6) = " << lca(root, 5, 6) << endl;
    cout << "LCA(2, 3) = " << lca(root, 2, 3) << endl;

    tree_delete(root);
    tree_delete(root_flip);
    return 0;
}
