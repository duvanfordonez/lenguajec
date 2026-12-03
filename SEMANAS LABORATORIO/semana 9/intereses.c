/*
 * Practica 8 - Nivel Avanzado: registro anonimo de intereses vocacionales.
 * 5 estudiantes (datos ficticios/anonimos) x 4 lineas, puntajes de 0 a 5.
 * Sin variables globales: todo se pasa por parametros.
 *
 * Compilar con sanitizers:
 *   gcc -std=c99 -Wall -Wextra -fsanitize=address,undefined intereses.c -o intereses
 */
#include <stdio.h>
#include <stdlib.h>

#define ESTUDIANTES 5   /* filas de la matriz */
#define LINEAS      4   /* columnas de la matriz */
#define PUNTAJE_MIN 0
#define PUNTAJE_MAX 5

/* Nombre de cada linea. Cambialos por los de la seccion 2.3 de tu guia. */
static const char *NombreLinea(int l)
{
    switch (l) {
        case 0:  return "Datos e IA";
        case 1:  return "Salud y bienestar";
        case 2:  return "Arte y diseno";
        default: return "Ambiente y sostenibilidad";
    }
}

/* Pide un puntaje y lo vuelve a pedir mientras no sea un entero en rango.
 * Ciclo do-while: se necesita pedir al menos una vez antes de poder validar. */
static int LeerPuntaje(int estudiante, int linea)
{
    int valor, ok;
    do {
        printf("Estudiante %d - interes en %s (%d-%d): ",
               estudiante + 1, NombreLinea(linea), PUNTAJE_MIN, PUNTAJE_MAX);
        ok = scanf("%d", &valor);
        if (ok == EOF) {                 /* entrada terminada: salir limpio */
            printf("\nEntrada finalizada.\n");
            exit(1);
        }
        if (ok != 1) {                   /* texto no numerico: limpiar buffer */
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
            valor = PUNTAJE_MIN - 1;     /* fuerza a repetir */
        }
        if (valor < PUNTAJE_MIN || valor > PUNTAJE_MAX)
            printf("  Puntaje invalido. Debe estar entre %d y %d.\n",
                   PUNTAJE_MIN, PUNTAJE_MAX);
    } while (valor < PUNTAJE_MIN || valor > PUNTAJE_MAX);
    return valor;
}

/* Ciclo externo = estudiantes, interno = lineas: asi se captura la fila
 * completa de cada persona antes de pasar a la siguiente. */
static void LeerPuntajes(int m[ESTUDIANTES][LINEAS])
{
    for (int e = 0; e < ESTUDIANTES; e++)
        for (int l = 0; l < LINEAS; l++)
            m[e][l] = LeerPuntaje(e, l);
}

/* Promedio de una fila. El acumulador se declara DENTRO de la funcion, por lo
 * que se reinicia en 0 en cada llamada (una por estudiante). */
static double PromedioEstudiante(int m[ESTUDIANTES][LINEAS], int e)
{
    int suma = 0;
    for (int l = 0; l < LINEAS; l++)     /* recorre las columnas de la fila e */
        suma += m[e][l];
    return (double)suma / LINEAS;        /* cast: conserva los decimales */
}

/* Total de una columna: recorrido por filas, fija la linea l. */
static int TotalLinea(int m[ESTUDIANTES][LINEAS], int l)
{
    int total = 0;                       /* se reinicia en cada linea */
    for (int e = 0; e < ESTUDIANTES; e++)
        total += m[e][l];
    return total;
}

static void CalcularTotales(int m[ESTUDIANTES][LINEAS], int totales[LINEAS])
{
    for (int l = 0; l < LINEAS; l++)
        totales[l] = TotalLinea(m, l);
}

static void MostrarPromedios(int m[ESTUDIANTES][LINEAS])
{
    printf("\n--- Interes promedio por estudiante ---\n");
    for (int e = 0; e < ESTUDIANTES; e++)
        printf("Estudiante %d: %.2f\n", e + 1, PromedioEstudiante(m, e));
}

/* Histograma de texto: un '*' por punto de interes total de la linea. */
static void MostrarHistograma(int totales[LINEAS])
{
    printf("\n--- Histograma por linea (cada * = 1 punto) ---\n");
    for (int l = 0; l < LINEAS; l++) {
        printf("%-26s ", NombreLinea(l));
        for (int k = 0; k < totales[l]; k++)   /* un asterisco por punto */
            putchar('*');
        printf(" (%d)\n", totales[l]);
    }
}

/* Ranking sin perder la identidad de cada linea: se ordena un arreglo de
 * INDICES (orden[]) y no los totales. Insercion estable: ante empates se
 * conserva el orden original de las lineas. */
static void OrdenarRanking(int totales[LINEAS], int orden[LINEAS])
{
    for (int i = 0; i < LINEAS; i++)
        orden[i] = i;
    for (int i = 1; i < LINEAS; i++) {
        int actual = orden[i];
        int j = i - 1;
        while (j >= 0 && totales[orden[j]] < totales[actual]) {
            orden[j + 1] = orden[j];     /* desplaza los menores a la derecha */
            j--;
        }
        orden[j + 1] = actual;
    }
}

static void MostrarRanking(int totales[LINEAS], int orden[LINEAS])
{
    printf("\n--- Ranking (mayor a menor interes total) ---\n");
    for (int i = 0; i < LINEAS; i++)
        printf("%d. %-26s %d puntos\n", i + 1,
               NombreLinea(orden[i]), totales[orden[i]]);
}

/* Exploracion colectiva: describe al GRUPO, nunca a una persona. */
static void MostrarLineaLider(int totales[LINEAS], int orden[LINEAS])
{
    int maximo = totales[orden[0]];
    int empatadas = 0;
    for (int i = 0; i < LINEAS; i++)     /* cuenta cuantas igualan el maximo */
        if (totales[orden[i]] == maximo)
            empatadas++;

    printf("\n--- Exploracion colectiva ---\n");
    if (maximo == 0) {
        printf("El grupo no registro interes en ninguna linea.\n");
    } else if (empatadas == 1) {
        printf("El grupo muestra mas interes en: %s.\n", NombreLinea(orden[0]));
    } else {
        printf("Hay un empate: el grupo muestra igual interes en ");
        for (int i = 0; i < empatadas; i++)
            printf("%s%s", NombreLinea(orden[i]),
                   i < empatadas - 1 ? (i == empatadas - 2 ? " y " : ", ") : "");
        printf(".\n");
    }
    printf("Es una exploracion del grupo, no un diagnostico ni una decision "
           "individual.\n");
}

int main(void)
{
    int puntajes[ESTUDIANTES][LINEAS];
    int totales[LINEAS];
    int orden[LINEAS];

    LeerPuntajes(puntajes);
    CalcularTotales(puntajes, totales);
    OrdenarRanking(totales, orden);

    MostrarPromedios(puntajes);
    MostrarHistograma(totales);
    MostrarRanking(totales, orden);
    MostrarLineaLider(totales, orden);
    return 0;
}
