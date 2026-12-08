/*
** ============================ CONCETTI DI BASE ============================
**
** OBIETTIVO: replicare popen(). Lanciare un comando e restituire UN fd con
** cui il padre:
**      'r' -> legge l'output del comando
**      'w' -> scrive l'input del comando
**
** FILE DESCRIPTOR (fd): numero intero con cui il kernel identifica un file o
** una pipe aperti. 0 = stdin, 1 = stdout, 2 = stderr.
**
** pipe(fd): crea un canale con due estremita':
**      fd[0] = lettura, fd[1] = scrittura.
**      Cio' che scrivi in fd[1] esce da fd[0].
**      Ritorna 0 se ok, -1 in caso di errore.
**
** fork(): duplica il processo. Ritorna 0 nel figlio, il pid del figlio nel
**      padre, -1 in caso di errore. Il figlio eredita COPIE degli fd aperti,
**      che puntano agli stessi oggetti del kernel: per questo la pipe va
**      creata PRIMA del fork, cosi' e' condivisa tra padre e figlio.
**
** dup2(old, new): fa puntare "new" allo stesso oggetto di "old".
**      dup2(fd[1], 1) = "scrivere su stdout equivale a scrivere nella pipe".
**
** execvp(file, argv): sostituisce il programma del processo con un altro.
**      Gli fd aperti SOPRAVVIVONO all'exec: il comando scrive sul suo stdout
**      senza sapere che e' una pipe.
**
** EOF SU PIPE: read() vede fine file solo quando TUTTE le copie
**      dell'estremita' di scrittura sono chiuse. Se il padre tiene aperta
**      una fd[1] di troppo, chi legge si blocca per sempre.
**      Per questo ogni processo chiude l'estremita' che non usa.
** ==========================================================================
*/

#include <stdlib.h>     // exit
#include <sys/types.h>  // pid_t
#include <unistd.h>     // pipe, fork, dup2, close, execvp

/*
** file: nome del comando (cercato nel PATH da execvp)
** av:   argv del comando, terminato da NULL (av[0] e' il nome del comando)
** type: 'r' o 'w'
** Ritorna l'fd da usare nel padre, oppure -1 in caso di errore.
*/
int ft_popen(const char *file, char *const av[], char type)
{
    int     fd[2];      // estremi della pipe: fd[0] lettura, fd[1] scrittura
    pid_t   pid;        // risultato di fork

    // Validazione: errore subito, prima di creare qualsiasi risorsa.
    if (!file || !av || (type != 'r' && type != 'w'))
        return -1;

    // Creo la pipe PRIMA del fork, altrimenti padre e figlio non
    // condividerebbero nulla. Se fallisce non c'e' niente da chiudere.
    if (pipe(fd) == -1)
        return -1;

    // Nasce il figlio. Da qui due processi eseguono lo stesso codice,
    // distinti dal valore di pid. Entrambi hanno fd[0] e fd[1] aperti.
    pid = fork();
    if (pid == -1)
    {
        // Fork fallito: non c'e' figlio, la pipe gia' creata va chiusa
        // per non perdere fd (leak).
        close(fd[0]);
        close(fd[1]);
        return -1;
    }

    // ===================== CODICE DEL FIGLIO =====================
    if (pid == 0)
    {
        if (type == 'r')
        {
            // Il padre vuole LEGGERE l'output del comando.
            // Il figlio non leggera' mai dalla pipe: chiude la lettura.
            close(fd[0]);

            // Lo stdout del figlio diventa l'estremita' di scrittura:
            // tutto cio' che il comando stampa finisce nella pipe.
            if (dup2(fd[1], 1) == -1)
                exit(1);

            // Dopo dup2 l'fd 1 e' gia' una copia di fd[1]:
            // l'originale e' inutile e si chiude.
            close(fd[1]);
        }
        else
        {
            // Il padre vuole SCRIVERE nell'input del comando.
            // Speculare: il figlio non scrivera' mai, chiude la scrittura.
            close(fd[1]);

            // Lo stdin del figlio diventa l'estremita' di lettura:
            // il comando riceve cio' che il padre scrive.
            if (dup2(fd[0], 0) == -1)
                exit(1);

            // L'originale e' inutile, si chiude.
            close(fd[0]);
        }

        // Il figlio diventa il comando richiesto.
        execvp(file, av);

        // Se execvp ritorna, e' fallita (es. comando inesistente).
        // exit(1) e' fondamentale: senza, il figlio continuerebbe a
        // eseguire il codice del padre.
        exit(1);
    }

    // ===================== CODICE DEL PADRE =====================
    // (arriva qui solo il padre: il figlio ha fatto exec o exit)
    // Il padre chiude l'estremita' che NON usa e restituisce quella
    // che usa.
    if (type == 'r')
    {
        // Il padre legge: chiude la scrittura. Fondamentale per l'EOF:
        // se la tenesse aperta, la read() non vedrebbe mai la fine
        // dell'output del figlio e si bloccherebbe.
        close(fd[1]);
        return fd[0];   // da qui il padre legge l'output del comando
    }
    else
    {
        // Il padre scrive: chiude la lettura.
        close(fd[0]);
        return fd[1];   // qui il padre scrive l'input del comando
    }
}