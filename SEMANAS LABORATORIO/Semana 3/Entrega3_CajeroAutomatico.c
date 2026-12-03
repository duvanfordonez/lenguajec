#include <stdio.h>

int main() {
    float saldo, monto;
    int opcion;

    printf("Ingrese su saldo inicial: ");
    scanf("%f", &saldo);

    if (saldo < 0) {
        printf("El saldo inicial no puede ser negativo. Se establece en 0.\n");
        saldo = 0;
    }

    do {
        printf("\n===== CAJERO AUTOMATICO =====\n");
        printf("1. Consultar saldo\n");
        printf("2. Depositar dinero\n");
        printf("3. Retirar dinero\n");
        printf("4. Salir\n");
        printf("Elija una opcion: ");
        scanf("%d", &opcion);

        switch (opcion) {
            case 1:
                printf("Su saldo actual es: %.2f\n", saldo);
                break;

            case 2:
                printf("Ingrese el monto a depositar: ");
                scanf("%f", &monto);
                if (monto > 0) {
                    saldo = saldo + monto;
                    printf("Deposito exitoso. Nuevo saldo: %.2f\n", saldo);
                } else {
                    printf("El monto a depositar debe ser mayor que 0.\n");
                }
                break;

            case 3:
                printf("Ingrese el monto a retirar: ");
                scanf("%f", &monto);
                if (monto <= 0) {
                    printf("El monto a retirar debe ser mayor que 0.\n");
                } else if (monto > saldo) {
                    printf("Fondos insuficientes. Su saldo es: %.2f\n", saldo);
                } else {
                    saldo = saldo - monto;
                    printf("Retiro exitoso. Nuevo saldo: %.2f\n", saldo);
                }
                break;

            case 4:
                printf("Gracias por usar el cajero. Hasta pronto.\n");
                break;

            default:
                printf("Opcion invalida. Intente de nuevo.\n");
        }
    } while (opcion != 4);

    return 0;
}
