#include <stdio.h>

int main() {
    float nota;

    printf("Ingrese la nota del estudiante (0-100): ");
    scanf("%f", &nota);

    if (nota < 0 || nota > 100) {
        printf("Nota invalida. Debe estar entre 0 y 100.\n");
    } else if (nota >= 90) {
        printf("Calificacion: Excelente\n");
    } else if (nota >= 70) {
        printf("Calificacion: Bueno\n");
    } else if (nota >= 50) {
        printf("Calificacion: Regular\n");
    } else {
        printf("Calificacion: Reprobado\n");
    }

    return 0;
}
