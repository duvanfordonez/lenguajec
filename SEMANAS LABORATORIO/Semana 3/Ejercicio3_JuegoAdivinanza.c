#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main() {
    int secreto, intento, intentos = 0;

    srand(time(NULL));
    secreto = rand() % 10 + 1;

    printf("Adivine el numero entre 1 y 10.\n");

    do {
        printf("Ingrese su numero: ");
        scanf("%d", &intento);
        intentos++;

        if (intento > secreto) {
            printf("El numero ingresado es mayor que el correcto.\n");
        } else if (intento < secreto) {
            printf("El numero ingresado es menor que el correcto.\n");
        } else {
            printf("Correcto! Lo adivinaste en %d intento(s).\n", intentos);
        }
    } while (intento != secreto);

    return 0;
}
