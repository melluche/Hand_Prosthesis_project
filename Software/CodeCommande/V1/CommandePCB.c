#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <string.h>

#define NB_SERVOS 9

/* Envoie une commande ASCII (terminee par \n) puis affiche la reponse */
static int envoyer(int fd, const char *cmd)
{
    char rep[160];
    size_t n = 0;

    if (write(fd, cmd, strlen(cmd)) != (ssize_t)strlen(cmd))
    {
        perror("Erreur USB (ecriture)");
        return -1;
    }

    /* Lecture de la reponse jusqu'au \n (timeout 1 s via VTIME) */
    while (n < sizeof(rep) - 1)
    {
        char c;
        ssize_t r = read(fd, &c, 1);
        if (r < 0) { perror("Erreur USB (lecture)"); return -1; }
        if (r == 0) { printf("  (pas de reponse)\n"); return 0; }
        if (c == '\n') break;
        rep[n++] = c;
    }
    rep[n] = '\0';
    printf("  -> %s\n", rep);
    return 0;
}

static void aide(void)
{
    printf("\n===== STM32 - COMMANDE DE %d SERVOS =====\n", NB_SERVOS);
    printf("  <n> <angle>   servo n (1-%d) a l'angle donne (degres)   ex: 3 90\n", NB_SERVOS);
    printf("  <n> p <pas>   definit le pas du servo n (degres)        ex: 3 p 5\n");
    printf("  <n> +         avance le servo n d'un pas                ex: 3 +\n");
    printf("  <n> -         recule le servo n d'un pas                ex: 3 -\n");
    printf("  * ...         meme chose pour tous les servos           ex: * 90\n");
    printf("  s             etat de tous les servos (angle/pas)\n");
    printf("  h             aide\n");
    printf("  q             quitter\n");
}

int main(int argc, char *argv[])
{
    const char *port = (argc > 1) ? argv[1] : "/dev/ttyACM0";
    int fd;
    struct termios tty;
    char ligne[64];

    fd = open(port, O_RDWR | O_NOCTTY);
    if (fd < 0)
    {
        perror("Erreur ouverture USB");
        return 1;
    }

    if (tcgetattr(fd, &tty) != 0)
    {
        perror("tcgetattr");
        close(fd);
        return 1;
    }

    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);

    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    tty.c_cflag |= CREAD | CLOCAL;

    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY | ICRNL | INLCR);
    tty.c_oflag &= ~OPOST;

    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 10;   /* timeout de lecture : 1 s */

    if (tcsetattr(fd, TCSANOW, &tty) != 0)
    {
        perror("tcsetattr");
        close(fd);
        return 1;
    }
    tcflush(fd, TCIOFLUSH);

    aide();

    while (1)
    {
        char t1[16] = "", t2[16] = "", t3[16] = "";
        char cmd[48];
        int id;

        printf("\n> ");
        fflush(stdout);

        if (fgets(ligne, sizeof(ligne), stdin) == NULL)
            break;

        int nb = sscanf(ligne, "%15s %15s %15s", t1, t2, t3);
        if (nb < 1)
            continue;

        if (strcmp(t1, "q") == 0) break;
        if (strcmp(t1, "h") == 0) { aide(); continue; }
        if (strcmp(t1, "s") == 0)
        {
            if (envoyer(fd, "G\n") < 0) break;
            continue;
        }

        /* Numero de servo : '*' = tous (id 0 dans le protocole) */
        if (strcmp(t1, "*") == 0)
            id = 0;
        else
        {
            id = atoi(t1);
            if (id < 1 || id > NB_SERVOS)
            {
                printf("Servo invalide (1-%d ou *)\n", NB_SERVOS);
                continue;
            }
        }

        if (nb == 2 && (strcmp(t2, "+") == 0 || strcmp(t2, "-") == 0))
        {
            snprintf(cmd, sizeof(cmd), "%s %d\n", t2, id);
        }
        else if (nb == 3 && strcmp(t2, "p") == 0)
        {
            snprintf(cmd, sizeof(cmd), "T %d %d\n", id, atoi(t3));
        }
        else if (nb == 2)
        {
            snprintf(cmd, sizeof(cmd), "S %d %d\n", id, atoi(t2));
        }
        else
        {
            printf("Commande invalide (h pour l'aide)\n");
            continue;
        }

        if (envoyer(fd, cmd) < 0)
            break;
    }

    close(fd);
    return 0;
}
