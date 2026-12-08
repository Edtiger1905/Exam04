/*
** ============================ CONCETTI DI BASE ============================
**
** PARSER A DISCESA RICORSIVA: una funzione per ogni livello della
** grammatica. La PRECEDENZA degli operatori e' data dalla profondita':
** chi sta piu' in basso si calcola per primo.
**
**      expr   :=  term   ( '+' term   )*      somme   (priorita' bassa)
**      term   :=  factor ( '*' factor )*      prodotti (priorita' alta)
**      factor :=  CIFRA  |  '(' expr ')'      numeri e parentesi
**
** Esempio "3+4*5":
**      expr chiama term -> factor -> 3
**      vede '+', chiama term -> factor -> 4, vede '*', factor -> 5 -> 20
**      expr: 3 + 20 = 23     (il * e' stato risolto PRIMA del +)
**
** RICORSIONE: le parentesi fanno ripartire tutto da expr():
**      factor -> '(' -> expr -> term -> factor ... -> ')'
**
** PUNTATORE GLOBALE s: punta al carattere corrente della stringa.
**      Ogni funzione "consuma" caratteri facendo s++.
**      *s == '\0' significa fine input.
**
** ERRORI: appena si trova un carattere inatteso si stampa il messaggio
**      e si esce con codice 1 (il subject lo richiede).
** ==========================================================================
*/

#include "vbc.h"

char *s;    // carattere corrente dell'espressione (condiviso da tutte le funzioni)

// Stampa l'errore ed esce con 1.
// c != 0 -> carattere inatteso; c == 0 -> la stringa e' finita troppo presto.
void error(char c)
{
    if (c)
        printf("Unexpected token '%c'\n", c);
    else
        printf("Unexpected end of input\n");
    exit(1);
}

// factor: una singola cifra oppure un'espressione tra parentesi.
int factor(void)
{
    // Caso 1: cifra. La converto in numero ('7' - '0' = 7)
    // e avanzo di un carattere (s++ dopo aver letto *s).
    if (isdigit(*s))
        return (*s++ - '0');

    // Caso 2: parentesi aperta.
    if (*s == '(')
    {
        s++;                    // consumo '('
        int val = expr();       // ricomincio da capo: dentro le parentesi
                                // c'e' un'espressione completa
        if (*s != ')')          // dopo l'espressione DEVE esserci ')'
            error(*s);          // altrimenti errore (anche *s == '\0')
        s++;                    // consumo ')'
        return (val);
    }

    // Caso 3: ne' cifra ne' '(' (es. '+', ')', '*' o fine stringa).
    // Se *s e' '\0' error stampa "Unexpected end of input" (es. "1+").
    error(*s);
    return (0);                 // mai raggiunto (error fa exit), serve solo
                                // per non avere warning di mancato return
}

// term: factor ('*' factor)*   -> gestisce le moltiplicazioni.
int term(void)
{
    int val = factor();         // il primo operando c'e' sempre
    while (*s == '*')           // finche' trovo '*' continuo a moltiplicare
    {
        s++;                    // consumo '*'
        val *= factor();        // moltiplico per il prossimo operando
    }
    return (val);               // quando non c'e' piu' '*' mi fermo
}

// expr: term ('+' term)*   -> gestisce le somme.
// Chiama term(), quindi i prodotti sono gia' risolti: da qui la precedenza.
int expr(void)
{
    int val = term();
    while (*s == '+')
    {
        s++;                    // consumo '+'
        val += term();
    }
    return (val);
}

int main(int argc, char **argv)
{
    if (argc != 2)              // serve esattamente un argomento
        return (1);

    s = argv[1];                // parto dal primo carattere
    int result = expr();        // calcolo tutta l'espressione

    // Se expr() e' finita ma restano caratteri, c'era qualcosa di
    // inatteso. Tipico: "1+2)" -> expr si ferma sulla ')' non appaiata.
    if (*s)
        error(*s);

    printf("%d\n", result);
    return (0);
}