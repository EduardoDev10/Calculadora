#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "calculadora.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
    char itens[400][512];
    int topo;
} PilhaStr;

void initPilhaStr(PilhaStr *p) { p->topo = -1; }
int vaziaStr(PilhaStr *p) { return p->topo == -1; }
void pushStr(PilhaStr *p, const char *s) { strcpy(p->itens[++p->topo], s); }
char *popStr(PilhaStr *p) { return (p->topo == -1 ? NULL : p->itens[p->topo--]); }
char *topoStr(PilhaStr *p) { return (p->topo == -1 ? NULL : p->itens[p->topo]); }

typedef struct {
    float itens[400];
    int topo;
} PilhaNum;

void initPilhaNum(PilhaNum *p) { p->topo = -1; }
void pushNum(PilhaNum *p, float v) { p->itens[++p->topo] = v; }
float popNum(PilhaNum *p) { return p->itens[p->topo--]; }

int ehOperadorChar(char c) {
    return (c=='+'||c=='-'||c=='*'||c=='/'||c=='%'||c=='^');
}

int prioridadeOp(const char *op) {
    if (strcmp(op, "+")==0 || strcmp(op, "-")==0) return 1;
    if (strcmp(op, "*")==0 || strcmp(op, "/")==0 || strcmp(op, "%")==0) return 2;
    if (strcmp(op, "^")==0) return 3;
    return 0;
}

int ehFuncao(const char *tok) {
    return (!strcmp(tok,"sen") || !strcmp(tok,"cos") || !strcmp(tok,"tg") ||
            !strcmp(tok,"log") || !strcmp(tok,"raiz"));
}

char **tokenizarInfixa(const char *s, int *nTokens) {
    char **tokens;
    int i, j, idx, L;

    tokens = (char**) malloc(256 * sizeof(char*));
    for (i=0; i<256; i++) tokens[i] = NULL;

    idx = 0;
    i = 0;
    L = strlen(s);

    while (i < L) {
        if (isspace(s[i])) { i++; continue; }

        if (isdigit(s[i]) || (s[i]=='.' && i+1<L && isdigit(s[i+1]))) {
            j = i;
            while (j < L && (isdigit(s[j]) || s[j]=='.')) j++;

            tokens[idx] = (char*) malloc(j-i+1);
            strncpy(tokens[idx], s+i, j-i);
            tokens[idx][j-i] = '\0';

            idx++;
            i = j;
            continue;
        }

        if (isalpha(s[i])) {
            j = i;
            while (j < L && isalpha(s[j])) j++;

            tokens[idx] = (char*) malloc(j-i+1);
            strncpy(tokens[idx], s+i, j-i);
            tokens[idx][j-i] = '\0';

            idx++;
            i = j;
            continue;
        }

        if (s[i]=='(' || s[i]==')' || ehOperadorChar(s[i])) {
            tokens[idx] = (char*) malloc(2);
            tokens[idx][0] = s[i];
            tokens[idx][1] = '\0';
            idx++;
            i++;
            continue;
        }

        i++;
    }

    *nTokens = idx;
    return tokens;
}

char *getFormaPosFixa(char *infixa) {
    char **tokens;
    int n, i;
    PilhaStr stack;
    char *out;
    int outlen;

    initPilhaStr(&stack);

    tokens = tokenizarInfixa(infixa, &n);

    out = (char*) malloc(2048);
    out[0] = '\0';
    outlen = 0;

    for (i = 0; i < n; i++) {
        char *tok = tokens[i];

        if (isdigit(tok[0]) || (tok[0]=='.' && isdigit(tok[1]))) {
            outlen += sprintf(out+outlen, "%s ", tok);
        }
        else if (isalpha(tok[0])) {
            pushStr(&stack, tok);
        }
        else if (!strcmp(tok,"(")) {
            pushStr(&stack, tok);
        }
        else if (!strcmp(tok,")")) {
            while (!vaziaStr(&stack) && strcmp(topoStr(&stack), "(")!=0) {
                outlen += sprintf(out+outlen, "%s ", popStr(&stack));
            }
            if (!vaziaStr(&stack)) popStr(&stack);

            if (!vaziaStr(&stack) && ehFuncao(topoStr(&stack))) {
                outlen += sprintf(out+outlen, "%s ", popStr(&stack));
            }
        }
        else {
            while (!vaziaStr(&stack) &&
                !ehFuncao(topoStr(&stack)) &&
                strcmp(topoStr(&stack),"(")!=0 &&
                prioridadeOp(topoStr(&stack)) >= prioridadeOp(tok)) {
                outlen += sprintf(out+outlen, "%s ", popStr(&stack));
            }
            pushStr(&stack, tok);
        }
    }

    while (!vaziaStr(&stack)) {
        outlen += sprintf(out+outlen, "%s ", popStr(&stack));
    }

    for (i=0; i<n; i++) {
        if (tokens[i]) free(tokens[i]);
    }
    free(tokens);

    if (outlen > 0 && out[outlen-1] == ' ')
        out[outlen-1] = '\0';

    return out;
}

char *getFormaInFixa(char *Str) {
    PilhaStr p;
    char token[256];
    int i = 0;

    initPilhaStr(&p);

    while (sscanf(Str+i, "%255s", token) == 1) {
        char expr[1024];
        char *a, *b;

        i += strlen(token) + 1;

        if (isdigit(token[0]) || (token[0]=='-' && isdigit(token[1])) || (token[0]=='.')) {
            pushStr(&p, token);
        }
        else if (ehFuncao(token)) {
            a = popStr(&p);
            if (!a) return NULL;

            sprintf(expr, "%s(%s)", token, a);
            pushStr(&p, expr);
        }
        else {
            b = popStr(&p);
            a = popStr(&p);
            if (!a || !b) return NULL;

            sprintf(expr, "(%s%s%s)", a, token, b);
            pushStr(&p, expr);
        }
    }

    return strdup(popStr(&p));
}

float getValorPosFixa(char *StrPosFixa) {
    PilhaNum p;
    char token[256];
    int i = 0;

    initPilhaNum(&p);

    while (sscanf(StrPosFixa+i, "%255s", token) == 1) {
        float a, b;
        i += strlen(token) + 1;

        if (isdigit(token[0]) || (token[0]=='-' && isdigit(token[1])) || token[0]=='.') {
            pushNum(&p, atof(token));
        }
        else if (!strcmp(token,"+")) { b = popNum(&p); a = popNum(&p); pushNum(&p, a+b); }
        else if (!strcmp(token,"-")) { b = popNum(&p); a = popNum(&p); pushNum(&p, a-b); }
        else if (!strcmp(token,"*")) { b = popNum(&p); a = popNum(&p); pushNum(&p, a*b); }
        else if (!strcmp(token,"/")) { b = popNum(&p); a = popNum(&p); pushNum(&p, a/b); }
        else if (!strcmp(token,"%")) { b = popNum(&p); a = popNum(&p); pushNum(&p, fmod(a,b)); }
        else if (!strcmp(token,"^")) { b = popNum(&p); a = popNum(&p); pushNum(&p, pow(a,b)); }

        else if (!strcmp(token,"sen")) { a = popNum(&p); pushNum(&p, sin(a*M_PI/180.0)); }
        else if (!strcmp(token,"cos")) { a = popNum(&p); pushNum(&p, cos(a*M_PI/180.0)); }
        else if (!strcmp(token,"tg"))  { a = popNum(&p); pushNum(&p, tan(a*M_PI/180.0)); }
        else if (!strcmp(token,"log")) { a = popNum(&p); pushNum(&p, log10(a)); }
        else if (!strcmp(token,"raiz")){ a = popNum(&p); pushNum(&p, sqrt(a)); }
    }

    return popNum(&p);
}

float getValorInFixa(char *infixa) {
    char *pos;
    float r;

    pos = getFormaPosFixa(infixa);
    r = getValorPosFixa(pos);

    free(pos);
    return r;
}
