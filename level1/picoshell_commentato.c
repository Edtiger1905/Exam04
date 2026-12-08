/*
** ============================ CONCETTI DI BASE ============================
**
** PIPELINE: ogni comando legge lo stdin dall'output del precedente e scrive
** lo stdout verso il successivo (come "ls | grep a | wc" nella shell).
** Il primo legge lo stdin vero, l'ultimo scrive sullo stdout vero.
**
** FILE DESCRIPTOR (fd): numero intero con cui il kernel identifica un file o
** una pipe aperti. 0 = stdin, 1 = stdout, 2 = stderr.
**
** pipe(fd): crea un canale con due estremita':
**      fd[0] = lettura, fd[1] = scrittura.
**      Cio' che scrivi in fd[1] esce da fd[0].
**
** fork(): duplica il processo. Ritorna 0 nel figlio, il pid del figlio nel
**      padre, -1 in caso di errore. Il figlio eredita COPIE degli fd aperti,
**      che puntano agli stessi oggetti del kernel (la pipe e' condivisa).
**
** dup2(old, new): fa puntare "new" allo stesso oggetto di "old".
**      dup2(fd[1], 1) = "scrivere su stdout equivale a scrivere nella pipe".
**
** execvp(file, argv): sostituisce il programma del processo con un altro.
**      Gli fd aperti SOPRAVVIVONO all'exec: il comando scrive sul suo stdout
**      senza sapere che e' una pipe.
**
** EOF SU PIPE: read() vede fine file solo quando TUTTE le copie
**      dell'estremita' di scrittura sono chiuse. Se un processo si dimentica
**      una fd[1] aperta, il comando che legge si blocca per sempre.
**      Per questo ci sono tanti close().
**
** PERCHE' TUTTI I FORK PRIMA DEI WAIT: la pipe ha un buffer limitato
**      (~64KB). Se aspettassi la fine di un comando prima di lanciare il
**      successivo, il primo si bloccherebbe a buffer pieno. I comandi devono
**      girare in contemporanea: prima si lanciano tutti, poi si aspetta.
** ==========================================================================
*/

#include <unistd.h>     // pipe, fork, dup2, close, execvp
#include <stdlib.h>     // exit
#include <sys/wait.h>   // wait

/*
** cmds e' un array di comandi terminato da NULL.
** Ogni cmds[i] e' un argv terminato da NULL, pronto per execvp.
** Esempio per "ls -l | wc":
**      char *c1[] = {"ls", "-l", NULL};
**      char *c2[] = {"wc", NULL};
**      char **cmds[] = {c1, c2, NULL};
** Ritorna 0 se tutto ok, 1 in caso di errore (dopo aver chiuso gli fd).
*/
int picoshell(char **cmds[])
{
    int     i = 0;      // indice del comando corrente
    int     in = 0;     // da dove leggera' il comando corrente:
                        // 0 = stdin vero (primo comando), altrimenti
                        // l'estremita' di lettura della pipe precedente
    int     fd[2];      // pipe corrente: collega il comando i al comando i+1
    int     ret = 0;    // valore di ritorno (0 ok, 1 errore)
    pid_t   pid;        // risultato di fork

    while (cmds[i])     // un giro per ogni comando
    {
        // Creo la pipe SOLO se esiste un comando successivo.
        // L'ultimo scrive sul vero stdout, quindi non gli serve una pipe
        // (e per lui fd contiene spazzatura: non va mai toccato).
        if (cmds[i + 1] && pipe(fd) < 0)
        {
            ret = 1;
            break ;     // esco dal ciclo, ma NON faccio return subito:
                        // devo ancora chiudere "in" e aspettare i figli
        }

        // Nasce il figlio che eseguira' cmds[i].
        if ((pid = fork()) < 0)
        {
            // fork fallito: la pipe appena creata va chiusa (niente leak).
            // "in" lo chiudo dopo il ciclo.
            if (cmds[i + 1])
                close(fd[0]), close(fd[1]);
            ret = 1;
            break ;
        }

        // ===================== CODICE DEL FIGLIO =====================
        if (pid == 0)
        {
            // Se non e' il primo comando: lo stdin diventa la pipe
            // precedente. Dopo dup2 l'fd 0 e' gia' una copia, quindi
            // l'originale "in" si chiude.
            if (in)
                dup2(in, 0), close(in);

            // Se non e' l'ultimo comando: lo stdout diventa l'estremita' di
            // scrittura della pipe corrente. Chiudo ENTRAMBI gli estremi
            // originali: fd[1] perche' gia' copiato su 1, fd[0] perche'
            // questo figlio non legge da questa pipe (la leggera' il
            // comando successivo).
            if (cmds[i + 1])
                dup2(fd[1], 1), close(fd[0]), close(fd[1]);

            // Il figlio diventa il comando richiesto.
            execvp(cmds[i][0], cmds[i]);

            // Se execvp ritorna, e' fallita. exit(1) e' fondamentale:
            // senza, il figlio continuerebbe il ciclo del padre e
            // lancerebbe lui i comandi successivi.
            exit(1);
        }

        // ===================== CODICE DEL PADRE =====================
        // (arriva qui solo il padre, il figlio ha fatto exec o exit)

        // La pipe precedente e' stata consegnata al figlio appena creato:
        // il padre non ne ha piu' bisogno. Se la tenesse aperta, il
        // lettore non vedrebbe mai EOF.
        if (in)
            close(in);
        in = 0;         // lo azzero per non richiuderlo due volte dopo

        // Se esiste un comando successivo: il padre chiude l'estremita' di
        // scrittura (la usa solo il figlio) e tiene quella di lettura in
        // "in": sara' lo stdin del prossimo comando.
        if (cmds[i + 1])
            close(fd[1]), in = fd[0];

        i++;            // passo al comando successivo
    }

    // Se sono uscito dal ciclo per un errore, "in" puo' contenere ancora
    // una pipe aperta: la chiudo. Nel caso normale in = 0, quindi non fa nulla
    // (e non chiudo mai lo stdin vero).
    if (in)
        close(in);

    // Aspetto TUTTI i figli. wait ritorna -1 quando non ce ne sono piu'.
    // Senza questo restano zombie e il padre potrebbe ritornare prima che
    // la pipeline abbia finito di stampare. Si arriva qui anche dopo un
    // errore, cosi' i figli gia' partiti vengono raccolti.
    while (wait(NULL) > 0)
        ;

    return ret;
}