#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <string.h>

int main(void)
{
    int fd;
    struct termios tty;
    char cmd;

    // Ouverture du port USB CDC
    fd = open("/dev/ttyACM0", O_RDWR | O_NOCTTY);

    if (fd < 0)
    {
        perror("Erreur ouverture USB");
        return 1;
    }

    // Lecture configuration port serie
    if (tcgetattr(fd, &tty) != 0)
    {
        perror("tcgetattr");
        close(fd);
        return 1;
    }

    // Configuration port serie
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);

    tty.c_cflag &= ~PARENB;     // Pas de parite
    tty.c_cflag &= ~CSTOPB;     // 1 bit stop
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;          // 8 bits
    tty.c_cflag |= CREAD | CLOCAL;

    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_oflag &= ~OPOST;

    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 10;

    // Application configuration
    if (tcsetattr(fd, TCSANOW, &tty) != 0)
    {
        perror("tcsetattr");
        close(fd);
        return 1;
    }

    printf("\n===== STM32 LED CONTROL =====\n");
    printf("1 - Allumer LED\n");
    printf("0 - Eteindre LED\n");
    printf("q - Quitter\n");

    while (1)
    {
        printf("\nCommande : ");
        fflush(stdout);

        if (scanf(" %c", &cmd) != 1)
            break;

        if (cmd == 'q')
            break;

        if (cmd == '1' || cmd == '0')
        {
            if (write(fd, &cmd, 1) != 1)
            {
                perror("Erreur USB");
                break;
            }

            if (cmd == '1')
                printf("LED allumee\n");
            else
                printf("LED eteinte\n");
        }
        else
        {
            printf("Commande invalide\n");
        }
    }

    close(fd);

    return 0;
}
