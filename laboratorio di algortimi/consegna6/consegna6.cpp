#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Consegna 6
// Gruppo di lavoro: Fulvio Angelo Perrone, Luca Chierchia
//
// compilazione: g++ consegna6.cpp -o consegna6
// uso:          ./consegna6 versione1.cpp versione2.cpp [-l] [-s]
//                  -l  mostra la versione 2 riga per riga con marcatori (' ' uguale, '~' modificata, '+' nuova)
//                  -s  stampa anche la "stringa di cambiamento" (= ~ ! - +) dell'intero allineamento
//
// Punto di partenza: lezione21.cpp (funzione allinea(): matrice dei punteggi M,
// matrice dei predecessori P, ricostruzione a ritroso). Cambiamenti principali:
//
// 1) Si allineano TOKEN e non caratteri (opzione prevista dalla consegna): ogni
//    token (identificatore, numero, parola chiave, operatore, parentesi, ';' ...)
//    e' un "carattere" dell'alfabeto, e fscore() diventa token_score(). Gli spazi,
//    i tab e gli a-capo non producono token: possono essere aggiunti o tolti
//    senza nessuna penalita' (parte opzionale della consegna).
//
// 2) PRIORITA' ALLA STRUTTURA. Ad ogni token si associa la profondita' di
//    annidamento delle graffe (bd) e delle tonde/quadre (pd). Il punteggio
//      - premia di piu' il match di token strutturali ( { } ( ) [ ] ; ),
//      - costa di piu' inserire/cancellare i token strutturali,
//      - penalizza ogni coppia di token con profondita' diverse
//        (2 per ogni livello di graffe, 1 per ogni livello di tonde).
//    Cosi' i corpi annidati (un for con dentro un if) tendono ad essere
//    allineati con il corpo corrispondente e non con codice di un altro blocco.
//
// 3) TOLLERANZA ALLE MODIFICHE. Due identificatori diversi (variabile rinominata)
//    hanno punteggio 0: meglio di cancellazione + inserimento (-4), quindi
//    vengono allineati come "rinomina". Un identificatore contro un numero
//    (o contro un'altra classe di token) costa -5/-6: peggio di cancellazione
//    + inserimento, quindi non vengono mai confusi.
//
// 4) Per risparmiare memoria la matrice dei punteggi e' tenuta su due sole righe;
//    serve per intero solo la matrice P dei predecessori.
//
// Output: lista di azioni (cancella '-', inserisci '+', rinomina/modifica '~',
// sostituzione con token di tipo diverso '!'), riepilogo delle rinomine,
// statistiche, opzionalmente la stringa di cambiamento.

/// classi di token
const int T_IDENT = 0;
const int T_KEYW = 1;
const int T_NUM = 2;
const int T_STR = 3;
const int T_COMMENT = 4;
const int T_PREPROC = 5;
const int T_OBRACE = 6; // {
const int T_CBRACE = 7; // }
const int T_OPAR = 8;   // ( [
const int T_CPAR = 9;   // ) ]
const int T_SEMI = 10;  // ;
const int T_COMMA = 11; // ,
const int T_OP = 12;    // altri operatori

const char *KEYWORDS[] = {"if", "else", "for", "while", "do", "switch", "case", "default", "break",
                          "continue", "return", "int", "float", "double", "char", "void", "bool",
                          "long", "short", "unsigned", "signed", "struct", "typedef", "const",
                          "static", "new", "delete", "class", "using", "namespace", "sizeof",
                          "true", "false", "NULL", "enum", "template", "typename", "public",
                          "private", "string", "auto", NULL};

struct token {
    const char *s; /// puntatore al testo (dentro il buffer del file)
    int len;
    int cls;
    int line; /// riga (da 1)
    int bd;   /// profondita' graffe
    int pd;   /// profondita' tonde/quadre
};

/// file in memoria
struct source {
    char *buf;
    int size;
    token *tok;
    int ntok;
    int nlines;
};

int is_keyword(const char *s, int len) {
    for (int i = 0; KEYWORDS[i] != NULL; i++)
        if ((int)strlen(KEYWORDS[i]) == len && strncmp(KEYWORDS[i], s, len) == 0)
            return 1;
    return 0;
}

int is_ident_start(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

int is_digit(char c) {
    return c >= '0' && c <= '9';
}

/// legge il file in un buffer; restituisce 0 se errore
int load_file(const char *name, source *src) {
    FILE *f = fopen(name, "rb");
    if (f == NULL)
        return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    src->buf = new char[sz + 2];
    src->size = (int)fread(src->buf, 1, sz, f);
    src->buf[src->size] = 0;
    fclose(f);
    return 1;
}

/// aggiunge un token
void add_token(source *src, int start, int end, int cls, int line, int bd, int pd) {
    token *t = &src->tok[src->ntok++];
    t->s = src->buf + start;
    t->len = end - start;
    t->cls = cls;
    t->line = line;
    t->bd = bd;
    t->pd = pd;
}

/// scompone il sorgente in token; spazi, tab e a-capo vengono scartati
void tokenize(source *src) {
    src->tok = new token[src->size + 1]; /// al piu' un token per carattere
    src->ntok = 0;

    char *b = src->buf;
    int n = src->size;
    int i = 0;
    int line = 1;
    int bd = 0, pd = 0;
    int line_start = 1; /// 1 se prima di i, nella riga, ci sono solo spazi

    while (i < n) {
        char c = b[i];

        if (c == '\n') {
            line++;
            line_start = 1;
            i++;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
            continue;
        }

        int start = i;
        int start_line = line;

        if (c == '#' && line_start) { /// direttiva del preprocessore: tutta la riga
            while (i < n && b[i] != '\n')
                i++;
            add_token(src, start, i, T_PREPROC, start_line, bd, pd);
        } else if (c == '/' && i + 1 < n && b[i + 1] == '/') { /// commento di riga
            while (i < n && b[i] != '\n')
                i++;
            add_token(src, start, i, T_COMMENT, start_line, bd, pd);
        } else if (c == '/' && i + 1 < n && b[i + 1] == '*') { /// commento a blocchi
            i += 2;
            while (i + 1 < n && !(b[i] == '*' && b[i + 1] == '/')) {
                if (b[i] == '\n')
                    line++;
                i++;
            }
            i += 2;
            if (i > n)
                i = n;
            add_token(src, start, i, T_COMMENT, start_line, bd, pd);
        } else if (c == '"' || c == '\'') { /// stringa o carattere
            char q = c;
            i++;
            while (i < n && b[i] != q && b[i] != '\n') {
                if (b[i] == '\\')
                    i++;
                i++;
            }
            if (i < n && b[i] == q)
                i++;
            add_token(src, start, i, T_STR, start_line, bd, pd);
        } else if (is_ident_start(c)) { /// identificatore o parola chiave
            while (i < n && (is_ident_start(b[i]) || is_digit(b[i])))
                i++;
            add_token(src, start, i, is_keyword(b + start, i - start) ? T_KEYW : T_IDENT, start_line, bd, pd);
        } else if (is_digit(c) || (c == '.' && i + 1 < n && is_digit(b[i + 1]))) { /// numero
            while (i < n && (is_ident_start(b[i]) || is_digit(b[i]) || b[i] == '.' ||
                             ((b[i] == '+' || b[i] == '-') && (b[i - 1] == 'e' || b[i - 1] == 'E'))))
                i++;
            add_token(src, start, i, T_NUM, start_line, bd, pd);
        } else if (c == '{') {
            i++;
            add_token(src, start, i, T_OBRACE, start_line, bd, pd);
            bd++;
        } else if (c == '}') {
            i++;
            if (bd > 0)
                bd--;
            add_token(src, start, i, T_CBRACE, start_line, bd, pd);
        } else if (c == '(' || c == '[') {
            i++;
            add_token(src, start, i, T_OPAR, start_line, bd, pd);
            pd++;
        } else if (c == ')' || c == ']') {
            i++;
            if (pd > 0)
                pd--;
            add_token(src, start, i, T_CPAR, start_line, bd, pd);
        } else if (c == ';') {
            i++;
            add_token(src, start, i, T_SEMI, start_line, bd, pd);
        } else if (c == ',') {
            i++;
            add_token(src, start, i, T_COMMA, start_line, bd, pd);
        } else { /// operatore (anche a 2-3 caratteri)
            int len = 1;
            const char *op3[] = {"<<=", ">>=", "...", NULL};
            const char *op2[] = {"->", "++", "--", "==", "!=", "<=", ">=", "&&", "||", "+=", "-=",
                                 "*=", "/=", "%=", "&=", "|=", "^=", "<<", ">>", "::", NULL};
            for (int k = 0; op3[k] != NULL; k++)
                if (i + 2 < n && strncmp(b + i, op3[k], 3) == 0)
                    len = 3;
            if (len == 1)
                for (int k = 0; op2[k] != NULL; k++)
                    if (i + 1 < n && strncmp(b + i, op2[k], 2) == 0)
                        len = 2;
            i += len;
            add_token(src, start, i, T_OP, start_line, bd, pd);
        }
        line_start = 0;
    }
    src->nlines = line;
}

//////////////////////////////////////////////////
/// SCORING (al posto di fscore della lezione)
//////////////////////////////////////////////////

/// confronto ignorando spazi e tab (per commenti e direttive: solo gli spazi cambiano, non il contenuto)
int same_text_nows(const token &a, const token &b) {
    int i = 0, j = 0;
    while (true) {
        while (i < a.len && (a.s[i] == ' ' || a.s[i] == '\t' || a.s[i] == '\r'))
            i++;
        while (j < b.len && (b.s[j] == ' ' || b.s[j] == '\t' || b.s[j] == '\r'))
            j++;
        if (i >= a.len || j >= b.len)
            return i >= a.len && j >= b.len;
        if (a.s[i] != b.s[j])
            return 0;
        i++;
        j++;
    }
}

int same_text(const token &a, const token &b) {
    if (a.cls == T_COMMENT || a.cls == T_PREPROC)
        return a.cls == b.cls && same_text_nows(a, b);
    return a.len == b.len && strncmp(a.s, b.s, a.len) == 0;
}

int is_structural(int cls) {
    return cls == T_OBRACE || cls == T_CBRACE || cls == T_OPAR || cls == T_CPAR || cls == T_SEMI;
}

/// punteggio di match tra due token identici
int match_score(int cls) {
    switch (cls) {
    case T_OBRACE:
    case T_CBRACE:
        return 6;
    case T_SEMI:
        return 4;
    case T_KEYW:
        return 4;
    case T_OPAR:
    case T_CPAR:
        return 3;
    case T_IDENT:
    case T_NUM:
    case T_STR:
    case T_PREPROC:
        return 3;
    default: /// virgola, operatori, commenti
        return 2;
    }
}

/// costo di inserimento/cancellazione di un token (negativo)
int gap_score(const token &t) {
    switch (t.cls) {
    case T_OBRACE:
    case T_CBRACE:
        return -5;
    case T_OPAR:
    case T_CPAR:
    case T_SEMI:
        return -3;
    case T_COMMA:
    case T_COMMENT:
        return -1;
    default:
        return -2;
    }
}

/// punteggio dell'accoppiamento di due token
int token_score(const token &a, const token &b) {
    /// penalita' per profondita' di annidamento diversa (priorita' alla struttura)
    int p = 2 * abs(a.bd - b.bd) + abs(a.pd - b.pd);

    if (a.cls == b.cls) {
        if (same_text(a, b))
            return match_score(a.cls) - p;
        /// stessa classe, testo diverso
        switch (a.cls) {
        case T_IDENT: /// variabile rinominata: meglio di cancella + inserisci (-4)
        case T_NUM:   /// costante modificata
        case T_STR:
        case T_COMMENT:
        case T_PREPROC:
            return 0 - p;
        case T_OPAR: /// '(' contro '['
        case T_CPAR:
            return -4 - p;
        default: /// parola chiave o operatore diverso
            return -2 - p;
        }
    }
    /// classi diverse: peggio di cancellazione + inserimento, cosi' non si confondono
    if (is_structural(a.cls) || is_structural(b.cls))
        return -8 - p;
    if ((a.cls == T_IDENT && b.cls == T_NUM) || (a.cls == T_NUM && b.cls == T_IDENT))
        return -6 - p; /// identificatore mai confuso con un numero
    return -5 - p;
}

//////////////////////////////////////////////////
/// NEEDLEMAN-WUNSCH sui token
//////////////////////////////////////////////////

/// predecessori: 'D' diagonale (match/sostituzione), 'U' cancellazione (da i-1), 'L' inserimento (da j-1)
char **P;

int *op_a; /// indice del token nella versione 1 (-1 se inserimento)
int *op_b; /// indice del token nella versione 2 (-1 se cancellazione)
char *op_k; /// '=' uguale, '~' stessa classe ma diverso, '!' classe diversa, '-' cancellato, '+' inserito
int n_ops = 0;

int allinea(source *A, source *B) {
    int n = A->ntok;
    int m = B->ntok;

    int *prev = new int[m + 1];
    int *cur = new int[m + 1];

    P = new char *[n + 1];
    for (int i = 0; i <= n; i++)
        P[i] = new char[m + 1];

    /// riga 0: solo inserimenti
    prev[0] = 0;
    P[0][0] = 'D';
    for (int j = 1; j <= m; j++) {
        prev[j] = prev[j - 1] + gap_score(B->tok[j - 1]);
        P[0][j] = 'L';
    }

    for (int i = 1; i <= n; i++) {
        /// colonna 0: solo cancellazioni
        cur[0] = prev[0] + gap_score(A->tok[i - 1]);
        P[i][0] = 'U';

        for (int j = 1; j <= m; j++) {
            int diag = prev[j - 1] + token_score(A->tok[i - 1], B->tok[j - 1]);
            int up = prev[j] + gap_score(A->tok[i - 1]);
            int left = cur[j - 1] + gap_score(B->tok[j - 1]);

            /// massimo dei tre; a parita' preferisco diagonale, poi cancellazione
            int best = diag;
            char from = 'D';
            if (up > best) {
                best = up;
                from = 'U';
            }
            if (left > best) {
                best = left;
                from = 'L';
            }
            cur[j] = best;
            P[i][j] = from;
        }

        int *t = prev;
        prev = cur;
        cur = t;
    }
    int score = prev[m];

    /// ricostruzione a ritroso
    op_a = new int[n + m + 1];
    op_b = new int[n + m + 1];
    op_k = new char[n + m + 1];
    n_ops = 0;

    int i = n, j = m;
    while (i > 0 || j > 0) {
        char c = P[i][j];
        if (c == 'D') {
            op_a[n_ops] = i - 1;
            op_b[n_ops] = j - 1;
            const token &ta = A->tok[i - 1];
            const token &tb = B->tok[j - 1];
            if (same_text(ta, tb) && ta.cls == tb.cls)
                op_k[n_ops] = '=';
            else if (ta.cls == tb.cls)
                op_k[n_ops] = '~';
            else
                op_k[n_ops] = '!';
            i--;
            j--;
        } else if (c == 'U') {
            op_a[n_ops] = i - 1;
            op_b[n_ops] = -1;
            op_k[n_ops] = '-';
            i--;
        } else {
            op_a[n_ops] = -1;
            op_b[n_ops] = j - 1;
            op_k[n_ops] = '+';
            j--;
        }
        n_ops++;
    }

    /// inverto (sono in ordine dalla fine all'inizio)
    for (int k = 0; k < n_ops / 2; k++) {
        int t = op_a[k];
        op_a[k] = op_a[n_ops - 1 - k];
        op_a[n_ops - 1 - k] = t;
        t = op_b[k];
        op_b[k] = op_b[n_ops - 1 - k];
        op_b[n_ops - 1 - k] = t;
        char tc = op_k[k];
        op_k[k] = op_k[n_ops - 1 - k];
        op_k[n_ops - 1 - k] = tc;
    }

    for (int r = 0; r <= n; r++)
        delete[] P[r];
    delete[] P;
    delete[] prev;
    delete[] cur;

    return score;
}

//////////////////////////////////////////////////
/// OUTPUT
//////////////////////////////////////////////////

#define MAXSHOW 90

/// stampa i token op[from..to] del lato 'a' (versione 1) o 'b' (versione 2), separati da spazio
void print_run_text(source *S, int *idx, int from, int to) {
    int shown = 0;
    for (int k = from; k <= to; k++) {
        if (idx[k] < 0)
            continue;
        const token &t = S->tok[idx[k]];
        int len = t.len;
        if (shown + len > MAXSHOW) {
            printf("...");
            return;
        }
        printf("%.*s", len, t.s);
        shown += len + 1;
        if (k < to)
            printf(" ");
    }
}

/// intervallo di righe [lo,hi] dei token op[from..to] dal lato dato
void run_lines(source *S, int *idx, int from, int to, int *lo, int *hi) {
    *lo = -1;
    *hi = -1;
    for (int k = from; k <= to; k++) {
        if (idx[k] < 0)
            continue;
        int l = S->tok[idx[k]].line;
        if (*lo == -1 || l < *lo)
            *lo = l;
        if (*hi == -1 || l > *hi)
            *hi = l;
    }
}

void print_lines(int lo, int hi) {
    if (lo == hi)
        printf("r.%d", lo);
    else
        printf("r.%d-%d", lo, hi);
}

/// riepilogo di coppie (vecchio --> nuovo) con conteggio
struct pair_count {
    char a[64];
    char b[64];
    int n;
};

pair_count *pairs_id;
int n_pairs_id = 0;
pair_count *pairs_num;
int n_pairs_num = 0;

void add_pair(pair_count *arr, int *cnt, const token &a, const token &b) {
    char sa[64], sb[64];
    int la = a.len < 63 ? a.len : 63;
    int lb = b.len < 63 ? b.len : 63;
    memcpy(sa, a.s, la);
    sa[la] = 0;
    memcpy(sb, b.s, lb);
    sb[lb] = 0;
    for (int k = 0; k < *cnt; k++)
        if (strcmp(arr[k].a, sa) == 0 && strcmp(arr[k].b, sb) == 0) {
            arr[k].n++;
            return;
        }
    strcpy(arr[*cnt].a, sa);
    strcpy(arr[*cnt].b, sb);
    arr[*cnt].n = 1;
    (*cnt)++;
}

void print_pairs(pair_count *arr, int cnt, const char *title) {
    printf("\n%s\n", title);
    if (cnt == 0) {
        printf("  nessuna\n");
        return;
    }
    /// ordinamento per numero di occorrenze decrescente (selezione)
    for (int i = 0; i < cnt; i++) {
        int best = i;
        for (int j = i + 1; j < cnt; j++)
            if (arr[j].n > arr[best].n)
                best = j;
        pair_count t = arr[i];
        arr[i] = arr[best];
        arr[best] = t;
    }
    for (int i = 0; i < cnt; i++)
        printf("  %-28s --> %-28s (%d occorrenze)\n", arr[i].a, arr[i].b, arr[i].n);
}

void print_report(source *A, source *B, int score, int show_lines, int show_string, const char *nameA, const char *nameB) {
    int c_eq = 0, c_sub = 0, c_rep = 0, c_del = 0, c_ins = 0;
    for (int k = 0; k < n_ops; k++) {
        switch (op_k[k]) {
        case '=':
            c_eq++;
            break;
        case '~':
            c_sub++;
            break;
        case '!':
            c_rep++;
            break;
        case '-':
            c_del++;
            break;
        case '+':
            c_ins++;
            break;
        }
    }

    printf("CONFRONTO STRUTTURALE (Needleman-Wunsch su token)\n");
    printf("Versione 1: %s (%d righe, %d token)\n", nameA, A->nlines, A->ntok);
    printf("Versione 2: %s (%d righe, %d token)\n", nameB, B->nlines, B->ntok);
    printf("Punteggio di allineamento: %d\n", score);
    printf("Token uguali: %d | rinominati/modificati: %d | sostituiti da token di altro tipo: %d | cancellati: %d | inseriti: %d\n",
           c_eq, c_sub, c_rep, c_del, c_ins);
    int maxn = A->ntok > B->ntok ? A->ntok : B->ntok;
    printf("Somiglianza (token uguali / token della versione piu' lunga): %.1f%%\n", 100.0 * c_eq / maxn);

    pairs_id = new pair_count[n_ops + 1];
    pairs_num = new pair_count[n_ops + 1];

    printf("\nLISTA DELLE AZIONI (solo le differenze)\n");
    printf("  '-' cancellato dalla versione 1, '+' inserito nella versione 2, '~' rinominato/modificato, '!' sostituito con token di altro tipo\n");

    int last_a_line = 0, last_b_line = 0;
    int hunks = 0;
    int k = 0;
    while (k < n_ops) {
        if (op_k[k] == '=') {
            last_a_line = A->tok[op_a[k]].line;
            last_b_line = B->tok[op_b[k]].line;
            k++;
            continue;
        }
        /// blocco di modifiche consecutive [k, e]
        int e = k;
        while (e + 1 < n_ops && op_k[e + 1] != '=')
            e++;

        int alo, ahi, blo, bhi;
        run_lines(A, op_a, k, e, &alo, &ahi);
        run_lines(B, op_b, k, e, &blo, &bhi);

        hunks++;
        printf("\n@@ ");
        if (alo == -1)
            printf("v1: dopo r.%d", last_a_line);
        else {
            printf("v1: ");
            print_lines(alo, ahi);
        }
        printf("  |  ");
        if (blo == -1)
            printf("v2: dopo r.%d", last_b_line);
        else {
            printf("v2: ");
            print_lines(blo, bhi);
        }
        printf(" @@\n");

        /// dentro al blocco: raggruppo le operazioni consecutive dello stesso tipo
        int s = k;
        while (s <= e) {
            int t = s;
            while (t + 1 <= e && op_k[t + 1] == op_k[s])
                t++;

            int l1, l2, l3, l4;
            run_lines(A, op_a, s, t, &l1, &l2);
            run_lines(B, op_b, s, t, &l3, &l4);

            if (op_k[s] == '-') {
                printf("  - ");
                print_lines(l1, l2);
                printf(": ");
                print_run_text(A, op_a, s, t);
                printf("\n");
            } else if (op_k[s] == '+') {
                printf("  + ");
                print_lines(l3, l4);
                printf(": ");
                print_run_text(B, op_b, s, t);
                printf("\n");
            } else {
                printf("  %c ", op_k[s]);
                print_lines(l1, l2);
                printf(" --> ");
                print_lines(l3, l4);
                printf(": ");
                print_run_text(A, op_a, s, t);
                printf("  -->  ");
                print_run_text(B, op_b, s, t);
                printf("\n");
            }
            s = t + 1;
        }
        k = e + 1;
    }
    printf("\nBlocchi di differenze: %d\n", hunks);

    /// rinomine e costanti modificate
    for (int q = 0; q < n_ops; q++)
        if (op_k[q] == '~') {
            const token &ta = A->tok[op_a[q]];
            const token &tb = B->tok[op_b[q]];
            if (ta.cls == T_IDENT)
                add_pair(pairs_id, &n_pairs_id, ta, tb);
            else if (ta.cls == T_NUM)
                add_pair(pairs_num, &n_pairs_num, ta, tb);
        }
    print_pairs(pairs_id, n_pairs_id, "RIEPILOGO RINOMINE DI IDENTIFICATORI (versione 1 --> versione 2)");
    print_pairs(pairs_num, n_pairs_num, "COSTANTI NUMERICHE MODIFICATE");

    /// vista riga per riga della versione 2
    if (show_lines) {
        int *tot = new int[B->nlines + 2];
        int *ins = new int[B->nlines + 2];
        int *mod = new int[B->nlines + 2];
        for (int l = 0; l < B->nlines + 2; l++)
            tot[l] = ins[l] = mod[l] = 0;
        for (int q = 0; q < B->ntok; q++)
            tot[B->tok[q].line]++;
        for (int q = 0; q < n_ops; q++) {
            if (op_k[q] == '+')
                ins[B->tok[op_b[q]].line]++;
            else if (op_k[q] == '~' || op_k[q] == '!')
                mod[B->tok[op_b[q]].line]++;
        }

        printf("\nVERSIONE 2 RIGA PER RIGA (' ' invariata, '~' modificata, '+' interamente nuova)\n");
        int line = 1;
        int i = 0;
        while (i <= B->size) {
            int j = i;
            while (j < B->size && B->buf[j] != '\n')
                j++;
            if (j > i || j < B->size || i < B->size) {
                char mark = ' ';
                if (tot[line] > 0 && ins[line] == tot[line])
                    mark = '+';
                else if (ins[line] + mod[line] > 0)
                    mark = '~';
                int len = j - i;
                if (len > 0 && B->buf[j - 1] == '\r')
                    len--;
                printf("%4d %c| %.*s\n", line, mark, len, B->buf + i);
            }
            line++;
            i = j + 1;
        }

        /// righe della versione 1 senza corrispondenza
        int *totA = new int[A->nlines + 2];
        int *del = new int[A->nlines + 2];
        for (int l = 0; l < A->nlines + 2; l++)
            totA[l] = del[l] = 0;
        for (int q = 0; q < A->ntok; q++)
            totA[A->tok[q].line]++;
        for (int q = 0; q < n_ops; q++)
            if (op_k[q] == '-')
                del[A->tok[op_a[q]].line]++;
        printf("\nRIGHE DELLA VERSIONE 1 ELIMINATE (tutti i token cancellati):");
        int cnt = 0;
        for (int l = 1; l <= A->nlines; l++)
            if (totA[l] > 0 && del[l] == totA[l]) {
                printf(" %d", l);
                cnt++;
            }
        if (cnt == 0)
            printf(" nessuna");
        printf("\n");
    }

    /// stringa di cambiamento
    if (show_string) {
        printf("\nSTRINGA DI CAMBIAMENTO ('=' uguale, '~' rinominato, '!' sostituito, '-' cancellato, '+' inserito)\n");
        for (int q = 0; q < n_ops; q++) {
            printf("%c", op_k[q]);
            if ((q + 1) % 100 == 0)
                printf("\n");
        }
        printf("\n");
    }
}

int main(int argc, char **argv) {
    const char *files[2] = {NULL, NULL};
    int nf = 0;
    int show_lines = 0, show_string = 0;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] == 'l')
            show_lines = 1;
        else if (argv[i][0] == '-' && argv[i][1] == 's')
            show_string = 1;
        else if (nf < 2)
            files[nf++] = argv[i];
    }

    if (nf < 2) {
        printf("Usage: %s versione1.cpp versione2.cpp [-l] [-s]\n", argv[0]);
        printf("  -l  vista riga per riga della versione 2\n");
        printf("  -s  stringa di cambiamento\n");
        return 1;
    }

    source A, B;
    if (!load_file(files[0], &A)) {
        printf("Impossibile aprire %s\n", files[0]);
        return 1;
    }
    if (!load_file(files[1], &B)) {
        printf("Impossibile aprire %s\n", files[1]);
        return 1;
    }

    tokenize(&A);
    tokenize(&B);

    int score = allinea(&A, &B);

    print_report(&A, &B, score, show_lines, show_string, files[0], files[1]);

    return 0;
}
